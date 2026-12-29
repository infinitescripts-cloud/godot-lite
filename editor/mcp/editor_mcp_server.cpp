/**************************************************************************/
/*  editor_mcp_server.cpp                                                 */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#include "editor_mcp_server.h"

#include "godot_lite_skills.h"

#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/io/json.h"
#include "core/os/os.h"
#include "editor/editor_interface.h"
#include "editor/editor_log.h"
#include "editor/editor_node.h"
#include "editor/file_system/editor_file_system.h"
#include "editor/settings/editor_settings.h"
#include "scene/main/node.h"

static constexpr int MAX_REQUEST_BYTES = 4 * 1024 * 1024;
static constexpr int MAX_CLIENTS = 8;
static constexpr uint64_t CLIENT_TIMEOUT_MSEC = 15000;
static const char *SKILLS_DIR = "res://skills";

// Only paths inside the project, excluding hidden folders such as `.godot`.
static bool _is_safe_path(const String &p_path) {
	if (!p_path.begins_with("res://") || p_path.contains_char('\\')) {
		return false;
	}
	const Vector<String> parts = p_path.substr(6).split("/", false);
	for (const String &part : parts) {
		if (part.begins_with(".")) {
			return false;
		}
	}
	return true;
}

static void _collect_files(const String &p_dir, Array &r_files) {
	Ref<DirAccess> dir = DirAccess::open(p_dir);
	if (dir.is_null()) {
		return;
	}
	dir->list_dir_begin();
	for (String name = dir->get_next(); !name.is_empty() && r_files.size() < 2000; name = dir->get_next()) {
		if (name.begins_with(".")) {
			continue;
		}
		const String path = p_dir.path_join(name);
		if (!dir->current_is_dir()) {
			r_files.push_back(path);
		} else if (!dir->is_link(path)) {
			_collect_files(path, r_files);
		}
	}
	dir->list_dir_end();
}

static void _describe_node(const Node *p_node, int p_depth, String &r_text) {
	r_text += String("  ").repeat(p_depth) + String(p_node->get_name()) + " (" + p_node->get_class() + ")\n";
	for (int i = 0; i < p_node->get_child_count(false); i++) {
		_describe_node(p_node->get_child(i, false), p_depth + 1, r_text);
	}
}

static Dictionary _make_tool(const String &p_name, const String &p_description, const Vector<String> &p_args = Vector<String>()) {
	Dictionary properties;
	Array required;
	for (const String &arg : p_args) {
		Dictionary type;
		type["type"] = "string";
		properties[arg] = type;
		required.push_back(arg);
	}
	Dictionary schema;
	schema["type"] = "object";
	schema["properties"] = properties;
	schema["required"] = required;

	Dictionary tool;
	tool["name"] = p_name;
	tool["description"] = p_description;
	tool["inputSchema"] = schema;
	return tool;
}

Array EditorMCPServer::list_tools() {
	Array tools;
	tools.push_back(_make_tool("list_files", "List the files in the open project."));
	tools.push_back(_make_tool("read_file", "Read a text file from the project.", { "path" }));
	tools.push_back(_make_tool("write_file", "Create or overwrite a text file in the project.", { "path", "content" }));
	tools.push_back(_make_tool("get_scene_tree", "Show the node tree of the scene being edited."));
	tools.push_back(_make_tool("run_project", "Run the project's main scene."));
	tools.push_back(_make_tool("stop_project", "Stop the running project."));
	tools.push_back(_make_tool("list_skills", "List the skills: built-in ones and those in res://skills."));
	tools.push_back(_make_tool("read_skill", "Read one skill by name.", { "name" }));
	return tools;
}

String EditorMCPServer::call_tool(const String &p_name, const Dictionary &p_args, bool &r_error) {
	r_error = false;

	if (p_name == "list_files") {
		Array files;
		_collect_files("res://", files);
		return JSON::stringify(files);
	}
	if (p_name == "read_file" || p_name == "write_file" || p_name == "read_skill") {
		String path = p_args.get("path", "");
		if (p_name == "read_skill") {
			const String skill = p_args.get("name", "");
			path = skill.is_valid_filename() ? String(SKILLS_DIR).path_join(skill + ".md") : String();
		}
		if (!_is_safe_path(path)) {
			r_error = true;
			return "Invalid path. Use a res:// path inside the project.";
		}

		if (p_name == "write_file") {
			if (path.to_lower() == "res://project.godot") {
				r_error = true;
				return "project.godot cannot be overwritten.";
			}
			if (p_args.get("content", Variant()).get_type() != Variant::STRING) {
				r_error = true;
				return "Missing content.";
			}
			DirAccess::create(DirAccess::ACCESS_RESOURCES)->make_dir_recursive(path.get_base_dir());
			Ref<FileAccess> file = FileAccess::open(path, FileAccess::WRITE);
			if (file.is_null()) {
				r_error = true;
				return "Could not write " + path;
			}
			file->store_string(p_args["content"]);
			file.unref();
			EditorFileSystem::get_singleton()->scan_changes();
			return "Wrote " + path;
		}

		if (p_name == "read_skill" && !FileAccess::exists(path)) {
			for (const GodotLiteSkill &skill : GODOT_LITE_SKILLS) {
				if (path.get_file().get_basename() == skill.name) {
					return String::utf8(skill.content);
				}
			}
		}

		Ref<FileAccess> file = FileAccess::open(path, FileAccess::READ);
		if (file.is_null() || file->get_length() > MAX_REQUEST_BYTES) {
			r_error = true;
			return "Could not read " + path;
		}
		return file->get_as_text();
	}
	if (p_name == "get_scene_tree") {
		const Node *root = EditorInterface::get_singleton()->get_edited_scene_root();
		if (!root) {
			return "No scene is open.";
		}
		String text;
		_describe_node(root, 0, text);
		return text;
	}
	if (p_name == "run_project") {
		EditorInterface::get_singleton()->play_main_scene();
		return "Run requested.";
	}
	if (p_name == "stop_project") {
		EditorInterface::get_singleton()->stop_playing_scene();
		return "Stopped.";
	}
	if (p_name == "list_skills") {
		Array skills;
		for (const GodotLiteSkill &skill : GODOT_LITE_SKILLS) {
			skills.push_back(skill.name);
		}
		Ref<DirAccess> dir = DirAccess::open(SKILLS_DIR);
		if (dir.is_valid()) {
			for (const String &file : dir->get_files()) {
				if (file.ends_with(".md") && !skills.has(file.get_basename())) {
					skills.push_back(file.get_basename());
				}
			}
		}
		return JSON::stringify(skills);
	}

	r_error = true;
	return "Unknown tool: " + p_name;
}

Dictionary EditorMCPServer::_handle_rpc(const Dictionary &p_request) {
	Dictionary response;
	response["jsonrpc"] = "2.0";
	response["id"] = p_request.get("id", Variant());

	const String method = p_request.get("method", "");
	const Variant raw_params = p_request.get("params", Dictionary());
	const Dictionary params = raw_params.get_type() == Variant::DICTIONARY ? Dictionary(raw_params) : Dictionary();
	Dictionary result;

	if (method == "initialize") {
		Dictionary capabilities;
		capabilities["tools"] = Dictionary();
		Dictionary info;
		info["name"] = "godot-lite";
		info["version"] = "0.1.0";
		result["protocolVersion"] = "2025-03-26";
		result["capabilities"] = capabilities;
		result["serverInfo"] = info;
		result["instructions"] = "Call read_skill with name start_here before working.";
	} else if (method == "tools/list") {
		result["tools"] = list_tools();
	} else if (method == "tools/call") {
		const Variant raw_args = params.get("arguments", Dictionary());
		const Dictionary args = raw_args.get_type() == Variant::DICTIONARY ? Dictionary(raw_args) : Dictionary();
		bool is_error = false;
		Dictionary content;
		content["type"] = "text";
		content["text"] = call_tool(params.get("name", ""), args, is_error);
		Array contents;
		contents.push_back(content);
		result["content"] = contents;
		result["isError"] = is_error;
	} else if (method != "ping") {
		Dictionary error;
		error["code"] = -32601;
		error["message"] = "Method not found";
		response["error"] = error;
		return response;
	}

	response["result"] = result;
	return response;
}

void EditorMCPServer::_respond(Client &r_client, const String &p_status, const String &p_body) {
	const CharString body = p_body.utf8();
	const CharString head = vformat("HTTP/1.1 %s\r\nContent-Type: application/json\r\nContent-Length: %d\r\nConnection: close\r\n\r\n", p_status, body.length()).utf8();
	r_client.out.resize(head.length() + body.length());
	memcpy(r_client.out.ptrw(), head.get_data(), head.length());
	memcpy(r_client.out.ptrw() + head.length(), body.get_data(), body.length());
}

void EditorMCPServer::_handle_request(Client &r_client, const String &p_head, const String &p_body) {
	const Vector<String> lines = p_head.split("\r\n");
	String authorization;
	bool has_origin = false;
	for (int i = 1; i < lines.size(); i++) {
		const String key = lines[i].get_slicec(':', 0).strip_edges().to_lower();
		if (key == "authorization") {
			authorization = lines[i].substr(lines[i].find_char(':') + 1).strip_edges();
		} else if (key == "origin") {
			has_origin = true;
		}
	}

	// Browsers send `Origin`; rejecting it keeps web pages from reaching the editor.
	if (has_origin) {
		_respond(r_client, "403 Forbidden");
	} else if (token.is_empty() || authorization != "Bearer " + token) {
		_respond(r_client, "401 Unauthorized");
	} else if (!lines[0].begins_with("POST /mcp ")) {
		_respond(r_client, "405 Method Not Allowed");
	} else {
		Ref<JSON> json;
		json.instantiate();
		if (json->parse(p_body) != OK || json->get_data().get_type() != Variant::DICTIONARY) {
			_respond(r_client, "400 Bad Request");
			return;
		}
		const Dictionary request = json->get_data();
		if (!request.has("id")) {
			_respond(r_client, "202 Accepted"); // Notification.
			return;
		}
		_respond(r_client, "200 OK", JSON::stringify(_handle_rpc(request)));
	}
}

// Returns `false` once the client is finished and can be dropped.
bool EditorMCPServer::_poll_client(Client &r_client) {
	r_client.peer->poll();
	if (r_client.peer->get_status() != StreamPeerTCP::STATUS_CONNECTED || OS::get_singleton()->get_ticks_msec() - r_client.since > CLIENT_TIMEOUT_MSEC) {
		return false;
	}

	if (r_client.out.is_empty()) {
		const int available = r_client.peer->get_available_bytes();
		if (available <= 0) {
			return true;
		}
		const int old_size = r_client.in.size();
		if (old_size + available > MAX_REQUEST_BYTES) {
			return false;
		}
		r_client.in.resize(old_size + available);
		int received = 0;
		if (r_client.peer->get_partial_data(r_client.in.ptrw() + old_size, available, received) != OK) {
			return false;
		}
		r_client.in.resize(old_size + received);

		const uint8_t *bytes = r_client.in.ptr();
		int body_start = -1;
		for (int i = 0; i + 3 < r_client.in.size(); i++) {
			if (bytes[i] == '\r' && bytes[i + 1] == '\n' && bytes[i + 2] == '\r' && bytes[i + 3] == '\n') {
				body_start = i + 4;
				break;
			}
		}
		if (body_start < 0) {
			return true;
		}
		const String head = String::utf8((const char *)bytes, body_start);
		int length = 0;
		for (const String &line : head.split("\r\n")) {
			if (line.to_lower().begins_with("content-length:")) {
				length = line.substr(15).strip_edges().to_int();
			}
		}
		if (length < 0 || length > MAX_REQUEST_BYTES) {
			return false;
		}
		if (r_client.in.size() - body_start < length) {
			return true;
		}
		_handle_request(r_client, head, String::utf8((const char *)bytes + body_start, length));
	}

	int sent = 0;
	if (r_client.peer->put_partial_data(r_client.out.ptr() + r_client.sent, r_client.out.size() - r_client.sent, sent) != OK) {
		return false;
	}
	r_client.sent += sent;
	return r_client.sent < r_client.out.size();
}

void EditorMCPServer::_poll() {
	while (server->is_connection_available()) {
		Client client;
		client.peer = server->take_connection();
		client.since = OS::get_singleton()->get_ticks_msec();
		if (clients.size() < MAX_CLIENTS) {
			clients.push_back(client);
		}
	}

	List<Client>::Element *element = clients.front();
	while (element) {
		List<Client>::Element *next = element->next();
		if (!_poll_client(element->get())) {
			element->get().peer->disconnect_from_host();
			clients.erase(element);
		}
		element = next;
	}
}

void EditorMCPServer::_start() {
	if (!bool(EDITOR_GET("network/mcp/enabled"))) {
		return;
	}
	token = EDITOR_GET("network/mcp/token");
	if (token.is_empty()) {
		uint8_t bytes[24];
		ERR_FAIL_COND(OS::get_singleton()->get_entropy(bytes, sizeof(bytes)) != OK);
		token = String::hex_encode_buffer(bytes, sizeof(bytes));
		EditorSettings::get_singleton()->set_setting("network/mcp/token", token);
	}
	port = EDITOR_GET("network/mcp/port");
	server.instantiate();
	const Error err = server->listen(port, IPAddress("127.0.0.1"));
	if (err != OK) {
		EditorNode::get_log()->add_message("--- Failed to start MCP server on port " + itos(port) + " ---", EditorLog::MSG_TYPE_EDITOR);
		server.unref();
		return;
	}
	EditorNode::get_log()->add_message("--- MCP server started at http://127.0.0.1:" + itos(port) + "/mcp ---", EditorLog::MSG_TYPE_EDITOR);
	set_process_internal(true);
}

void EditorMCPServer::_stop() {
	set_process_internal(false);
	clients.clear();
	if (server.is_valid()) {
		server->stop();
		server.unref();
	}
}

void EditorMCPServer::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE: {
			EDITOR_DEF_BASIC("network/mcp/enabled", false);
			EDITOR_DEF_BASIC("network/mcp/port", 6010);
			EDITOR_DEF_BASIC("network/mcp/token", "");
			_start();
		} break;

		case NOTIFICATION_EXIT_TREE: {
			_stop();
		} break;

		case NOTIFICATION_INTERNAL_PROCESS: {
			if (server.is_valid()) {
				_poll();
			}
		} break;

		case EditorSettings::NOTIFICATION_EDITOR_SETTINGS_CHANGED: {
			if (EditorSettings::get_singleton()->check_changed_settings_in_group("network/mcp")) {
				_stop();
				_start();
			}
		} break;
	}
}

/**************************************************************************/
/*  godot_lite_ai_panel.cpp                                               */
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

#include "godot_lite_ai_panel.h"

#include "core/io/json.h"
#include "core/object/callable_mp.h"
#include "editor/mcp/editor_mcp_server.h"
#include "editor/settings/editor_settings.h"
#include "editor/themes/editor_scale.h"
#include "scene/gui/button.h"
#include "scene/gui/rich_text_label.h"
#include "scene/gui/text_edit.h"
#include "scene/main/http_request.h"

static Button *_make_button(const String &p_text) {
	Button *button = memnew(Button);
	button->set_text(p_text);
	button->set_custom_minimum_size(Size2(0, 48) * EDSCALE);
	button->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	return button;
}

GodotLiteAIPanel::GodotLiteAIPanel() {
	chat_log = memnew(RichTextLabel);
	chat_log->set_v_size_flags(SIZE_EXPAND_FILL);
	chat_log->set_autowrap_mode(TextServer::AUTOWRAP_WORD_SMART);
	chat_log->set_scroll_follow(true);
	chat_log->set_selection_enabled(true);
	add_child(chat_log);

	approval = memnew(HBoxContainer);
	approval->hide();
	add_child(approval);
	Button *apply = _make_button("Apply");
	apply->connect("pressed", callable_mp(this, &GodotLiteAIPanel::_run_tool).bind(true));
	approval->add_child(apply);
	Button *reject = _make_button("Reject");
	reject->connect("pressed", callable_mp(this, &GodotLiteAIPanel::_run_tool).bind(false));
	approval->add_child(reject);

	input = memnew(TextEdit);
	input->set_placeholder("Ask anything...");
	input->set_line_wrapping_mode(TextEdit::LINE_WRAPPING_BOUNDARY);
	input->set_custom_minimum_size(Size2(0, 80) * EDSCALE);
	add_child(input);

	HBoxContainer *buttons = memnew(HBoxContainer);
	add_child(buttons);
	Button *new_chat = _make_button("New chat");
	new_chat->connect("pressed", callable_mp(this, &GodotLiteAIPanel::_new_chat));
	buttons->add_child(new_chat);
	send_button = _make_button("Send");
	send_button->connect("pressed", callable_mp(this, &GodotLiteAIPanel::_send_pressed));
	buttons->add_child(send_button);

	http = memnew(HTTPRequest);
	http->set_timeout(600);
	http->connect("request_completed", callable_mp(this, &GodotLiteAIPanel::_request_completed));
	add_child(http);
}

void GodotLiteAIPanel::_say(const String &p_who, const String &p_text) {
	chat_log->add_text(p_who + ": " + p_text + "\n\n");
}

void GodotLiteAIPanel::_set_busy(bool p_busy) {
	send_button->set_disabled(p_busy);
}

void GodotLiteAIPanel::_new_chat() {
	http->cancel_request();
	messages.clear();
	tool_queue.clear();
	tool_results.clear();
	approval->hide();
	chat_log->clear();
	_set_busy(false);
}

void GodotLiteAIPanel::_send_pressed() {
	const String text = input->get_text().strip_edges();
	if (text.is_empty()) {
		return;
	}
	if (String(EDITOR_GET("interface/godot_lite/api_key")).is_empty()) {
		_say("Godot Lite", "Add your Anthropic API key in Editor Settings > Interface > Godot Lite.");
		return;
	}
	input->set_text("");
	_say("You", text);

	turn_start = messages.size();
	Dictionary message;
	message["role"] = "user";
	message["content"] = text;
	messages.push_back(message);
	_request();
}

void GodotLiteAIPanel::_request() {
	Array tools;
	for (const Variant &entry : EditorMCPServer::list_tools()) {
		Dictionary tool = Dictionary(entry).duplicate();
		tool["input_schema"] = tool["inputSchema"];
		tool.erase("inputSchema");
		tools.push_back(tool);
	}

	bool is_error = false;
	Dictionary skill;
	skill["name"] = "start_here";

	Dictionary body;
	body["model"] = String(EDITOR_GET("interface/godot_lite/model"));
	body["max_tokens"] = 16000;
	body["system"] = "You are the assistant inside the Godot Lite editor.\n\n" + EditorMCPServer::call_tool("read_skill", skill, is_error);
	body["tools"] = tools;
	body["messages"] = messages;

	Vector<String> headers;
	headers.push_back("content-type: application/json");
	headers.push_back("anthropic-version: 2023-06-01");
	headers.push_back("x-api-key: " + String(EDITOR_GET("interface/godot_lite/api_key")).strip_edges());

	_set_busy(true);
	if (http->request("https://api.anthropic.com/v1/messages", headers, HTTPClient::METHOD_POST, JSON::stringify(body)) != OK) {
		_fail("Could not start the request.");
	}
}

// Drops the unfinished turn so the history stays valid for the next request.
void GodotLiteAIPanel::_fail(const String &p_message) {
	_say("Error", p_message);
	messages.resize(turn_start);
	tool_queue.clear();
	tool_results.clear();
	approval->hide();
	_set_busy(false);
}

void GodotLiteAIPanel::_request_completed(int p_result, int p_code, const PackedStringArray &p_headers, const PackedByteArray &p_body) {
	if (p_result != HTTPRequest::RESULT_SUCCESS) {
		_fail("Network problem. Check your connection.");
		return;
	}
	const String text = String::utf8((const char *)p_body.ptr(), p_body.size());
	const Variant parsed = JSON::parse_string(text);
	if (p_code != 200 || parsed.get_type() != Variant::DICTIONARY) {
		_fail("HTTP " + itos(p_code) + " " + text.left(400));
		return;
	}
	const Dictionary response = parsed;
	if (String(response.get("stop_reason", "")) == "max_tokens") {
		_fail("The reply was too long. Ask for a smaller step.");
		return;
	}
	const Array content = response.get("content", Array());

	Dictionary message;
	message["role"] = "assistant";
	message["content"] = content;
	messages.push_back(message);

	for (const Variant &entry : content) {
		const Dictionary block = entry;
		const String type = block.get("type", "");
		if (type == "text") {
			_say("AI", block.get("text", ""));
		} else if (type == "tool_use") {
			tool_queue.push_back(block);
		}
	}
	_next_tool();
}

void GodotLiteAIPanel::_next_tool() {
	if (tool_queue.is_empty()) {
		if (tool_results.is_empty()) {
			_set_busy(false);
			return;
		}
		Dictionary message;
		message["role"] = "user";
		message["content"] = tool_results.duplicate();
		messages.push_back(message);
		tool_results.clear();
		_request();
		return;
	}

	const Dictionary block = tool_queue[0];
	const String name = block.get("name", "");
	const Dictionary args = block.get("input", Dictionary());
	// Anything that changes files or runs code waits for the user.
	if (name == "write_file" || name == "run_project") {
		String preview = name;
		if (name == "write_file") {
			preview += " " + String(args.get("path", "")) + "\n" + String(args.get("content", ""));
		}
		_say("Approve?", preview);
		approval->show();
		return;
	}
	_run_tool(true);
}

void GodotLiteAIPanel::_run_tool(bool p_approved) {
	if (tool_queue.is_empty()) {
		return;
	}
	approval->hide();
	const Dictionary block = tool_queue.pop_front();

	bool is_error = !p_approved;
	String output = "The user rejected this action.";
	if (p_approved) {
		const String name = block.get("name", "");
		output = EditorMCPServer::call_tool(name, block.get("input", Dictionary()), is_error);
		_say("Tool", name + (is_error ? " failed: " + output : " done"));
	}

	Dictionary result;
	result["type"] = "tool_result";
	result["tool_use_id"] = block.get("id", "");
	result["content"] = output;
	result["is_error"] = is_error;
	tool_results.push_back(result);
	_next_tool();
}

/**************************************************************************/
/*  editor_mcp_server.h                                                   */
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

#pragma once

#include "core/io/stream_peer_tcp.h"
#include "core/io/tcp_server.h"
#include "editor/plugins/editor_plugin.h"

// Minimal MCP (Model Context Protocol) server built into the editor.
// Streamable HTTP with plain JSON responses, on 127.0.0.1 only.
// Disabled by default; every request needs the bearer token from the editor settings.
class EditorMCPServer : public EditorPlugin {
	GDCLASS(EditorMCPServer, EditorPlugin);

	struct Client {
		Ref<StreamPeerTCP> peer;
		Vector<uint8_t> in;
		Vector<uint8_t> out;
		int sent = 0;
		uint64_t since = 0;
	};

	Ref<TCPServer> server;
	List<Client> clients;
	int port = 0;
	String token;

	void _start();
	void _stop();
	void _poll();
	bool _poll_client(Client &r_client);
	void _handle_request(Client &r_client, const String &p_head, const String &p_body);
	void _respond(Client &r_client, const String &p_status, const String &p_body = String());

	Dictionary _handle_rpc(const Dictionary &p_request);

public:
	// Shared with the in-editor AI chat.
	static Array list_tools();
	static String call_tool(const String &p_name, const Dictionary &p_args, bool &r_error);

protected:
	void _notification(int p_what);
};

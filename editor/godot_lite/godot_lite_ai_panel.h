/**************************************************************************/
/*  godot_lite_ai_panel.h                                                 */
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

#include "scene/gui/box_container.h"

class Button;
class HTTPRequest;
class RichTextLabel;
class TextEdit;

// Chat with Claude inside the editor, using the same tools as the MCP server.
class GodotLiteAIPanel : public VBoxContainer {
	GDCLASS(GodotLiteAIPanel, VBoxContainer);

	RichTextLabel *chat_log = nullptr;
	TextEdit *input = nullptr;
	Button *send_button = nullptr;
	HBoxContainer *approval = nullptr;
	HTTPRequest *http = nullptr;

	Array messages;
	Array tool_queue;
	Array tool_results;
	int turn_start = 0;

	void _say(const String &p_who, const String &p_text);
	void _set_busy(bool p_busy);
	void _send_pressed();
	void _new_chat();
	void _request();
	void _request_completed(int p_result, int p_code, const PackedStringArray &p_headers, const PackedByteArray &p_body);
	void _next_tool();
	void _run_tool(bool p_approved);
	void _fail(const String &p_message);

public:
	GodotLiteAIPanel();
};

/**************************************************************************/
/*  godot_lite_ui.h                                                       */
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

#include "editor/plugins/editor_plugin.h"

class Button;
class GodotLiteAIPanel;
class HBoxContainer;
class ItemList;

// Phone layout: one panel at a time with large tabs at the bottom.
class GodotLiteUI : public EditorPlugin {
	GDCLASS(GodotLiteUI, EditorPlugin);

	enum Tab {
		TAB_SCENE,
		TAB_SCRIPT,
		TAB_FILES,
		TAB_AI,
		TAB_PANELS,
		TAB_MAX,
	};

	HBoxContainer *bar = nullptr;
	ItemList *files = nullptr;
	GodotLiteAIPanel *ai = nullptr;
	Button *buttons[TAB_MAX] = {};
	bool compact = false;

	Control *_get_workspace() const;
	bool _should_be_compact() const;
	void _refresh();
	void _select_tab(int p_tab);
	void _fill_files(const String &p_dir);
	void _file_activated(int p_index);

protected:
	void _notification(int p_what);

public:
	virtual void set_window_layout(Ref<ConfigFile> p_layout) override;
};

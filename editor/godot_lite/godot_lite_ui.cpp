/**************************************************************************/
/*  godot_lite_ui.cpp                                                     */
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

#include "godot_lite_ui.h"

#include "core/io/config_file.h"
#include "core/io/dir_access.h"
#include "core/io/resource_loader.h"
#include "core/object/callable_mp.h"
#include "core/object/script_language.h"
#include "editor/editor_interface.h"
#include "editor/editor_node.h"
#include "editor/godot_lite/godot_lite_ai_panel.h"
#include "editor/settings/editor_settings.h"
#include "editor/themes/editor_scale.h"
#include "scene/3d/node_3d.h"
#include "scene/gui/box_container.h"
#include "scene/gui/button.h"
#include "scene/gui/item_list.h"
#include "scene/main/scene_tree.h"
#include "scene/main/window.h"

// The row of side docks and main screen, which Files and AI replace.
Control *GodotLiteUI::_get_workspace() const {
	return Object::cast_to<Control>(EditorNode::get_singleton()->get_main_vbox()->find_child("DockVSplitMain", false, false));
}

bool GodotLiteUI::_should_be_compact() const {
	const int mode = EDITOR_GET("interface/godot_lite/phone_layout");
	if (mode != 0) {
		return mode == 1;
	}
#ifdef ANDROID_ENABLED
	const Size2i size = get_tree()->get_root()->get_size();
	return size.y > size.x;
#else
	return false;
#endif
}

void GodotLiteUI::_refresh() {
	const bool wanted = _should_be_compact();
	if (wanted == compact) {
		if (compact) {
			EditorInterface::get_singleton()->set_distraction_free_mode(true);
		}
		return;
	}
	compact = wanted;
	bar->set_visible(compact);
	if (compact) {
		_select_tab(TAB_SCENE);
	} else {
		files->hide();
		ai->hide();
		_get_workspace()->show();
		EditorInterface::get_singleton()->set_distraction_free_mode(false);
	}
}

void GodotLiteUI::_select_tab(int p_tab) {
	for (int i = 0; i < TAB_MAX; i++) {
		buttons[i]->set_pressed_no_signal(i == p_tab);
	}
	files->set_visible(p_tab == TAB_FILES);
	ai->set_visible(p_tab == TAB_AI);
	_get_workspace()->set_visible(p_tab != TAB_FILES && p_tab != TAB_AI);

	EditorInterface *editor = EditorInterface::get_singleton();
	if (p_tab == TAB_SCENE) {
		const bool is_3d = Object::cast_to<Node3D>(editor->get_edited_scene_root()) != nullptr;
		editor->set_main_screen_editor(is_3d ? "3D" : "2D");
	} else if (p_tab == TAB_SCRIPT) {
		editor->set_main_screen_editor("Script");
	} else if (p_tab == TAB_FILES) {
		_fill_files("res://");
	}
	if (p_tab == TAB_SCENE || p_tab == TAB_SCRIPT) {
		editor->set_distraction_free_mode(true);
	} else if (p_tab == TAB_PANELS) {
		// Scene tree, inspector and the other docks.
		editor->set_distraction_free_mode(false);
	}
}

void GodotLiteUI::_fill_files(const String &p_dir) {
	files->clear();
	Ref<DirAccess> dir = DirAccess::open(p_dir);
	if (dir.is_null()) {
		return;
	}
	if (p_dir != "res://") {
		files->add_item(".. (back)");
		files->set_item_metadata(-1, p_dir.get_base_dir());
	}
	for (const String &name : dir->get_directories()) {
		if (!name.begins_with(".")) {
			files->add_item(name + "/");
			files->set_item_metadata(-1, p_dir.path_join(name));
		}
	}
	for (const String &name : dir->get_files()) {
		const String extension = name.get_extension().to_lower();
		if (extension == "tscn" || extension == "scn" || extension == "gd") {
			files->add_item(name);
			files->set_item_metadata(-1, p_dir.path_join(name));
		}
	}
}

void GodotLiteUI::_file_activated(int p_index) {
	const String path = files->get_item_metadata(p_index);
	const String extension = path.get_extension().to_lower();
	if (extension == "gd") {
		const Ref<Script> script = ResourceLoader::load(path);
		if (script.is_valid()) {
			_select_tab(TAB_SCRIPT);
			EditorInterface::get_singleton()->edit_script(script);
		}
	} else if (extension == "tscn" || extension == "scn") {
		EditorInterface::get_singleton()->open_scene_from_path(path);
		_select_tab(TAB_SCENE);
	} else {
		// Deferred, as the list cannot be rebuilt while it handles the click.
		callable_mp(this, &GodotLiteUI::_fill_files).call_deferred(path);
	}
}

void GodotLiteUI::set_window_layout(Ref<ConfigFile> p_layout) {
	// The saved layout is applied after startup, so restore the phone layout afterwards.
	callable_mp(this, &GodotLiteUI::_refresh).call_deferred();
}

void GodotLiteUI::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE: {
			EDITOR_DEF_BASIC("interface/godot_lite/phone_layout", 0);
			EditorSettings::get_singleton()->add_property_hint(PropertyInfo(Variant::INT, "interface/godot_lite/phone_layout", PROPERTY_HINT_ENUM, "Auto,Always,Never"));
			EDITOR_DEF_BASIC("interface/godot_lite/api_key", "");
			EditorSettings::get_singleton()->add_property_hint(PropertyInfo(Variant::STRING, "interface/godot_lite/api_key", PROPERTY_HINT_PASSWORD));
			EDITOR_DEF_BASIC("interface/godot_lite/model", "claude-sonnet-5-6");

			VBoxContainer *main_vbox = EditorNode::get_singleton()->get_main_vbox();

			files = memnew(ItemList);
			files->set_v_size_flags(Control::SIZE_EXPAND_FILL);
			files->add_theme_constant_override("v_separation", 24 * EDSCALE);
			files->connect("item_clicked", callable_mp(this, &GodotLiteUI::_file_activated).unbind(2));
			files->hide();
			main_vbox->add_child(files);

			ai = memnew(GodotLiteAIPanel);
			ai->set_v_size_flags(Control::SIZE_EXPAND_FILL);
			ai->hide();
			main_vbox->add_child(ai);

			bar = memnew(HBoxContainer);
			bar->hide();
			main_vbox->add_child(bar);
			const char *names[TAB_MAX] = { "Scene", "Script", "Files", "AI", "Panels" };
			for (int i = 0; i < TAB_MAX; i++) {
				buttons[i] = memnew(Button);
				buttons[i]->set_text(names[i]);
				buttons[i]->set_toggle_mode(true);
				buttons[i]->set_h_size_flags(Control::SIZE_EXPAND_FILL);
				buttons[i]->set_custom_minimum_size(Size2(0, 56) * EDSCALE);
				buttons[i]->connect("pressed", callable_mp(this, &GodotLiteUI::_select_tab).bind(i));
				bar->add_child(buttons[i]);
			}

			get_tree()->get_root()->connect("size_changed", callable_mp(this, &GodotLiteUI::_refresh), CONNECT_DEFERRED);
			callable_mp(this, &GodotLiteUI::_refresh).call_deferred();
		} break;

		case EditorSettings::NOTIFICATION_EDITOR_SETTINGS_CHANGED: {
			if (EditorSettings::get_singleton()->check_changed_settings_in_group("interface/godot_lite")) {
				_refresh();
			}
		} break;
	}
}

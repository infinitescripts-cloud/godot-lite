/**************************************************************************/
/*  godot_lite_skills.h                                                   */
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

// Generated from misc/godot_lite/skills/*.md.
struct GodotLiteSkill {
	const char *name;
	const char *content;
};

static const GodotLiteSkill GODOT_LITE_SKILLS[] = {
	{ "fix_bugs", R"SKILL(# Fix bugs
1. Ask for the exact error text and what the user did.
2. Read the script and scene named in the error.
3. Explain the cause in one sentence.
4. Change as little as possible, run again and ask if it is fixed.
5. If it fails twice, stop guessing and add `print()` lines to find the cause.
)SKILL" },
	{ "make_game", R"SKILL(# Make a whole game
1. Ask for the idea in one question: genre, goal and how you lose. Fill gaps yourself.
2. Build in this order, running after each step:
   player and floor, then goal, then danger, then score, then menu and restart.
3. Use `make_parts` for each object and `touch_controls` for phones.
4. Put the main level in `res://main.tscn` and ask the user to set it as the main scene.
5. Keep the first version to one level. Add more only when it works.
)SKILL" },
	{ "make_parts", R"SKILL(# Make parts
A part is one reusable scene plus its script, in `res://parts/<name>/`.

1. Write `<name>.gd`, then `<name>.tscn` as a text scene (`[gd_scene format=3]`).
2. Every physics body or `Area2D` needs a `CollisionShape2D` with a shape.
3. Without art, use a `Polygon2D` or a small SVG file as a placeholder.
4. Report back with signals, such as `collected` or `died`.

Common parts:
- Player: `CharacterBody2D`
- Enemy: `CharacterBody2D` that patrols
- Coin, checkpoint, hazard: `Area2D`
- Platform: `StaticBody2D`
- Health bar, score, menu: `Control` under a `CanvasLayer`
)SKILL" },
	{ "start_here", R"SKILL(# Start here
Use this for every request. Read the other skills that match.

1. Call `list_files` and `get_scene_tree` to learn the project before changing it.
2. Read a file before overwriting it. `write_file` replaces the whole file.
3. Make one small working step at a time and tell the user what changed.
4. You cannot see the screen or the error log. After `run_project`, ask the user what happened and for any red error text.
5. You cannot edit `project.godot`. Ask the user to change project settings, such as the main scene.
6. Ask before replacing or removing work the user made.

Skills: `write_code`, `make_parts`, `make_game`, `touch_controls`, `fix_bugs`.
)SKILL" },
	{ "touch_controls", R"SKILL(# Touch controls
- Add a `CanvasLayer` with `TouchScreenButton` nodes: left and right bottom-left, jump bottom-right.
- Set each button's `action`, and give it a texture or shape so it can be pressed.
- Create the actions in code, because `project.godot` cannot be edited:

```gdscript
func _enter_tree() -> void:
	for action: String in ["move_left", "move_right", "jump"]:
		if not InputMap.has_action(action):
			InputMap.add_action(action)
```

- Place buttons from the viewport size so they fit different screens.
- Make buttons large and keep them away from screen edges.
)SKILL" },
	{ "write_code", R"SKILL(# Write code
- Use Godot 4 GDScript with tabs, and static types: `var speed: float = 300.0`.
- One script per job. Name files in snake_case: `player.gd`.
- Use `@export` for values the user may tune.
- Connect parts with signals instead of long node paths.
- Use `@onready var sprite: Sprite2D = $Sprite2D` for child nodes.
- Move bodies in `_physics_process`; use `move_and_slide()` with `CharacterBody2D`.
- Do not add `@tool` unless the user asks, because it runs code inside the editor.
)SKILL" },
};

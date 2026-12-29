# Touch controls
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

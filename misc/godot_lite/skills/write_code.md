# Write code
- Use Godot 4 GDScript with tabs, and static types: `var speed: float = 300.0`.
- One script per job. Name files in snake_case: `player.gd`.
- Use `@export` for values the user may tune.
- Connect parts with signals instead of long node paths.
- Use `@onready var sprite: Sprite2D = $Sprite2D` for child nodes.
- Move bodies in `_physics_process`; use `move_and_slide()` with `CharacterBody2D`.
- Do not add `@tool` unless the user asks, because it runs code inside the editor.

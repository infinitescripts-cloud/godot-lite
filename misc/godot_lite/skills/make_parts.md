# Make parts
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

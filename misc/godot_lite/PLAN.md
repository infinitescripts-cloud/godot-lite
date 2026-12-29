# Godot Lite plan

A phone-friendly Godot editor with a built-in MCP server and project skills.
"Godot Lite" is a working name; ask the Godot Foundation before releasing under it.

## Phone UI (first version in `editor/godot_lite/`, untested)
- One panel at a time, bottom tabs: Scene, Script, Files, AI, More.
- Run button always at the top. Touch targets of at least 48 dp.
- Scene: Move/Rotate/Scale/Undo bar and a pull-up node list.
- Script: symbol row above the keyboard.
- AI: chat, changes applied only after the user taps Apply.

Still to do: Move/Rotate/Scale bar, node sheet, symbol row, diff view.

Original order of work:
1. Detect portrait phones in the Android editor and switch to a "compact" layout.
2. Bottom tab bar in `editor/editor_node.cpp`, reusing the existing docks.
3. Scene toolbar and node sheet.
4. Script symbol row.
5. AI tab (chat client).

## MCP server (first version, `editor/mcp/`)
Off by default. In Editor Settings, enable `network/mcp/enabled`, then copy `network/mcp/token`.

- URL: `http://127.0.0.1:6010/mcp`
- Header: `Authorization: Bearer <token>`
- Tools: list_files, read_file, write_file, get_scene_tree, run_project, stop_project, list_skills, read_skill

A client with the token can write scripts and run them, so treat it like a password.
Writes are not undoable yet; keep the project in git.

## Skills
Markdown files in the project's `res://skills/` folder.

# Bour Engine
A from-scratch game engine written in C, using OpenGL via GLFW and GLAD.

This project is focused on learning low-level graphics programming, engine architecture, and building systems without relying on heavy frameworks or AI-generated code.

## Goals
- Build a modular, extensible C-first engine with narrow adapters where needed
- Understand graphics programming fundamentals (not just use them)
- Develop clean subsystem architecture (renderer, input, etc.)
- Avoid black-box abstractions
- Maintain full control over memory and data structures

## Build Philosophy
- **No AI-written code** — everything is written and understood manually
- **AI-assisted documentation and planning** — AI may help organize notes, backlog, and project management
- **Learn by building** — not by stitching together libraries
- **Keep it simple first** — complexity comes later
- **Working > Perfect** — every milestone must run

## Tech Stack
- Language: C11
- Build System: CMake 3.20+
- Graphics API: OpenGL (4.x)
- Windowing/Input: GLFW3 (3.4)
- OpenGL Loader: GLAD (0.1.36)

## Getting Started
Getting started docs can be found for both Windows and Macbook systems in [init.md](https://github.com/ryanbourdais/Bour-Engine/blob/main/docs/init.md)

For the current editor File-menu workflow, descriptor and starter behavior, see
[Project and Scene Workflow V0](notes/project-scene-workflow-v0.md).

## Current Architecture

`bour_engine` is a reusable static runtime library. Separate `bour_editor` and
`bour_game` clients own their application loops and windows. Scene/ECS own scene
data; Renderer owns GPU resources. The editor uses opaque runtime handles through
inspection, command, input and render-target APIs, with editor-only C++ adapters
for ImGui and filesystem pickers. See the [current handoff](notes/next-chat-handoff.md)
and [architecture archive](docs/arch.md).

```
src/
├── main.c          # Editor entry point
├── game/           # Standalone game client and application loop
├── engine/         # Reusable runtime lifecycle, commands and inspection
├── scene/          # Runtime scene, render extraction, JSON persistence
├── ecs/            # Entity registry and component storage
├── geometry/       # Neutral built-in primitive identifiers
├── editor/         # Editor host, UI and filesystem/picker adapters
├── project/        # Project-local asset catalog and persistence
├── controller/     # Input handling
├── external/       # Vendored dependencies and cglm submodule
├── renderer/       # Rendering system (OpenGL)
│   ├── data_types/ # Mesh/model/material and primitive GPU resources
│   └── shaders/    # GLSL shaders
├── utils/          # Shared utilities
```

## License
This project is licensed under the Apache License 2.0. See [LICENSE](LICENSE).

Third-party dependencies retain their original licenses.

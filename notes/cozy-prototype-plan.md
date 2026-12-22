# Cozy settlement prototype: delivery and agent handoff

Updated: 2026-11-18. Planning baseline, not a claim of completed implementation.

Authoring status update, 2026-12-22: RYA-111 is Done after New Scene and the final
rendered project-isolation manual passes. Documentation and evidence are in the
[closeout audit](project-scene-workflow-v0.md). Do not restart Open Scene from this
older baseline. Resume RYA-14 Remove from Shelf and asset validation; forecasts
below are unchanged.

## Goal and source of truth

Build one small, playable cozy grid-settlement game **on top of a separately built
engine SDK**. Prove the engine/editor can support a real game without putting
game-specific rules into either subsystem.

The delivery umbrella is [RYA-117 — Prototype 1: Cozy Grid Settlement](https://linear.app/ryan-bourdais/issue/RYA-117/prototype-1-cozy-grid-settlement).
Linear owns current issue scope, acceptance criteria and status. This document
explains the agreed direction and implementation order for another agent.
Read the current issue before starting; do not infer completion from this plan.

This replaces the **first-prototype goal and ordering** in
`first-game-mvp-plan.md` and `first-game-mvp-schedule.md`. Those fishing/diving
plans remain historical/future work, not prototype prerequisites. Likewise,
older chat handoffs may describe already completed delivery sets.

Nothing was deleted or cancelled to make this pivot. Fishing, diving and broader
engine/editor enhancements remain in the backlog at lower priority. Existing
target dates, milestones, assignees and statuses were not rescheduled by this
planning pass; old dates are not new commitments.

## Prototype scope lock

- One bounded map, provisionally 16 by 16 cells.
- At most three building types, with primitive or existing low-poly visuals.
- One currency, building costs and periodic production.
- A simple aggregate settlement/population objective; no simulated citizens.
- Select a building, preview valid/invalid placement, place it and see progress.
- A friendly completion state with continue/restart, not a punitive failure loop.
- One initial desktop platform and a standalone package another person can run.

Before economy implementation, briefly choose the three building effects,
starting funds, costs, production interval and objective threshold. Keep this a
small design lock within RYA-117/RYA-122, not a second game-design project.

Not required: pathfinding, roads, autonomous citizens, combat, rigid-body physics,
terrain generation, water, animation, research trees, production chains,
multiplayer, large maps, a full editor extension framework, broad asset/material
tooling or persistent mid-game saves. Authored scene serialization is not a
save-game system. Audio and additional polish are optional after the loop works,
not silent new gates.

## Architecture decisions: preserve these boundaries

### Engine, editor and game

- The engine is a reusable runtime library, not the application for either client.
- Editor and game are separate clients; editor UI must not become a runtime dependency.
- A game consumes public headers, compiled engine artifacts and explicit resources.
  It must not require private Scene/Renderer headers or engine source compilation.
- Changing game scripts or game code must not require rebuilding the engine.
  Adding a genuinely generic engine capability can deliberately require a new SDK build.
- Keep ownership, lifetimes, update order and failure behavior explicit. Favor
  readable subsystems over a growing all-owning `engine_runtime` module.

### Camera ownership

- A **game camera is a scene entity** with Transform and Camera components.
  The scene's active-camera entity ID selects it; components are authoritative.
- Camera supports generic perspective/orthographic projection parameters. The
  runtime resolves components into render data; the renderer need not know ECS.
- The **editor navigation camera is editor-owned tooling**, not the active game
  camera and not serialized or cloned as game content. Moving it must not dirty
  the authored scene. Never use it as a hidden fallback for a missing game camera.
- Scripts manipulate the game camera through validated public component,
  transform and active-camera APIs. Raw matrix injection is not the default API.
- Pan/zoom behavior, bindings, map bounds, pointer-to-ground/grid conversion and
  placement rules belong to the game/scripting layer. The engine provides generic
  math, projection, input and rendering facilities, not a strategy-game controller.
- A minimal editor Scene/Game render-purpose selector is sufficient. Full separate
  scene/game windows remain later work; independent camera ownership cannot wait.

### Scripting, UI and simulation state

- The intended scripting direction remains Odin. RYA-118 must exercise an actual
  intended-language behavior boundary. A C/C++ ABI test harness is useful, but
  alone does not prove delivery of scripting.
- Timebox the toolchain/bridge proof. If it fails, explicitly revisit the language
  or scope; do not quietly replace scripting with engine-owned game logic.
- Generic input/draw services belong to the runtime; HUD labels, layout, building
  rules, timers, occupancy and economy belong to game code/scripts.
- Runtime UI must not depend on editor ImGui. UI clicks must not also place buildings.
- Editing changes the authored initial state. Play clones it; temporary gameplay
  edits affect that simulation. Stop restores the authored state. Restart resets
  script-owned and scene-owned game state, not merely rendered entities.

## Ten delivery epics

These are workstreams mapped onto existing delivery issues, not ten duplicate
wrapper tickets. Their linked Linear descriptions contain the detailed checklists.

### 1. Minimum authoring workflow

Issues: [RYA-111 — Project/Scene File menu](https://linear.app/ryan-bourdais/issue/RYA-111/editor-project-and-scene-file-menu-v0),
[RYA-14 — DS5 Asset/Mesh Assignment](https://linear.app/ryan-bourdais/issue/RYA-14/deliverable-set-5-asset-and-mesh-assignment-v0).

Outcome: create/open a disposable project, create/save/save-as/open scenes, and
register/place the few assets needed by the prototype without shell file shuffling.

Gate: dirty-state Save/Discard/Cancel behavior is safe; failed loading does not
destroy the working scene; project-local paths remain isolated; remaining shelf
acceptance and documentation are verified. Do not expand into a full asset browser.

Current position, 2026-12-22: RYA-111 is Done. RYA-14 remains In Progress; resume
Remove from Shelf and final asset/model validation. Open Scene, New Scene and
their shared guard/replacement path are complete. Inspect live scope and actual
changes before implementing the next slice.

### 2. Independent engine SDK and public API

Issues: [RYA-93 — Tagged runtime commands](https://linear.app/ryan-bourdais/issue/RYA-93/runtime-command-tagged-union-refactor-v0),
[RYA-125 — Engine SDK and Independent Game Build](https://linear.app/ryan-bourdais/issue/RYA-125/engine-sdk-and-independent-game-build-v0).

Outcome: a small external game project builds against compiled engine artifacts
and public API without compiling engine sources or importing private internals.

Gate: one reproducible consumer build, explicit headers/library/link dependencies
and resources, clear lifetime/error/update contracts, and a run outside the engine
checkout/current working directory. Rebuilding that game leaves the engine artifact
unchanged. Start with one platform/library form; static linking is acceptable.
No general plugin loader, package manager or long-term binary ABI promise is needed.

Prove the consumer skeleton early, then repeat it after generic API additions.
This developer SDK is distinct from the final player-facing game package.

### 3. Scene-owned game camera and editor-camera separation

Issue: [RYA-119 — Scene-Owned Game Cameras](https://linear.app/ryan-bourdais/issue/RYA-119/scene-owned-game-cameras-and-editor-navigation-separation-v0).

Outcome: author an entity with Transform + Camera, edit its projection settings,
select it as the active game camera, and navigate the editor independently.

Gate: perspective/orthographic rendering and parameter changes work without
requiring a resize; actual viewport aspect, picking, gizmos, skybox and lighting
use consistent camera data. Define projection units/ranges and camera removal,
missing-camera and invalid-active-camera behavior. Serialize/clone correctly and
handle legacy camera records without silently rewriting user files.

Include only the necessary create/add-camera, Inspector and active-selection
subset of [RYA-15 — DS6](https://linear.app/ryan-bourdais/issue/RYA-15/deliverable-set-6-scene-editing-workflow-v1).
Do not require all of DS6 or claim it complete from this subset. Verify Play/Stop
camera isolation and public API/SDK access. Do not implement engine pan/zoom rules.

### 4. Game-facing input actions

Issue: [RYA-75 — Game Input Actions](https://linear.app/ryan-bourdais/issue/RYA-75/game-input-actions-v0).

Outcome: game/script consumers read named actions, pointer position and wheel
through the public runtime interface.

Gate: coordinates and units are documented; editor focus and UI consumption
prevent unintended gameplay input; standalone and preview input behave consistently.
Bindings and camera behavior remain game-side, not a built-in strategy controller.

### 5. Minimal scripting and game lifecycle proof

Issue: [RYA-118 — Game Scripting and Lifecycle](https://linear.app/ryan-bourdais/issue/RYA-118/game-scripting-and-lifecycle-minimal-prototype-proof),
a bounded child of the broader RYA-43 scripting deliverable.

Outcome: an independently built intended-language behavior initializes, updates,
manipulates a public entity/transform and shuts down against the engine SDK.

Gate: usable diagnostics, initialization failure handling, explicit state ownership,
safe entity validity, predictable timing and reset/shutdown. Camera bindings follow
RYA-119; a transform-only behavior can establish the lifecycle first, avoiding a
camera/scripting dependency cycle. No full reflection, hot reload or physics required.

### 6. Scripted camera controller and visible grid placement

Issue: [RYA-121 — Grid Placement and Visible Building Loop](https://linear.app/ryan-bourdais/issue/RYA-121/cozy-prototype-grid-placement-and-visible-building-loop).

Outcome: game scripts pan/zoom the authored orthographic camera, map the pointer
to the ground/grid, preview a building and place it in a valid unoccupied cell.

Gate: visible valid/invalid feedback, bounded map, no placement through UI, occupancy
checks and independently editable placed instances. These rules run in game code
using the SDK, without strategy-specific engine edits. This is the first major
visible gameplay milestone; prioritize it over broad backend enhancements.

### 7. Tiny settlement simulation

Issue: [RYA-122 — One-Currency Economy and Settlement Objective](https://linear.app/ryan-bourdais/issue/RYA-122/cozy-prototype-one-currency-economy-and-settlement-objective).

Outcome: placing buildings spends currency; a few buildings produce progress over
time; a clear aggregate settlement goal creates a short playable loop.

Gate: invalid/unaffordable placement cannot mutate economy or occupancy; production
uses simulation time; all values reset correctly; completion permits continue or
restart. Rules and state remain game-owned, with no individual-agent simulation.

### 8. Runtime HUD and cozy presentation

Issue: [RYA-123 — HUD, Build Buttons and Restart Proof](https://linear.app/ryan-bourdais/issue/RYA-123/runtime-ui-cozy-prototype-hud-build-buttons-and-restart-proof),
a bounded proof under RYA-72 runtime UI.

Outcome: currency/progress, building selection, placement feedback and restart are
understandable without console commands or editor UI.

Gate: readable initial-platform layout, responsive buttons, UI input consumption,
friendly objective/completion feedback and a coherent simple palette. Runtime
services are generic; game scripts own content/layout. No full UI authoring tool,
material pipeline or dependency on editor ImGui.

### 9. Restart and preview-state isolation

Issue: [RYA-74 — Runtime Scene Management](https://linear.app/ryan-bourdais/issue/RYA-74/runtime-scene-management-v0).

Outcome: restart reliably restores the initial game; editor Stop restores authored
content without retaining temporary placements, camera edits or economy state.

Gate: repeated preview and standalone runs reset timers, occupancy, selected build
tool, currency, objective and script state; init/shutdown happen exactly as intended;
failures leave the host usable; no accumulating resource leaks. Scene replacement
must not invalidate graphics resources still needed by the restored scene.
No persistent mid-game save format is required.

### 10. Standalone package and external playtest

Issues: [RYA-120 — Standalone Packaging Proof](https://linear.app/ryan-bourdais/issue/RYA-120/cozy-prototype-standalone-packaging-proof),
[RYA-124 — End-to-End Playtest and Scope Gate](https://linear.app/ryan-bourdais/issue/RYA-124/cozy-prototype-end-to-end-playtest-and-scope-gate).

Outcome: another person launches the game without the editor or engine checkout,
understands placement/progress and finishes or restarts the tiny loop.

Gate: executable and actual resources/dependencies travel together; paths do not
depend on the launch directory; errors are actionable; one complete external
playthrough verifies camera, scripts, UI, economy and restart together. Packaging
can have an early skeleton proof; final acceptance uses the integrated prototype.
The full fishing-game packaging parent is not a prerequisite for this bounded proof.

## Recommended order and dependency gates

1. Finish RYA-111 and the remaining RYA-14 acceptance. Do not restart verified work.
2. Bound the RYA-93 refactor and prove RYA-125 with an external SDK consumer.
3. Establish RYA-119 authored cameras and RYA-75 generic input. The actual scripting
   toolchain spike can run early; RYA-118 acceptance requires the SDK proof.
4. Finish minimal RYA-118, then deliver visible RYA-121 placement/controller behavior.
5. Add RYA-122 economy and RYA-123 HUD. Begin RYA-74 lifecycle checks early and
   re-run them with all game-owned state in place.
6. Revalidate SDK consumption, complete RYA-120 distribution, then RYA-124 playtest.

Hard gameplay chain: public command/API boundary -> SDK -> scripting;
camera + input + scripting -> placement -> economy. HUD requires input/scripting.
Final playtest requires placement, economy, HUD, restart and packaging. Camera
delivery depends on the command boundary, not a completed full scripting system.
Existing authoring work is the recommended immediate work order, not a reason to
force every independent technical spike behind a new artificial dependency.

The full physics, scripting, runtime UI and fishing/diving parents must not become
implicit blockers for their explicitly bounded prototype proof issues.

## Current code: inspection entry points, not a proposed patch

Re-read current files: this snapshot was inspected on 2026-11-18 and the worktree
contains the user's in-flight edits.

- `src/CMakeLists.txt`: `bour_engine` is static and editor/game link separately,
  but the current same-source-tree build is not yet an independently consumable SDK.
- `src/ecs/components.h`: `CameraComponent` currently has FOV and clipping values,
  not a complete orthographic/projection representation.
- `src/scene/scene.c`: `init_scene_camera` creates an "Editor Camera" entity without
  Transform; `scene_update` is currently a no-op. Do not mistake this for the agreed model.
- `src/scene/scene_serialization.c`: active-camera and camera serialization need
  deliberate compatibility handling when the component representation changes.
- `src/engine/engine_runtime_internal.h` and `engine_runtime.c`: a separate
  `runtime->camera` currently drives rendering, movement and preview camera copies.
  That authority must not remain a competing game-camera source of truth.
- `src/engine/engine_runtime_inspection.c`: camera snapshots currently derive from
  runtime camera/renderer data; keep viewport picking and gizmos aligned after changes.
- `src/renderer/renderer.c`: projection is currently perspective and tied to resize;
  same-size early returns must not suppress camera-parameter changes.
- `src/renderer/camera.h`: current free-camera data mixes pose and controller policy;
  do not expose this private header as the SDK camera contract by convenience.
- `src/editor/editor_app.c` and `editor_ui.cpp`: input/capture, scene view and gizmo
  handoff are relevant to independent editor navigation and render-purpose selection.
- `src/game/game_main.c`: current standalone free-camera host is not the prototype's
  game-owned scripted controller/lifecycle implementation.
- `src/engine/engine_runtime_commands.c`: deleting a camera clears active-camera ID;
  define and test the intended missing/removed-camera policy rather than hiding it.
- `templates/starter/`: project/scene fixtures must follow the agreed camera model.

## Forecast and checkpoints

The earlier rough working forecast was visible placement in early/mid December
2026 and the tiny loop/package around **January 8–22, 2027**, approximately seven
to nine calendar weeks from this planning date. This is low-confidence planning,
not a deadline, a measured-hours estimate or a guarantee.

The independently consumed SDK, authored camera migration and actual intended-language
bridge are now explicit risks. Do not assume they are already solved or that the
earlier forecast fully priced them in. Reforecast after the RYA-125 external build
and RYA-118 language proof, then again after RYA-121 visible placement. Recent
delivery history is directional evidence only; commits omit substantial in-flight
learning/review work and cannot reliably be converted into development hours.

## Instructions for the next agent

1. Read repository `AGENTS.md` and current Linear issue scope before task work.
2. Inspect actual user edits and preserve unrelated work. No source editing unless
   the user explicitly authorizes the exact files under the repository rules.
3. Teach in coherent slices: behavior, current callers/ownership, design, then
   implementation guidance. Explain the why, not just code to copy.
4. Review real changes; distinguish compilation, headless checks, runtime exercise
   and manual visual verification. Use disposable projects, not user project data.
5. Keep public SDK/runtime/editor/game boundaries intact. Avoid general frameworks
   where a small explicit contract suffices. Do not put cozy-game rules in the engine.
6. Update existing Linear issues rather than duplicating this map. Log unrelated
   enhancements separately; ask before further priority/date/assignee changes.
7. Do not mark any epic complete from a plan, proposed code or build alone. Require
   its acceptance checks and record evidence. Do not change Git state without approval.
8. Start with the current [handoff](next-chat-handoff.md) and live Linear. As of
   2026-12-22, RYA-111 is Done; resume RYA-14's already-scoped remaining work.
   Do not ask the user to reimplement the completed scene picker/load flow.
   This roadmap itself does not authorize coding.

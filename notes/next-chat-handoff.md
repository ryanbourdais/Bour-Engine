# Handoff — Project/Scene Workflow Done; DS5 Closeout Next

Updated: 2026-12-22.

## Read first

Follow repository `AGENTS.md`: learning-first, source edits require explicit
authorization naming files; Git mutations require approval. Read live Linear
scope and preserve the dirty worktree. Do not delete `second.json` or other
user-created data as though it were an agent fixture.

## Current delivery state

RYA-111 — Editor Project and Scene File Menu V0 is Done: New/Open Project,
New/Open Scene, Save As, dirty-state Save/Discard/Cancel, labels and safe runtime
replacement. New Scene chooses a new filename and copies the minimal starter;
it neither overwrites nor produces a truly blank world. Escape no longer closes
the editor. User reports the New Scene manual workflow passed, including
duplicate refusal, Save As behavior, unsaved-work flow and Play/Stop.

The user also reported the final rendered A/B switching check with distinct
assets/catalogs passed, including edit/save isolation, selection reset and
Play/Stop. All acceptance criteria are checked and RYA-111 is Done. See the
[workflow and closeout audit](project-scene-workflow-v0.md) for the short test,
contracts, limitations and evidence. No further scene-lifecycle feature slice
is planned.

Resume DS5 / RYA-14's
already-scoped Remove from Shelf and actual asset/model validation. Read its
live scope before coding. Do not add previews, drag/drop or a broad import
pipeline to this closeout.

## Ownership to preserve

- `bour_engine` is a reusable static runtime library, not the editor/game app.
  `bour_editor` and `bour_game` are independent executable clients.
- Public APIs use opaque runtime handles, C snapshots, commands, input and render
  targets. Runtime must not depend on editor/ImGui.
- Editor owns windows/events, picker state, file creation, project context and
  replacement orchestration. Create a candidate before swapping and destroy the
  old runtime only after the current ImGui frame is rendered.
- Play clones authoring into a disposable preview; Stop discards it.
- Current rendering still uses `runtime->camera`. Scene-owned game cameras and
  independent editor navigation remain RYA-119, not completed work.

## Direction and follow-ups

The active game direction is Cozy Grid Settlement, not historical fishing or
underwater plans. Read the [cozy prototype plan](cozy-prototype-plan.md) and live
Linear; its old dates are provisional, not fresh estimates. The game should
consume an independently built SDK without game-specific engine changes.
Tagged commands, SDK, camera and actual Odin bridge remain separate work.
Generic extensible XML UI belongs to the engine; game XML screens and Odin
handlers belong to the game. Lua is later support, not an automatic Odin fallback.

Recent verification: both binaries build; filesystem/ImGui/runtime headless
checks passed, including 141 New Scene assertions. GPU calls were stubbed;
manual passes are separate evidence. Temporary harnesses were cleaned and live
project/template data were not changed by testing. No Git mutations performed.

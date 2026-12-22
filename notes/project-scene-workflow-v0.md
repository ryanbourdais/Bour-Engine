# Project and Scene Workflow V0

Updated: 2026-12-22. Implementation and validation record for
[RYA-111](https://linear.app/ryan-bourdais/issue/RYA-111/editor-project-and-scene-file-menu-v0).
The workflow and documentation are complete. The user reported the final
rendered project-isolation regression passed on 2026-12-22; RYA-111 is Done.

## Project files and descriptor

```text
project-root/
  bour.project.json
  project_assets.json
  test_scene.json
  other-scene.json
  assets/
    models/
    cubemaps/
```

`bour.project.json` currently contains exactly two fields:

```json
{
  "version": 1,
  "startup_scene": "test_scene.json"
}
```

Its containing directory is the project root. `startup_scene` is a normalized
project-relative reference to an existing regular file within that root. The
descriptor loader checks syntax, version, reference and containment before the
application attempts scene parsing and renderer initialization. Unknown or
duplicate fields are rejected. Descriptor version 1 is independent of
[scene format version 0](scene-format-v0.md).

`project_assets.json` is the persisted project-local Asset Shelf catalog, not an
asset database/import cache. A starter has an explicit empty version-1 catalog.
New/Open/Save As scene actions do not change the descriptor's startup scene or
register/unregister catalog entries.

References use `/`, not absolute paths, backslashes, drive prefixes, empty
segments, `.` or `..`. Scene references fit in 256 bytes including the null
terminator; root storage is 1024 bytes including its terminator. These are byte
limits, not Unicode character counts. See [Project Assets V0](project-assets-v0.md).

## Editor workflow

File operations are Edit-only; return from Play or Pause before switching.

| Action | Current behavior |
| --- | --- |
| File → New Project… | Choose an existing parent and new directory name; create and open the starter project. Existing destinations are refused. |
| File → Open Project… | Select `bour.project.json`; validate it and open its startup scene using its directory as the root. |
| File → New Scene… | Choose a new project-relative `.json` filename; copy the starter scene and open it. Existing destinations are refused, with no Replace prompt. |
| File → Open Scene… | Browse within the active project, select scene JSON, and open it with a fresh runtime/renderer. |
| Scene actions → Save | Save the authoring scene to its current reference. |
| File → Save Scene As… | Choose a destination; existing regular scene files require Replace confirmation. Success changes the active scene reference. |
| Scene actions → Load | Legacy reload of the current reference through the runtime command. Use File → Open Scene for full renderer-resource replacement. |

The menu bar displays compact project/scene labels, a dirty marker and full-path
tooltips. Escape no longer closes the editor; ImGui still receives keyboard
input. The native close button is separate: a general unsaved-work close/quit
gate is not delivered by this workflow.

### Starter policy

`templates/starter/test_scene.json` contains a cube, plane, sun, camera entity
and skybox entity. It is not a truly blank world. Required camera/skybox data
remain part of Scene Format V0. Independent editor/game camera ownership is
later RYA-119 work, not delivered here.

New Project copies the descriptor, scene, empty catalog and six skybox images,
and creates `assets/models/` and `assets/cubemaps/`. New Scene copies only the
scene JSON. The active project must contain the starter's referenced assets;
this action does not silently copy or overwrite assets.

New Scene is name-first, not an unnamed in-memory document. It does not save the
previous scene into the new filename. Later Save targets the newly created
scene. Pickers browse existing directories; general folder management is deferred.

## Unsaved work and failure behavior

New/Open Project and New/Open Scene share one pending file-action guard:

- Save writes the current authoring scene before proceeding. A failed save
  leaves the request unapproved and displays an error.
- Discard permits replacement without immediately erasing edits or clearing the
  dirty flag. Canceling the subsequent picker retains those edits.
- Cancel abandons the pending action and retains the current usable scene.

The editor owns descriptors, pickers, file creation, project context, dirty
tracking and replacement orchestration. The runtime is a reusable library with
no editor/ImGui dependency. `editor_app_open_pending_runtime` creates a candidate
before swapping. Success clears selection, camera capture, stale errors and
pending state, then destroys the previous runtime. Replacement happens after
`editor_ui_render`: the current ImGui frame still references the previous scene
texture. Switching does not change process cwd.

On scene parse, catalog or renderer-initialization failure, the old runtime,
scene, selection and unsaved edits remain available. The failing path is shown
and selection can be retried. Candidate creation does not eagerly GPU-import
every model; model-resource errors may still be reported later while rendering.

Creation and opening are separate operations:

- Failed New Project copying may leave an incomplete new directory; its location
  is reported. Existing destinations are not overwritten or automatically deleted.
- Failed New Scene copying may leave an incomplete new file; its path is reported.
- If a New Scene file was created but opening fails, the file stays on disk.
  The pending action becomes Open Scene, allowing retry after correcting resources.

Save/Save As use an exclusively created sibling `<scene>.tmp`, check stream and
close errors, and rename only after a successful write. Exercised failures
preserve the original destination. A pre-existing `.tmp` blocks saving and is
not deleted as though it belonged to this operation. This is not a power-loss
durability guarantee or a hostile-filesystem race-hardening claim.

## Launching and limitations

Run development editor commands from the repository root: starter lookup and
the default shader directory currently use repository-relative paths.

```sh
cmake --build src/build --target bour_editor bour_game -j 4
./src/build/bour_editor /absolute/path/to/project
```

The editor CLI still initializes `test_scene.json` within that root; it does not
automatically read the descriptor. File → Open Project honors `startup_scene`.
With no root argument, the editor uses `.`. First-run Create/Open instead of
this fallback belongs to RYA-71 and is not implemented here.

The standalone client takes an explicit root, shader directory and scene:

```sh
./src/build/bour_game \
  --project-root /absolute/path/to/project \
  --renderer-shader-directory /absolute/path/to/Bour-Engine/src/renderer/shaders \
  other-scene.json
```

It does not infer a scene from `bour.project.json`. Shaders remain independent
engine resources. Packaging automation is separate work.

Deferred: truly blank/untitled scenes, first-run selection, recents, general file
management, template frameworks, broad import/browsing, automatic startup-scene
reassignment, editor extensions and undo/redo. None is a new gate for this item.
Windows replacement behavior was not certified by the Linux checks and is not
an additional V0 acceptance gate.

## Closeout audit — 2026-12-22

| Acceptance | Evidence and result |
| --- | --- |
| New Project UI, usable starter/resources, no overwrite | User manual pass on 2026-11-12; creation/descriptor filesystem checks passed. |
| Open Project honors startup scene without cwd changes | Manual switching on 2026-11-12; descriptor/runtime and unchanged-cwd headless checks passed. |
| New/Open/Save/Save As with portable references | Implemented. New Scene manual pass on 2026-12-22 covers visible create/open, duplicate refusal, Save As distinction, unsaved flow and Play/Stop. Real IO/path/picker tests passed. |
| Failed/canceled operations preserve work | Manual guard/cancellation passes; real malformed/missing scene/catalog and simulated renderer-failure checks passed. |
| Repeated rendered A/B switching with different assets/catalogs | User reported the final requested manual regression passed on 2026-12-22, including project edit/save isolation, selection reset and Play/Stop. This supplements the GPU-stubbed headless evidence. |
| Save/load, Play/Stop, standalone launch, both builds | Manual editor passes and headless scene/preview checks. Explicit-root/resource standalone launch passed manually on 2026-10-27; current builds pass. Standalone visual launch was not rerun on 2026-12-22. |
| Document descriptor, starter policy and blank-scene deferral | This document and refreshed handoff/reference notes. |

Historical checks were not all rerun during documentation closeout: 1,419
safe-save checks, 298 destination checks, 44 Open Scene source checks, 36 Save As
and 32 Open picker checks, 1,072 mocked replacement assertions, 124 real-runtime
integration assertions and 141 New Scene assertions. These are different
temporary harnesses, not one permanent test suite. Fixtures/binaries were
cleaned and live project/template hashes were unchanged. Scripted ImGui activation
proves picker logic, not mouse interaction or GPU correctness; manual reports
are recorded separately.

### Final manual project-isolation check — passed

Use two disposable projects created/opened through the UI with visibly different
supported assets and catalog contents. No new feature work is needed.

1. Open A, B, then A repeatedly. Each should render its own assets and show its
   own Shelf catalog, without retained assets from the other project.
2. Select/edit/save an entity in B, reopen A, and confirm A's scene/catalog did
   not change. Selection should clear and Play/Stop should still work.

The user reported this check passed on 2026-12-22. All acceptance checkboxes are
checked and RYA-111 is Done. Resume already-scoped DS5 / RYA-14 Remove from Shelf
and final asset validation. Do not restart completed scene-workflow implementation.

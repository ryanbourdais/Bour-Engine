#pragma once

#include "editor_scene_files.h"
#include "../engine/engine_runtime.h"

#include <string>
#include <vector>

struct EditorSceneSavePickerState {
    std::string directory_reference;
    std::vector<EditorSceneFileEntry> entries;
    std::string error;

    char filename[ENGINE_RUNTIME_SCENE_PATH_MAX_LENGTH] = {0};

    bool directory_loaded = false;
    EditorSceneSaveDestination pending_overwrite = {};
};

enum class EditorSceneSavePickerMode {
    SaveAs,
    CreateNew
};

enum class EditorSceneSavePickerResult {
    None,
    Selected,
    Canceled
};

EditorSceneSavePickerResult editor_scene_save_picker_draw(
   EditorSceneSavePickerState &state,
   bool requested,
   EditorSceneSavePickerMode mode,
   const char *project_root,
   const char *current_scene_path,
   const char *operation_error,
   std::string &out_scene_reference
);

struct EditorSceneOpenPickerState {
    std::string directory_reference;
    std::vector<EditorSceneFileEntry> entries;
    std::string error;
    std::string selected_filename;
    bool directory_loaded = false;
};

enum class EditorSceneOpenPickerResult {
    None,
    Selected,
    Canceled
};

EditorSceneOpenPickerResult editor_scene_open_picker_draw(
    EditorSceneOpenPickerState &state,
    bool requested,
    const char *project_root,
    const char *current_scene_path,
    const char *operation_error,
    std::string &out_scene_reference
);

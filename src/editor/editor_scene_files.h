#pragma once

#include <string>
#include <vector>

struct EditorSceneFileEntry {
    std::string name;
    std::string project_relative_path;
    bool is_directory;
};

struct EditorSceneSaveDestination {
    std::string project_relative_path;
    bool already_exists;
};

bool editor_scene_files_list(
    const char *project_root,
    const std::string &directory_reference,
    std::vector<EditorSceneFileEntry> &out_entries,
    std::string &out_error
);

bool editor_scene_save_destination_validate(
    const char *project_root,
    const std::string &directory_reference,
    const std::string &filename,
    EditorSceneSaveDestination &out_destination,
    std::string &out_error
);

bool editor_scene_open_source_validate(
    const char *project_root,
    const std::string &directory_reference,
    const std::string &filename,
    std::string &out_scene_reference,
    std::string &out_error
);


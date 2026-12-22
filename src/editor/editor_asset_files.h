#pragma once

#include <string>
#include <vector>

struct EditorAssetFileEntry {
    std::string name;
    std::string project_relative_path;
    bool is_directory;
};

bool editor_asset_files_list(
    const char *project_root,
    const std::string &directory_reference,
    std::vector<EditorAssetFileEntry> &out_entries,
    std::string &out_error
);

#pragma once

#include <string>
#include <vector>

struct EditorProjectDirectoryEntry {
    std::string name;
    std::string absolute_path;
    bool is_directory;
};

struct EditorProjectDirectory {
    std::string absolute_path;
    std::string parent_path;
    std::vector<EditorProjectDirectoryEntry> entries;
};

bool editor_project_directory_read(
    const char *directory_path,
    EditorProjectDirectory &out_directory,
    std::string &out_error
);

#pragma once

#include <string>

enum class EditorProjectPickerResult {
    None,
    Selected,
    Canceled
};

EditorProjectPickerResult editor_project_picker_draw(
    bool requested,
    const char *starting_directory,
    const char *operation_error,
    std::string &out_descriptor_path
);

EditorProjectPickerResult editor_project_create_picker_draw(
    bool requested,
    const char *starting_directory,
    const char *operation_error,
    std::string &out_parent_directory,
    std::string &out_project_name
);

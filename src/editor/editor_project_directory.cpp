#include "editor_project_directory.h"

#include <algorithm>
#include <filesystem>
#include <stdbool.h>
#include <system_error>
#include <utility>

namespace fs = std::filesystem;

bool editor_project_directory_read(
    const char *directory_path,
    EditorProjectDirectory &out_directory,
    std::string &out_error
)
{
    out_error.clear();

    if (directory_path == nullptr || directory_path[0] == '\0')
    {
        out_error = "Choose a directory to browse.";
        return false;
    }

    std::error_code error;
    fs::path directory = fs::canonical(fs::u8path(directory_path), error);

    if (error)
    {
        out_error = "Cannot resolve directory: " + error.message();
        return false;
    }

    fs::directory_iterator iterator(directory, error);
    fs::directory_iterator end;

    if (error)
    {
        out_error = "Cannot open directory: " + error.message();
        return false;
    }

    EditorProjectDirectory candidate;
    candidate.absolute_path = directory.u8string();
    candidate.parent_path = directory.parent_path().u8string();

    for (; iterator != end; iterator.increment(error))
    {
        const fs::directory_entry &entry = *iterator;
        fs::file_status status = entry.symlink_status(error);

        if (error)
        {
            out_error = "Cannot inspect directory entry: " + error.message();
            return false;
        }

        if (fs::is_symlink(status))
        {
            continue;
        }

        bool is_directory = fs::is_directory(status);
        bool is_descriptor =
            fs::is_regular_file(status) &&
            entry.path().filename() == "bour.project.json";

        if (!is_directory && !is_descriptor)
        {
            continue;
        }

        candidate.entries.push_back({
            entry.path().filename().u8string(),
            entry.path().u8string(),
            is_directory
        });
    }

    if (error)
    {
        out_error = "Directory listing failed: " + error.message();
        return false;
    }
    
    std::sort(
        candidate.entries.begin(),
        candidate.entries.end(),
        [](const EditorProjectDirectoryEntry &left,
           const EditorProjectDirectoryEntry &right)
        {
            if (left.is_directory != right.is_directory)
            {
                return left.is_directory;
            }

            return left.name < right.name;
        }
    );

    out_directory = std::move(candidate);
    return true;
}

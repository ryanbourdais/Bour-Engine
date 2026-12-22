#include "editor_asset_files.h"

#include <algorithm>
#include <filesystem>
#include <system_error>
#include <utility>

namespace fs = std::filesystem;

static bool path_is_within(
    const fs::path &path,
    const fs::path &root
)
{
    auto path_part = path.begin();

    for (auto root_part = root.begin();
         root_part != root.end();
         ++root_part, ++path_part)
    {
        if (path_part == path.end() || *path_part != *root_part)
        {
            return false;
        }
    }
    return true;
}

bool editor_asset_files_list(
    const char *project_root,
    const std::string &directory_reference,
    std::vector<EditorAssetFileEntry> &out_entries,
    std::string &out_error
)
{
    out_error.clear();

    if (project_root == nullptr ||
        project_root[0] == '\0' ||
        directory_reference.empty() ||
        directory_reference.find(':') != std::string::npos ||
        directory_reference.find('\\') != std::string::npos)
    {
        out_error = "Invalid project root or directory reference.";
        return false;
    }

    fs::path reference = fs::u8path(directory_reference);

    if (reference.has_root_path())
    {
        out_error = "The directory reference must be project-relative.";
        return false;
    }

    for (const auto &part : reference)
    {
        if (part == "." || part == "..")
        {
            out_error = "Directory references cannot contain '.' or '..'.";
            return false;
        }
    }

    std::error_code error;
    fs::path project = fs::canonical(fs::u8path(project_root), error);

    if (error)
    {
        out_error = "Cannot resolve project root: " + error.message();
        return false;
    }

    fs::path expected_models = project / "assets" / "models";
    fs::path models = fs::canonical(expected_models, error);

    if (error)
    {
        out_error = "Cannot resolve model directory: " + error.message();
        return false;
    }

    if (models != expected_models)
    {
        out_error = "The model directory cannot pass through symlinks.";
        return false;
    }

    fs::path directory = fs::canonical(project / reference, error);

    if (error)
    {
        out_error = "Cannot resolve selected directory: " + error.message();
        return false;
    }

    if (!path_is_within(directory, models))
    {
        out_error = "Navigation is limited to assets/models/.";
        return false;
    }

    fs::directory_iterator iterator(directory, error);
    fs::directory_iterator end;

    if (error)
    {
        out_error = "Cannot list directory: " + error.message();
        return false;
    }

    std::vector<EditorAssetFileEntry> entries;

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
        bool is_model =
            fs::is_regular_file(status) &&
            entry.path().extension() == ".gltf";

        if (!is_directory && !is_model)
        {
            continue;
        }

        std::string relative =
            entry.path().lexically_relative(project).generic_u8string();

       if (relative.find(':') != std::string::npos ||
           relative.find('\\') != std::string::npos)
       {
           continue;
       }

       entries.push_back({
            entry.path().filename().u8string(),
            std::move(relative),
            is_directory
        });
    }

    if (error)
    {
        out_error = "Directory listing failed: " + error.message();
        return false;
    }

    std::sort(
        entries.begin(),
        entries.end(),
        [](const EditorAssetFileEntry &left,
           const EditorAssetFileEntry &right)
        {
            if (left.is_directory != right.is_directory)
            {
                return left.is_directory;
            }

            return left.name < right.name;
        }
    );

    out_entries = std::move(entries);
    return true;
}

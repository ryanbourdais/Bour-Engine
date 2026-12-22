#include "editor_scene_files.h"
#include "../core/project_paths.h"
#include "../engine/engine_runtime.h"

#include <cctype>
#include <algorithm>
#include <execution>
#include <filesystem>
#include <string>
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

bool editor_scene_files_list(
    const char *project_root,
    const std::string &directory_reference,
    std::vector<EditorSceneFileEntry> &out_entries,
    std::string &out_error
)
{
    out_error.clear();

    if (project_root == nullptr ||
        project_root[0] == '\0' ||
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

    fs::path directory = fs::canonical(
        directory_reference.empty() ? project : project / reference,
        error
    );

    if (error)
    {
        out_error = "Cannot resolve selected directory: " + error.message();
        return false;
    }

    if (!path_is_within(directory, project))
    {
        out_error = "Navigation is limited to the active project.";
        return false;
    }

    fs::directory_iterator iterator(directory, error);
    fs::directory_iterator end;

    if (error)
    {
        out_error = "Cannot list directory: " + error.message();
        return false;
    }

    std::vector<EditorSceneFileEntry> entries;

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

        const std::string filename = entry.path().filename().u8string();

        bool is_scene_candidate =
            fs::is_regular_file(status) &&
            entry.path().extension() == ".json" &&
            filename != "bour.project.json" &&
            filename != "project_assets.json";

        if (!is_directory && !is_scene_candidate)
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
        [](const EditorSceneFileEntry &left,
           const EditorSceneFileEntry &right)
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

bool editor_scene_save_destination_validate(
    const char *project_root,
    const std::string &directory_reference,
    const std::string &filename,
    EditorSceneSaveDestination &out_destination,
    std::string &out_error
)
{
    out_error.clear();

    auto fail = [&](const std::string &message)
    {
        out_error = message;
        return false;
    };

    if (project_root == nullptr || project_root[0] == '\0' ||
            directory_reference.find('\0') != std::string::npos)
    {
        return fail("Invalid project root or director reference.");
    }

    if (filename.empty() ||
        filename.find_first_of("/\\:<>\"|?*") != std::string::npos ||
        filename.back() == ' ' ||
        filename.back() == '.')
    {
        return fail("Enter a single valid scene filename ending in .json.");
    }

    for (unsigned char character : filename)
    {
        if (character < 0x20 || character == 0x7f)
        {
            return fail("Scene filenames cannot contain control characters.");
        }
    }

    if (fs::u8path(filename).extension() != ".json")
    {
        return fail("Scene filenames must end in .json.");
    }

    std::string lowercase_name = filename;

    std::transform(
        lowercase_name.begin(), 
        lowercase_name.end(), 
        lowercase_name.begin(), 
        [](unsigned char character)
        {
            return static_cast<char>(std::tolower(character));
        }
    );

    if (lowercase_name == "bour.project.json" ||
        lowercase_name == "project_assets.json")
    {
        return fail("That filename is reserved for project metadata.");
    }

    const std::string device_name =
        lowercase_name.substr(0, lowercase_name.find('.'));

    const bool numbered_device =
        device_name.size() == 4 &&
        (device_name.compare(0, 3, "com") == 0 ||
        device_name.compare(0, 3, "lpt") == 0) &&
        device_name[3] >= '1' &&
        device_name[3] <= '9';

    if (device_name == "con" ||
        device_name == "prn" ||
        device_name == "aux" ||
        device_name == "nul" ||
        numbered_device)
    {
        return fail("That filename is reserved on Windows.");
    }

    std::string reference = directory_reference.empty()
        ? filename
        : directory_reference + "/" + filename;

    if (reference.size() >= ENGINE_RUNTIME_SCENE_PATH_MAX_LENGTH)
    {
        return fail("The project-relative scene path is too long.");
    }

    std::error_code error;
    fs::path project = fs::canonical(fs::u8path(project_root), error);

    if (error)
    {
        return fail("Cannot resolve project root: " + error.message());
    }

    const std::string project_text = project.u8string();

    char resolved[
        ENGINE_RUNTIME_PROJECT_ROOT_MAX_LENGTH +
        ENGINE_RUNTIME_SCENE_PATH_MAX_LENGTH
    ];

    if (project_path_resolve(
            project_text.c_str(), 
            reference.c_str(), 
            resolved, 
            sizeof(resolved)
        ) != PROJECT_PATH_OK)
    {
        return fail("The scene path must be normalized and project-relative.");
    }

    const fs::path destination = fs::u8path(resolved);

    fs::path parent = fs::canonical(destination.parent_path(), error);

    if (error)
    {
        return fail("Cannot resolve destination folder: " + error.message());
    }

    if (!path_is_within(parent, project))
    {
        return fail("The destination must remain inside the active project.");
    }

    const bool parent_is_directory = fs::is_directory(parent, error);

    if (error || !parent_is_directory)
    {
        return fail("Choose an existing destination folder.");
    }

    fs::file_status status = fs::symlink_status(destination, error);

    if (error && error != std::errc::no_such_file_or_directory)
    {
        return fail("Cannot inspect destination: " + error.message());
    }

    const bool already_exists =
        status.type() != fs::file_type::not_found;

    if (already_exists && (error || !fs::is_regular_file(status)))
    {
        return fail(
            "The destination must be a new file or an existing regular file."
        );
    }

    EditorSceneSaveDestination candidate = {
        std::move(reference),
        already_exists
    };

    out_destination = std::move(candidate);
    return true;
}

bool editor_scene_open_source_validate(
    const char *project_root,
    const std::string &directory_reference,
    const std::string &filename,
    std::string &out_scene_reference,
    std::string &out_error
)
{
    EditorSceneSaveDestination candidate = {};

    if (!editor_scene_save_destination_validate(
            project_root, 
            directory_reference, 
            filename, 
            candidate, 
            out_error
        ))
    {
        return false;
    }

    if (!candidate.already_exists)
    {
        out_error = "The selected scene file no longer exists.";
        return false;
    }

    out_scene_reference = std::move(candidate.project_relative_path);
    return true;
}

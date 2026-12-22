#include "editor_project_files.h"
#include "editor_scene_files.h"
#include "../core/json_string.h"
#include "../core/project_paths.h"

#include <fstream>
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <ios>
#include <string>
#include <system_error>
#include <vector>

#define JSMN_STATIC
#define JSMN_STRICT
#include <jsmn.h>

namespace fs = std::filesystem;

bool editor_project_create_from_template(
    const char *template_root,
    const char *destination_root,
    char *out_project_root,
    size_t project_root_capacity,
    char *out_error,
    size_t error_capacity
)
{
    if (out_error == nullptr || error_capacity == 0)
    {
        return false;
    }

    out_error[0] = '\0';

    auto fail = [&](const std::string &message)
    {
        std::snprintf(out_error, error_capacity, "%s", message.c_str());
        return false;
    };

    if (template_root == nullptr || template_root[0] == '\0' ||
        destination_root == nullptr || destination_root[0] == '\0' ||
        out_project_root == nullptr || project_root_capacity == 0)
    {
        return fail("Invalid project creation arguments.");
    }
    
    std::error_code error;
    fs::path source = fs::canonical(fs::u8path(template_root), error);

    if (error)
    {
        return fail("Cannot resolve starter template: " + error.message());
    }

    const char *required_files[] = {
        "bour.project.json",
        "project_assets.json",
        "test_scene.json"
    };

    for (const char *name : required_files)
    {
        bool regular = fs::is_regular_file(source / name, error);

        if (error || !regular)
        {
            return fail(std::string("Missing or unreadable template file: ") + name);
        }
    }

    fs::path requested = fs::u8path(destination_root);
    fs::path name = requested.filename();

    if (name.empty() || name == "." || name == "..")
    {
        return fail("Choose a new project directory name");
    }

    fs::path parent = fs::canonical(
        requested.has_parent_path() ? requested.parent_path() : fs::path("."),
        error
    );

    if (error)
    {
        return fail("Cannot resolve destination parent: " + error.message());
    }

    fs::path destination = parent / name;
    std::string destination_text = destination.u8string();

    if (destination_text.size() >= project_root_capacity)
    {
        return fail("The destination project path is too long.");
    }

    auto common = std::mismatch(
        source.begin(), source.end(), 
        destination.begin(), destination.end()
    );

    if (common.first == source.end())
    {
        return fail("The destination cannot be inside the starter template");
    }

    std::vector<fs::path> directories;
    std::vector<fs::path> files;

    fs::recursive_directory_iterator iterator(source,error);
    fs::recursive_directory_iterator end;

    if (error)
    {
        return fail("Cannot inspect starter template: " + error.message());
    }

    for (; iterator != end; iterator.increment(error))
    {
        fs::file_status status = iterator->symlink_status(error);

        if (error)
        {
            return fail("Cannot inspect template entry: " + error.message());
        }

        fs::path relative = iterator->path().lexically_relative(source);

        if (fs::is_symlink(status))
        {
            return fail("Starter templates cannot contain symlinks.");
        }

        if (fs::is_directory(status))
        {
            directories.push_back(relative);
        }
        else if (fs::is_regular_file(status))
        {
            if (relative != fs::path("bour.project.json"))
            {
                files.push_back(relative);
            }
        }
        else
        {
            return fail("Starter templates can contain only files and directories.");
        }
    }

    if (error)
    {
        return fail("Template inspection failed: " + error.message());
    }

    if (!fs::create_directory(destination, error))
    {
        return fail(
            error
            ? "Cannot create project directory: " + error.message()
            : "The destination already exists; nothing was overwritten."
        );
    }

    auto copy_failed = [&](const std::string &message)
    {
        return fail(
            message + " Incomplete project retained at: " + destination_text
        );
    };

    directories.push_back(fs::path("assets") / "models");
    directories.push_back(fs::path("assets") / "cubemaps");

    for (const fs::path &relative : directories)
    {
        fs::create_directories(destination/relative, error);

        if (error)
        {
            return copy_failed("Cannot create project folders: " + error.message());
        }
    }

    for (const fs::path &relative : files)
    {
        if (!fs::copy_file(
                source / relative, 
                destination / relative,
                fs::copy_options::none,
                error
            ))
        {
            return copy_failed("Cannot copy starter file: " + error.message());
        }
    }

    if (!fs::copy_file(
            source / "bour.project.json", 
            destination / "bour.project.json",
            fs::copy_options::none,
            error
        ))
    {
        return copy_failed("Cannot copy project descriptor: " + error.message());
    }

    std::snprintf(
        out_project_root,
        project_root_capacity,
        "%s",
        destination_text.c_str()
    );

    return true;
}

bool editor_project_create_scene_from_template(
    const char *template_scene_path,
    const char *project_root,
    const char *scene_reference,
    char *out_error,
    size_t error_capacity
)
{
    if (out_error == nullptr || error_capacity == 0)
    {
        return false;
    }

    out_error[0] = '\0';

    auto fail = [&](const std::string &message)
    {
        std::snprintf(out_error, error_capacity, "%s", message.c_str());
        return false;
    };

    if (template_scene_path == nullptr || template_scene_path[0] == '\0' ||
        scene_reference == nullptr || scene_reference[0] == '\0')
    {
        return fail("Invalid scene creation arguments.");
    }

    const std::string reference = scene_reference;
    const size_t separator = reference.find_last_of('/');

    const std::string directory = separator == std::string::npos
        ? ""
        : reference.substr(0, separator);
    const std::string filename = separator == std::string::npos
        ? reference
        : reference.substr(separator + 1);

    EditorSceneSaveDestination destination = {};
    std::string validation_error;

    if (!editor_scene_save_destination_validate(
            project_root,
            directory,
            filename,
            destination,
            validation_error
        ))
    {
        return fail(validation_error);
    }

    if (destination.already_exists)
    {
        return fail("That scene already exists. Choose a new filename.");
    }

    if (destination.project_relative_path != reference)
    {
        return fail("The scene path must be normalized and project-relative.");
    }

    char resolved[
        EDITOR_PROJECT_ROOT_CAPACITY + EDITOR_PROJECT_SCENE_CAPACITY
    ];

    if (project_path_resolve(
            project_root,
            destination.project_relative_path.c_str(),
            resolved,
            sizeof(resolved)
        ) != PROJECT_PATH_OK)
    {
        return fail("Cannot resolve the new scene path.");
    }

    std::error_code error;
    const fs::path source = fs::u8path(template_scene_path);
    const fs::file_status status = fs::symlink_status(source, error);

    if (error || !fs::is_regular_file(status))
    {
        return fail("The starter scene is missing or is not a regular file.");
    }

    if (!fs::copy_file(
            source,
            fs::u8path(resolved),
            fs::copy_options::none,
            error
        ))
    {
        return fail(
            "Cannot create scene: " + error.message() +
            ". An incomplete destination may remain at: " +
            destination.project_relative_path
        );
    }

    return true;
}

bool editor_project_load_descriptor(
    const char *descriptor_path,
    EditorProjectInfo *out_project,
    char *out_error,
    size_t error_capacity
)
{
    if (out_error == nullptr || error_capacity == 0)
    {
        return false;
    }

    out_error[0] = '\0';

    auto fail = [&](const std::string &message)
    {
        std::snprintf(out_error, error_capacity, "%s", message.c_str());
        return false;
    };

    if (descriptor_path == nullptr || descriptor_path[0] == '\0' ||
        out_project == nullptr)
    {
        return fail("Invalid project descriptor arguments.");
    }

    std::error_code error;
    fs::path descriptor = fs::canonical(
        fs::u8path(descriptor_path), error
    );

    if (error)
    {
        return fail("Cannot resolve project descriptor: " + error.message());
    }

    std::ifstream file(descriptor, std::ios::binary | std::ios::ate);

    if (!file)
    {
        return fail("Cannot open project descriptor.");
    }

    constexpr std::streamoff max_descriptor_size = 64 * 1024;
    std::streamoff length = file.tellg();

    if (length <= 0 || length > max_descriptor_size)
    {
        return fail("Project descriptor is empty, unreadable, or too large.");
    }
    
    std::string json(static_cast<size_t>(length), '\0');

    file.seekg(0);

    if (!file.read(json.data(), static_cast<std::streamsize>(json.size())))
    {
        return fail("Cannot read project descriptor.");
    }

    if (json.find('\0') != std::string::npos)
    {
        return fail("Project descriptor contains an embedded null byte.");
    }

    jsmn_parser parser;
    jsmn_init(&parser);

    jsmntok_t tokens[5];

    int token_count = jsmn_parse(
        &parser, json.data(), json.size(), tokens, 5
    );

    if (token_count != 5 ||
        tokens[0].type != JSMN_OBJECT ||
        tokens[0].size != 2)
    {
        return fail("Expected a project object with version and startup_scene.");
    }

    auto gap_matches = [&](size_t start, size_t end, const char *expected)
    {
        if (start > end || end > json.size())
        {
            return false;
        }

        for (size_t index = start; index < end; index++)
        {
            char character = json[index];

            if (character == ' ' || character == '\t' ||
                character == '\r' || character == '\n')
            {
                continue;
            }

            if (*expected == '\0' || character != *expected)
            {
                return false;
            }

            expected++;
        }

        return *expected == '\0';
    };

    auto token_equals = [&](const jsmntok_t &token, const char *text)
    {
        return json.compare(
            static_cast<size_t>(token.start),
            static_cast<size_t>(token.end - token.start),
            text
        ) == 0;
    };

    if (!gap_matches(0, tokens[0].start, "") ||
        !gap_matches(tokens[0].end, json.size(), ""))
    {
        return fail("Unexpected data outside the project object.");
    }

    EditorProjectInfo candidate = {0};
    bool found_version = false;
    bool found_scene = false;
    size_t cursor = static_cast<size_t>(tokens[0].start) + 1;

    for (int field = 0; field < 2; field++)
    {
        const jsmntok_t &key = tokens[1 + field * 2];
        const jsmntok_t &value = tokens[2 + field * 2];

        if (key.type != JSMN_STRING || key.size != 1 ||
            value.size != 0)
        {
            return fail("Invalid project descriptor field.");
        }

        if (token_equals(key, "version"))
        {
            if (found_version ||
                value.type != JSMN_PRIMITIVE ||
                !token_equals(value, "1"))
            {
                return fail("Unsupported or duplicate project version.");
            }

            found_version = true;
        }
        else if (token_equals(key, "startup_scene"))
        {
            if (found_scene || value.type != JSMN_STRING ||
                !json_string_decode(
                    json.data() + value.start, 
                    static_cast<size_t>(value.end - value.start),
                    candidate.startup_scene,
                    sizeof(candidate.startup_scene)
                ))
            {
                return fail("Invalid or duplicate startup_scene.");
            }
           found_scene = true;
        }
        else
        {
            return fail("Unknown project descriptor field.");
        }

        bool string_value = value.type == JSMN_STRING;

        size_t value_start =
            static_cast<size_t>(value.start) - (string_value ? 1 : 0);

        if (!gap_matches(
                cursor, static_cast<size_t>(key.start) - 1,
                field == 0 ? "" : ","
            ) ||
            !gap_matches(
                static_cast<size_t>(key.end) + 1, value_start, ":"
            ))
        {
            return fail("Invalid project descriptor punctuation.");
        }
        
        cursor = static_cast<size_t>(value.end) + (string_value ? 1 : 0);
    }

    if (!found_version || !found_scene ||
        !gap_matches(cursor, static_cast<size_t>(tokens[0].end) - 1, ""))
    {
        return fail("Incomplete or malformed project descriptor.");
    }

    fs::path root = descriptor.parent_path();
    std::string root_text = root.u8string();

    if (root_text.size() >= sizeof(candidate.project_root))
    {
        return fail("Project root exceeds the supported path length.");
    }

    std::snprintf(
        candidate.project_root, 
        sizeof(candidate.project_root), 
        "%s",
        root_text.c_str()
    );
   
    char resolved_scene[
        EDITOR_PROJECT_ROOT_CAPACITY + EDITOR_PROJECT_SCENE_CAPACITY
    ];

    if (project_path_resolve(
            candidate.project_root, 
            candidate.startup_scene, 
            resolved_scene, 
            sizeof(resolved_scene)
        ) != PROJECT_PATH_OK)
    {
        return fail("startup_scene must be a normalized project-relative path.");
    }

    fs::path scene = fs::canonical(fs::u8path(resolved_scene), error);

    if (error)
    {
        return fail("Cannot resolve startup scene: " + error.message());
    }

    auto common = std::mismatch(
        root.begin(), root.end(), scene.begin(), scene.end()
    );

    if (common.first != root.end())
    {
        return fail("The startup scene resolves outside the project.");
    }

    bool regular = fs::is_regular_file(scene, error);

    if (error || !regular)
    {
        return fail("The startup scene must be a existing regular file.");
    }

    *out_project = candidate;
    return true;
}







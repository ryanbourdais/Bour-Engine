#include "editor_project_picker.h"
#include "editor_project_directory.h"

#include "imgui.h"

#include <cstdio>
#include <filesystem>
#include <string>
#include <utility>

EditorProjectPickerResult editor_project_picker_draw(
    bool requested,
    const char *starting_directory,
    const char *operation_error,
    std::string &out_descriptor_path
)
{
    static EditorProjectDirectory directory;
    static std::string error;
    static std::string selected_descriptor;
    static char address[4096] = {0};

    auto navigate = [&](const char *path)
    {
        EditorProjectDirectory candidate;

        if (!editor_project_directory_read(path, candidate, error))
        {
            return false;
        }

        if (candidate.absolute_path.size() >= sizeof(address))
        {
            error = "This directory path exceeds the picker's address limit.";
            return false;
        }

        directory = std::move(candidate);
        selected_descriptor.clear();

        std::snprintf(
            address, sizeof(address), "%s",
            directory.absolute_path.c_str()
   );

        return true;
    };

    if (requested && !ImGui::IsPopupOpen("Open Project"))
    {
        directory = {};
        selected_descriptor.clear();
        address[0] = '\0';

        navigate(starting_directory);
        ImGui::OpenPopup("Open Project");
    }

    const ImVec2 display = ImGui::GetIO().DisplaySize;

    ImGui::SetNextWindowSize(
        ImVec2(display.x * 0.75f, display.y * 0.65f),
        ImGuiCond_Appearing
    );

    EditorProjectPickerResult result = EditorProjectPickerResult::None;

    if (ImGui::BeginPopupModal("Open Project"))
    {
        if (!requested)
        {
            ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
            return result;
        }

        std::string requested_directory;
        
        ImGui::InputText("Location", address, sizeof(address));
        ImGui::SameLine();

        ImGui::BeginDisabled(address[0] == '\0');

        if (ImGui::Button("Go"))
        {
            requested_directory = address;
        }

        ImGui::EndDisabled();

        ImGui::BeginDisabled(
            directory.absolute_path.empty() ||
            directory.parent_path == directory.absolute_path
        );

        if (ImGui::Button("Up"))
        {
            requested_directory = directory.parent_path;
        }

        ImGui::EndDisabled();

        if (!error.empty())
        {
            ImGui::TextWrapped("%s", error.c_str());
        }

        if (operation_error != nullptr && operation_error[0] != '\0')
        {
            ImGui::TextWrapped("%s", operation_error);
        }

        if (ImGui::BeginChild(
                "Project Locations",
                ImVec2(0.0f, -ImGui::GetFrameHeightWithSpacing()),
                ImGuiChildFlags_Borders
            ))
        {
            for (const EditorProjectDirectoryEntry &entry : directory.entries)
            {
                ImGui::PushID(entry.absolute_path.c_str());

                std::string label = entry.is_directory
                    ? "[Folder] " + entry.name
                    : entry.name;

                if (ImGui::Selectable(
                        label.c_str(),
                        !entry.is_directory &&
                            selected_descriptor == entry.absolute_path
                    ))
                {
                    if (entry.is_directory)
                    {
                        requested_directory = entry.absolute_path;
                    }
                    else {
                        selected_descriptor = entry.absolute_path;
                    }
                }

                ImGui::PopID();
            }

            if (directory.entries.empty() && error.empty())
            {
                ImGui::TextUnformatted(
                    "No folders or bour.project.json files here."
                );
            }
        }

        ImGui::EndChild();

        if (!requested_directory.empty())
        {
            navigate(requested_directory.c_str());
        }

        ImGui::BeginDisabled(selected_descriptor.empty());

        if (ImGui::Button("Open"))
        {
            out_descriptor_path = selected_descriptor;
            result = EditorProjectPickerResult::Selected;
        }

        ImGui::EndDisabled();
        ImGui::SameLine();

        if (ImGui::Button("Cancel"))
        {
            result = EditorProjectPickerResult::Canceled;
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }

    return result;
}

EditorProjectPickerResult editor_project_create_picker_draw(
    bool requested,
    const char *starting_directory,
    const char *operation_error,
    std::string &out_parent_directory,
    std::string &out_project_name
)
{
    static EditorProjectDirectory directory;
    static std::string error;
    static char address[4096] = {0};
    static char project_name[128] = {0};

    auto navigate = [&](const char *path)
    {
        EditorProjectDirectory candidate;

        if (!editor_project_directory_read(path, candidate, error))
        {
            return false;
        }

        if (candidate.absolute_path.size() >= sizeof(address))
        {
            error = "This directory path exceeds the picker's address limit.";
            return false;
        }

        directory = std::move(candidate);

        std::snprintf(
            address,
            sizeof(address),
            "%s",
            directory.absolute_path.c_str()
        );

        return true;
    };

    if (requested && !ImGui::IsPopupOpen("New Project from Starter"))
    {
        directory = {};
        error.clear();
        address[0] = '\0';
        project_name[0] = '\0';

        navigate(starting_directory);
        ImGui::OpenPopup("New Project from Starter");
    }

    const ImVec2 display = ImGui::GetIO().DisplaySize;

    ImGui::SetNextWindowSize(
        ImVec2(display.x * 0.75f, display.y * 0.65f),
        ImGuiCond_Appearing
    );

    EditorProjectPickerResult result = EditorProjectPickerResult::None;

    if (ImGui::BeginPopupModal("New Project from Starter"))
    {
        if (!requested)
        {
            ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
            return result;
        }
        
        std::string requested_directory;

        ImGui::InputText("Location", address, sizeof(address));
        ImGui::SameLine();

        ImGui::BeginDisabled(address[0] == '\0');

        if (ImGui::Button("Go"))
        {
            requested_directory = address;
        }

        ImGui::EndDisabled();

        ImGui::BeginDisabled(
            directory.absolute_path.empty() ||
            directory.parent_path == directory.absolute_path
        );

        if (ImGui::Button("Up"))
        {
            requested_directory = directory.parent_path;
        }

        ImGui::EndDisabled();

        if (!error.empty())
        {
            ImGui::TextWrapped("%s", error.c_str());
        }

        if (operation_error != nullptr && operation_error[0] != '\0')
        {
            ImGui::TextWrapped("%s", operation_error);
        }

        if (ImGui::BeginChild(
                "New Project Locations",
                ImVec2(0.0f, -2.0f * ImGui::GetFrameHeightWithSpacing()),
                ImGuiChildFlags_Borders
            ))
        {
            for (const EditorProjectDirectoryEntry &entry : directory.entries)
            {
                if (!entry.is_directory)
                {
                    continue;
                }

                ImGui::PushID(entry.absolute_path.c_str());

                std::string label = "[Folder] " + entry.name;

                if (ImGui::Selectable(label.c_str()))
                {
                    requested_directory = entry.absolute_path;
                }

                ImGui::PopID();
            }
        }

        ImGui::EndChild();

        if (!requested_directory.empty())
        {
            navigate(requested_directory.c_str());
        }

        ImGui::InputText(
            "Project Name",
            project_name,
            sizeof(project_name)
        );

        const std::string name = project_name;

        const bool valid_name =
            !name.empty() &&
            name != "." &&
            name != ".." &&
            name.find_first_of("/\\:") == std::string::npos;

        ImGui::BeginDisabled(
            directory.absolute_path.empty() || !valid_name
        );

        if (ImGui::Button("Create"))
        {
            out_parent_directory = directory.absolute_path;
            out_project_name = name;
            result = EditorProjectPickerResult::Selected;
        }

        ImGui::EndDisabled();
        ImGui::SameLine();

        if (ImGui::Button("Cancel"))
        {
            result = EditorProjectPickerResult::Canceled;
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }

    return result;
}


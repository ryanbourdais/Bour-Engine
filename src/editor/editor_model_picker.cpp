#include "editor_model_picker.h"
#include "editor_asset_files.h"

#include "imgui.h"

#include <string>
#include <vector>

bool editor_model_picker_draw(
    const char *project_root,
    std::string &out_model_path,
    std::string &out_display_name
)
{
    static std::string directory = "assets/models";
    static std::vector<EditorAssetFileEntry> entries;
    static std::string error;
    static std::string selected_path;
    static std::string selected_name;

    if (ImGui::Button("Browse..."))
    {
        directory = "assets/models";
        entries.clear();
        selected_path.clear();
        selected_name.clear();

        editor_asset_files_list(
            project_root, directory, entries, error
        );

        ImGui::OpenPopup("Choose Project Model");
    }

    const ImVec2 display_size = ImGui::GetIO().DisplaySize;

    ImGui::SetNextWindowSize(
        ImVec2(display_size.x * 0.75f, display_size.y * 0.65f),
        ImGuiCond_Appearing);
       
    bool accepted = false;

    if (ImGui::BeginPopupModal("Choose Project Model"))
    {
        std::string requested_directory;

        ImGui::TextWrapped("%s", directory.c_str());

        ImGui::BeginDisabled(directory == "assets/models");

        if (ImGui::Button("Up"))
        {
            requested_directory =
                directory.substr(0, directory.find_last_of('/'));
        }

        ImGui::EndDisabled();

        if (!error.empty())
        {
            ImGui::TextWrapped("%s", error.c_str());
        }

        if (ImGui::BeginChild(
                "Model Files",
                ImVec2(0.0f, -ImGui::GetFrameHeightWithSpacing()),
                ImGuiChildFlags_Borders
            ))
        {
            for (const EditorAssetFileEntry &entry : entries)
            {
                ImGui::PushID(entry.project_relative_path.c_str());

                std::string label = entry.is_directory
                    ? "[Folder] " + entry.name
                    : entry.name;

                if (ImGui::Selectable(
                       label.c_str(),
                       !entry.is_directory &&
                            selected_path == entry.project_relative_path
                    ))
                {
                    if (entry.is_directory)
                    {
                        requested_directory = entry.project_relative_path;
                    }
                    else 
                    {
                        selected_path = entry.project_relative_path;
                        selected_name =
                            entry.name.substr(0, entry.name.size() - 5);
                    }
                }
                ImGui::PopID();
            }

            if (entries.empty() && error.empty())
            {
                ImGui::TextUnformatted("No folders or .gltf files.");
            }
        }

        ImGui::EndChild();

        if (!requested_directory.empty())
        {
            if (editor_asset_files_list(
                    project_root, requested_directory, entries, error
                ))
            {
                directory = requested_directory;
                selected_path.clear();
                selected_name.clear();
            }
        }

        ImGui::BeginDisabled(selected_path.empty());

        if (ImGui::Button("Select"))
        {
            out_model_path = selected_path;
            out_display_name = selected_name;
            accepted = true;
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndDisabled();
        ImGui::SameLine();

        if (ImGui::Button("Cancel"))
        {
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }

    return accepted;
}

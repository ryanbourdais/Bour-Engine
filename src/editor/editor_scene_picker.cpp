#include "editor_scene_picker.h"

#include "editor_scene_files.h"
#include "imgui.h"

#include <cstddef>
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

EditorSceneSavePickerResult editor_scene_save_picker_draw(
    EditorSceneSavePickerState &state,
    bool requested,
    EditorSceneSavePickerMode mode,
    const char *project_root,
    const char *current_scene_path,
    const char *operation_error,
    std::string &out_scene_reference
)
{
    const bool creating_scene =
        mode == EditorSceneSavePickerMode::CreateNew;
    const char *popup_title = creating_scene
        ? "New Scene"
        : "Save Scene As";

    auto navigate = [&](const std::string &reference)
    {
        std::vector<EditorSceneFileEntry> candidate;

        if (!editor_scene_files_list(
                project_root,
                reference,
                candidate,
                state.error
            ))
        {
            return false;
        }

        state.entries = std::move(candidate);
        state.directory_reference = reference;
        state.directory_loaded = true;
        return true;
    };

    if (requested && !ImGui::IsPopupOpen(popup_title))
    {
        state = {};

        std::string initial =
            current_scene_path != nullptr && current_scene_path[0] != '\0'
                ? current_scene_path
                : "scene.json";

        size_t separator = initial.find_last_of('/');

        std::string initial_directory = separator == std::string::npos
            ? ""
            : initial.substr(0, separator);

        std::string initial_filename = separator == std::string::npos
            ? initial
            : initial.substr(separator + 1);

        snprintf(
            state.filename, 
            sizeof(state.filename), 
            "%s",
            initial_filename.c_str()
        );

        if (!navigate(initial_directory))
        {
            navigate("");
        }

        ImGui::OpenPopup(popup_title);
    }

    const ImVec2 display = ImGui::GetIO().DisplaySize;
    
    ImGui::SetNextWindowSize(
        ImVec2(display.x * 0.75f, display.y * 0.65f),
        ImGuiCond_Appearing
    );

    EditorSceneSavePickerResult result = EditorSceneSavePickerResult::None;

    if (ImGui::BeginPopupModal(popup_title))
    {
        if (!requested)
        {
            ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
            return result;
        }

        ImGui::Text(
            "Folder: %s",
            state.directory_reference.empty()
                ? "/"
                : state.directory_reference.c_str()
        );

        bool navigation_requested = false;
        std::string next_directory;

        ImGui::BeginDisabled(
            !state.directory_loaded || state.directory_reference.empty()
        );

        if (ImGui::Button("Up"))
        {
            size_t separator = state.directory_reference.find_last_of('/');

            next_directory = separator == std::string::npos
                ? ""
                : state.directory_reference.substr(0, separator);

            navigation_requested = true;
        }

        ImGui::EndDisabled();

        if (!state.error.empty())
        {
            ImGui::TextWrapped("%s", state.error.c_str());
        }

        if (operation_error != nullptr && operation_error[0] != '\0')
        {
            ImGui::TextWrapped("%s", operation_error);
        }

        if (ImGui::BeginChild(
                "Scene Locations",
                ImVec2(0.0f, -2.0f * ImGui::GetFrameHeightWithSpacing()),
                ImGuiChildFlags_Borders
            ))
        {
            for (const EditorSceneFileEntry &entry : state.entries)
            {
                ImGui::PushID(entry.project_relative_path.c_str());

                std::string label = entry.is_directory
                    ? "[Folder] " + entry.name
                    : entry.name;

                if (ImGui::Selectable(label.c_str()))
                {
                    if (entry.is_directory)
                    {
                        next_directory = entry.project_relative_path;
                        navigation_requested = true;
                    }
                    else if (entry.name.size() >= sizeof(state.filename))
                    {
                        state.error = "That filename is too long.";
                    }
                    else
                    {
                        snprintf(
                            state.filename, 
                            sizeof(state.filename), 
                            "%s",
                            entry.name.c_str()
                        );
                    }
                }

                ImGui::PopID();
            }
        }

        ImGui::EndChild();

        if (navigation_requested)
        {
            navigate(next_directory);
        }

        ImGui::InputText(
            "Filename",
            state.filename,
            sizeof(state.filename)
        );
    
        ImGui::BeginDisabled(
            !state.directory_loaded || state.filename[0] == '\0'
        );

        if (ImGui::Button(creating_scene ? "Create" : "Save"))
        {
            EditorSceneSaveDestination candidate;

            if (editor_scene_save_destination_validate(
                    project_root, 
                    state.directory_reference, 
                    state.filename, 
                    candidate, 
                    state.error
                ))
            {
                if (candidate.already_exists && creating_scene)
                {
                    state.error =
                        "That scene already exists. Choose a new filename.";
                }
                else if (candidate.already_exists)
                {
                    state.pending_overwrite = std::move(candidate);
                    ImGui::OpenPopup("Replace Scene File?");
                }
                else
                {
                    out_scene_reference = candidate.project_relative_path;
                    result = EditorSceneSavePickerResult::Selected;
                }
            }
        }

        ImGui::EndDisabled();
        ImGui::SameLine();

        if (ImGui::Button("Cancel"))
        {
            result = EditorSceneSavePickerResult::Canceled;
            ImGui::CloseCurrentPopup();
        }

        if (ImGui::BeginPopupModal(
                "Replace Scene File?",
                nullptr,
                ImGuiWindowFlags_AlwaysAutoResize
            ))
        {
            ImGui::TextWrapped(
                "Replace the existing scene file?\n%s",
                state.pending_overwrite.project_relative_path.c_str()
            );

            if (ImGui::Button("Replace"))
            {
                EditorSceneSaveDestination rechecked;

                if (editor_scene_save_destination_validate(
                        project_root, 
                        state.directory_reference, 
                        state.filename, 
                        rechecked, 
                        state.error
                    ))
                {
                    if (rechecked.project_relative_path ==
                            state.pending_overwrite.project_relative_path)
                    {
                        out_scene_reference = rechecked.project_relative_path;
                        result = EditorSceneSavePickerResult::Selected;
                    }
                    else 
                    {
                        state.error =
                            "The destination changed. Select Save again.";
                    }
                }
                ImGui::CloseCurrentPopup();
            }

            ImGui::SameLine();

            if (ImGui::Button("Back"))
            {
                ImGui::CloseCurrentPopup();
            }

            ImGui::EndPopup();
        }

        ImGui::EndPopup();
    }

    return result;        
}

EditorSceneOpenPickerResult editor_scene_open_picker_draw(
    EditorSceneOpenPickerState &state,
    bool requested,
    const char *project_root,
    const char *current_scene_path,
    const char *operation_error,
    std::string &out_scene_reference
)
{
    auto navigate = [&](const std::string &reference)
    {
        std::vector<EditorSceneFileEntry> candidate;

        if (!editor_scene_files_list(
                project_root, 
                reference, 
                candidate, 
                state.error
            ))
        {
            return false;
        }

        state.entries = std::move(candidate);
        state.directory_reference = reference;
        state.selected_filename.clear();
        state.directory_loaded = true;
        return true;
    };

    if (requested && !ImGui::IsPopupOpen("Open Scene"))
    {
        state = {};

        std::string initial =
            current_scene_path != nullptr ? current_scene_path : "";

        size_t separator = initial.find_last_of('/');

        std::string initial_directory = separator == std::string::npos
            ? ""
            : initial.substr(0, separator);

        if (!navigate(initial_directory))
        {
            navigate("");
        }

        ImGui::OpenPopup("Open Scene");
    }

    const ImVec2 display = ImGui::GetIO().DisplaySize;

    ImGui::SetNextWindowSize(
        ImVec2(display.x * 0.75f, display.y * 0.65f),
        ImGuiCond_Appearing
    );

    EditorSceneOpenPickerResult result = EditorSceneOpenPickerResult::None;

    if (ImGui::BeginPopupModal("Open Scene"))
    {
        if (!requested)
        {
            ImGui::CloseCurrentPopup();
            ImGui::EndPopup();
            return result;
        }

        ImGui::Text(
            "Folder: %s",
            state.directory_reference.empty()
                ? "/"
                : state.directory_reference.c_str()
        );

       bool navigation_requested = false;
       std::string next_directory;

       ImGui::BeginDisabled(
            !state.directory_loaded || state.directory_reference.empty()
        );

       if (ImGui::Button("Up"))
       {
           size_t separator = state.directory_reference.find_last_of('/');

           next_directory = separator == std::string::npos
               ? ""
               : state.directory_reference.substr(0, separator);

           navigation_requested = true;
       }

       ImGui::EndDisabled();

       if (!state.error.empty())
       {
           ImGui::TextWrapped("%s", state.error.c_str());
       }

       if (operation_error != nullptr && operation_error[0] != '\0')
       {
           ImGui::TextWrapped("%s", operation_error);
       }

       if (ImGui::BeginChild(
                "Open Scene Locations",
                ImVec2(0.0f, -ImGui::GetFrameHeightWithSpacing()),
                ImGuiChildFlags_Borders
            ))
       {
           for (const EditorSceneFileEntry &entry : state.entries)
           {
               ImGui::PushID(entry.project_relative_path.c_str());

               std::string label = entry.is_directory
                   ? "[Folder] " + entry.name
                   : entry.name;

               if (ImGui::Selectable(
                        label.c_str(),
                        !entry.is_directory &&
                            state.selected_filename == entry.name
                    ))
               {
                   if (entry.is_directory)
                   {
                       next_directory = entry.project_relative_path;
                       navigation_requested = true;
                   }
                   else
                   {
                       state.selected_filename = entry.name;
                   }
               }

               ImGui::PopID();
           }

           if (state.entries.empty() && state.error.empty())
           {
               ImGui::TextUnformatted("No folders or scene files here.");
           }
       }

       ImGui::EndChild();

       if (navigation_requested)
       {
           navigate(next_directory);
       }
       
       ImGui::BeginDisabled(
            !state.directory_loaded || state.selected_filename.empty()
        );

       if (ImGui::Button("Open"))
       {
           std::string candidate;

           if (editor_scene_open_source_validate(
                    project_root, 
                    state.directory_reference, 
                    state.selected_filename, 
                    candidate, 
                    state.error
                ))
           {
               out_scene_reference = std::move(candidate);
               result = EditorSceneOpenPickerResult::Selected;
           }
       }

       ImGui::EndDisabled();
       ImGui::SameLine();

       if (ImGui::Button("Cancel"))
       {
           result = EditorSceneOpenPickerResult::Canceled;
           ImGui::CloseCurrentPopup();
       }

       ImGui::EndPopup();
    }

    return result;
}

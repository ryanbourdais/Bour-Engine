#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <cstdio>
#include <stdio.h>
#include <string>

#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"
#include "ImGuizmo.h"

#include "../utils/math_utils.h"
#include "imgui_internal.h"
#include "editor_model_picker.h"
#include "editor_ui.h"
#include "editor_project_picker.h"
#include "editor_scene_picker.h"

struct EditorUiState {
    EditorSceneSavePickerState scene_save_picker;
    EditorSceneSavePickerState scene_create_picker;
    EditorSceneOpenPickerState scene_open_picker;
    unsigned int project_revision = 0;
};

static EditorUiState ui_state;

int editor_ui_init(GLFWwindow *window)
{
    ui_state = {};

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO &io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 410");

   return 0;
}

static void editor_ui_build_default_layout(
    ImGuiID dockspace_id,
    const ImGuiViewport *viewport
)
{
    ImGui::DockBuilderRemoveNode(dockspace_id);
    ImGui::DockBuilderAddNode(
   dockspace_id,
        ImGuiDockNodeFlags_DockSpace
    );
    ImGui::DockBuilderSetNodePos(dockspace_id, viewport->WorkPos);
    ImGui::DockBuilderSetNodeSize(dockspace_id, viewport->WorkSize);

    ImGuiID workspace = dockspace_id;

    ImGuiID inspector = ImGui::DockBuilderSplitNode(
        workspace,
        ImGuiDir_Right,
        0.25f,
        nullptr,
        &workspace
    );

    ImGuiID shelf = ImGui::DockBuilderSplitNode(
        workspace,
        ImGuiDir_Down,
        0.25f,
        nullptr,
        &workspace
    );

    ImGuiID hierarchy = ImGui::DockBuilderSplitNode(
        workspace,
        ImGuiDir_Left,
        0.25f,
        nullptr,
        &workspace
    );

    ImGui::DockBuilderDockWindow("Inspector", inspector);
    ImGui::DockBuilderDockWindow("Hierarchy", hierarchy);
    ImGui::DockBuilderDockWindow("Scene View", workspace);
    ImGui::DockBuilderDockWindow("Asset Shelf", shelf);
    ImGui::DockBuilderDockWindow("Stats", shelf);

    ImGui::DockBuilderFinish(dockspace_id);
}

EditorFrameResult editor_ui_begin_frame(const EditorFrameData *frame)
{
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();
    ImGuizmo::BeginFrame();

    if (frame != nullptr &&
        ui_state.project_revision != frame->project_revision)
    {
        ui_state.scene_save_picker = {};
        ui_state.scene_create_picker = {};
        ui_state.scene_open_picker = {};
        ui_state.project_revision = frame->project_revision;
    }

    ImGuiIO &io = ImGui::GetIO();

    static ImGuizmo::OPERATION gizmo_operation = ImGuizmo::TRANSLATE;

    static bool show_scene = true;
    static bool show_hierarchy = true;
    static bool show_inspector = true;
    static bool show_stats = true;
    static bool show_asset_shelf = true;

    const ImGuiWindowFlags panel_flags = ImGuiWindowFlags_NoCollapse;
    ImVec2 viewport_size(0.0f, 0.0f);

    EditorFrameResult result = {
        .selected_entity_id = frame != nullptr ? frame->selected_entity_id : 0,
        .selection_changed = false,
        .save_scene = false,
        .load_scene = false,
        .request_scene_save_as = false,
        .cancel_scene_save_as = false,
        .scene_save_path_selected = false,
        .scene_save_path = {0},
        .file_action = EDITOR_FILE_ACTION_NONE,
        .unsaved_choice = EDITOR_UNSAVED_CHOICE_NONE,
        .cancel_file_change = false,
        .scene_creation_requested = false,
        .new_scene_path = {0},
        .scene_open_path_selected = false,
        .scene_open_path = {0},
        .project_descriptor_selected = false,
        .project_descriptor_path = {0},
        .project_creation_requested = false,
        .project_parent_directory = {0},
        .new_project_name = {0},
        .rename_selected_entity = false,
        .edited_name = {0},
        .register_project_asset = false,
        .asset_name_to_register = {0},
        .asset_path_to_register = {0},
        .create_empty_entity = false,
        .create_renderable_entity = false,
        .model_path_to_create = {0},
        .create_primitive_entity = false,
        .create_programmable_plane = false,
        .primitive_type_to_create = BUILTIN_PRIMITIVE_COUNT,
        .duplicate_selected_entity = false,
        .delete_selected_entity = false,
        .transform_changed = false,
        .edited_position = {0.0f, 0.0f, 0.0f},
        .edited_rotation = {0.0f, 0.0f, 0.0f},
        .edited_scale = {0.0f, 0.0f, 0.0f},
    };

    const ImGuiID dockspace_id = ImGui::GetID("BourEditorDockspace");
    bool reset_layout = false;

    if (ImGui::BeginMainMenuBar())
    {
        const bool can_change_files =
            frame != nullptr &&
            frame->simulation_mode == EDITOR_SIMULATION_MODE_EDIT;

        if (ImGui::BeginMenu("File"))
        {
            if (ImGui::MenuItem("New Project...", nullptr, false, can_change_files))
            {
                result.file_action = EDITOR_FILE_ACTION_NEW_PROJECT;
            }

            if (ImGui::MenuItem("Open Project...", nullptr, false, can_change_files))
            {
                result.file_action = EDITOR_FILE_ACTION_OPEN_PROJECT;
            }

            ImGui::Separator();

            if (ImGui::MenuItem(
                    "New Scene...",
                    nullptr,
                    false,
                    can_change_files
                ))
            {
                result.file_action = EDITOR_FILE_ACTION_NEW_SCENE;
            }

            if (ImGui::MenuItem(
                    "Open Scene...",
                    nullptr,
                    false,
                    can_change_files
                ))
            {
                result.file_action = EDITOR_FILE_ACTION_OPEN_SCENE;
            }

            if (ImGui::MenuItem(
                    "Save Scene As...",
                    nullptr,
                    false,
                    can_change_files
                ))
            {
                result.request_scene_save_as = true;
            }

            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Window"))
        {
            ImGui::MenuItem("Scene", nullptr, &show_scene);
            ImGui::MenuItem("Hierarchy", nullptr, &show_hierarchy);
            ImGui::MenuItem("Inspector", nullptr, &show_inspector);
            ImGui::MenuItem("Stats", nullptr, &show_stats);
            ImGui::MenuItem("Asset Shelf", nullptr, &show_asset_shelf);
            ImGui::Separator();

            if (ImGui::MenuItem("Reset Layout"))
            {
                reset_layout = true;
            }

            ImGui::EndMenu();
        }

        if (frame != nullptr)
        {
            const char *project_root =
                frame->project_root != nullptr ? frame->project_root : ".";

            const char *scene_path =
                frame->scene_path != nullptr ? frame->scene_path : "Untitled";

            std::string project_name = project_root;

            size_t separator = project_name.find_last_of("/\\");

            if (separator != std::string::npos &&
                separator + 1 < project_name.size())
            {
                project_name = project_name.substr(separator + 1);
            }

            ImGui::Text(
                "Project: %.24s | Scene: %.28s%s",
                project_name.c_str(),
                scene_path,
                frame->scene_dirty ? " *" : ""
            );

            if (ImGui::IsItemHovered())
            {
                ImGui::BeginTooltip();
                ImGui::Text("Project: %s", project_root);
                ImGui::Text("Scene: %s", scene_path);

                if (frame->scene_dirty)
                {
                    ImGui::TextUnformatted("Unsaved authoring changes");
                }

                ImGui::EndTooltip();
            }
        }

        ImGui::EndMainMenuBar();
    }

    const bool needs_confirmation =
        frame != nullptr && frame->confirm_file_change;

    if (needs_confirmation &&
            !ImGui::IsPopupOpen("Unsaved Scene"))
    {
        ImGui::OpenPopup("Unsaved Scene");
    }

    if (ImGui::BeginPopupModal(
            "Unsaved Scene",
            nullptr,
            ImGuiWindowFlags_AlwaysAutoResize
        ))
    {
        if (!needs_confirmation)
        {
            ImGui::CloseCurrentPopup();
        }
        else
        {
            ImGui::TextUnformatted(
                "Save changes before replacing the current scene?"
            );

            if (frame->file_change_error != nullptr &&
                frame->file_change_error[0] != '\0')
            {
                ImGui::TextWrapped("%s", frame->file_change_error);
            }
            
            if (ImGui::Button("Save"))
            {
                result.unsaved_choice = EDITOR_UNSAVED_CHOICE_SAVE;
            }

            ImGui::SameLine();

            if (ImGui::Button("Discard"))
            {
                result.unsaved_choice = EDITOR_UNSAVED_CHOICE_DISCARD;
                ImGui::CloseCurrentPopup();
            }

            ImGui::SameLine();

            if (ImGui::Button("Cancel"))
            {
                result.unsaved_choice = EDITOR_UNSAVED_CHOICE_CANCEL;
                ImGui::CloseCurrentPopup();
            }
        }

        ImGui::EndPopup();
    }

    static std::string project_picker_error;

    const bool choose_project =
        frame != nullptr && frame->choose_project;

    if (!choose_project)
    {
        project_picker_error.clear();
    }

    std::string descriptor_path;

    EditorProjectPickerResult picker_result = editor_project_picker_draw(
        choose_project, 
        frame != nullptr ? frame->project_root : ".", 
        !project_picker_error.empty()
            ? project_picker_error.c_str()
            : (frame != nullptr ? frame->file_change_error : nullptr), 
        descriptor_path
    );

    if (picker_result == EditorProjectPickerResult::Canceled)
    {
        result.cancel_file_change = true;
        project_picker_error.clear();
    }
    else if (picker_result == EditorProjectPickerResult::Selected)
    {
        if (descriptor_path.size() >= sizeof(result.project_descriptor_path))
        {
            project_picker_error = "The seleced descriptor path is too long.";
        }
        else
        {
            result.project_descriptor_selected = true;

            snprintf(
                result.project_descriptor_path, 
                sizeof(result.project_descriptor_path), 
                "%s",
                descriptor_path.c_str()
            );

            project_picker_error.clear();
        }
    }

    static std::string project_creation_error;

    const bool choose_new_project =
        frame != nullptr && frame->choose_new_project;

    if (!choose_new_project)
    {
        project_creation_error.clear();
    }

    std::string parent_directory;
    std::string project_name;

    EditorProjectPickerResult creation_result =
        editor_project_create_picker_draw(
            choose_new_project, 
            frame != nullptr ? frame->project_root : ".", 
            !project_creation_error.empty()
                ? project_creation_error.c_str()
                : (frame != nullptr ? frame->file_change_error : nullptr), 
                parent_directory, 
                project_name
            );

    if (creation_result == EditorProjectPickerResult::Canceled)
    {
        result.cancel_file_change = true;
        project_creation_error.clear();
    }
    else if (creation_result == EditorProjectPickerResult::Selected)
    {
        if (parent_directory.size() >=
                sizeof(result.project_parent_directory) ||
            project_name.size() >= sizeof(result.new_project_name))
        {
            project_creation_error =
                "The selected parent directory or project name is too long.";
        }
        else
        {
            snprintf(
                result.project_parent_directory, 
                sizeof(result.project_parent_directory), 
                "%s",
                parent_directory.c_str()
            );

            snprintf(
                result.new_project_name, 
                sizeof(result.new_project_name), 
                "%s",
                project_name.c_str()
            );

            result.project_creation_requested = true;
            project_creation_error.clear();
        }
    }

    std::string open_scene_reference;

    EditorSceneOpenPickerResult scene_open_result =
        editor_scene_open_picker_draw(
            ui_state.scene_open_picker, 
            frame != nullptr && frame->choose_scene_open, 
            frame != nullptr ? frame->project_root : ".", 
            frame != nullptr ? frame->scene_path : nullptr, 
            frame != nullptr ? frame->file_change_error : nullptr, 
            open_scene_reference
        );

    if (scene_open_result == EditorSceneOpenPickerResult::Canceled)
    {
        result.cancel_file_change = true;
    }
    else if (scene_open_result == EditorSceneOpenPickerResult::Selected)
    {
        if (open_scene_reference.size() >= sizeof(result.scene_open_path))
        {
            ui_state.scene_open_picker.error =
                "The selected scene path is too long.";
        }
        else
        {
            snprintf(
                result.scene_open_path, 
                sizeof(result.scene_open_path), 
                "%s",
                open_scene_reference.c_str()
            );

            result.scene_open_path_selected = true;
        }
    }

    std::string new_scene_reference;

    EditorSceneSavePickerResult scene_create_result =
        editor_scene_save_picker_draw(
            ui_state.scene_create_picker,
            frame != nullptr && frame->choose_new_scene,
            EditorSceneSavePickerMode::CreateNew,
            frame != nullptr ? frame->project_root : ".",
            "scene.json",
            frame != nullptr ? frame->file_change_error : nullptr,
            new_scene_reference
        );

    if (scene_create_result == EditorSceneSavePickerResult::Canceled)
    {
        result.cancel_file_change = true;
    }
    else if (scene_create_result == EditorSceneSavePickerResult::Selected)
    {
        if (new_scene_reference.size() >= sizeof(result.new_scene_path))
        {
            ui_state.scene_create_picker.error =
                "The selected scene path is too long.";
        }
        else
        {
            snprintf(
                result.new_scene_path,
                sizeof(result.new_scene_path),
                "%s",
                new_scene_reference.c_str()
            );

            result.scene_creation_requested = true;
        }
    }

    std::string scene_reference;

    EditorSceneSavePickerResult scene_save_result = 
        editor_scene_save_picker_draw(
            ui_state.scene_save_picker, 
            frame != nullptr && frame->choose_scene_save, 
            EditorSceneSavePickerMode::SaveAs,
            frame != nullptr ? frame->project_root : ".", 
            frame != nullptr ? frame->scene_path : nullptr,
            frame != nullptr ? frame->scene_save_error : nullptr,
            scene_reference
        );

    if (scene_save_result == EditorSceneSavePickerResult::Canceled)
    {
        result.cancel_scene_save_as = true;
    }
    else if (scene_save_result == EditorSceneSavePickerResult::Selected)
    {
        if (scene_reference.size() >= sizeof(result.scene_save_path))
        {
            ui_state.scene_save_picker.error =
                "The selected scene path is too long.";
        }
        else
        {
            snprintf(
                result.scene_save_path, 
                sizeof(result.scene_save_path), 
                "%s",
                scene_reference.c_str()
            );

            result.scene_save_path_selected = true;
        }
    }

    const ImGuiViewport *main_viewport = ImGui::GetMainViewport();

    if (reset_layout || ImGui::DockBuilderGetNode(dockspace_id) == nullptr)
    {
        show_scene = true;
        show_hierarchy = true;
        show_inspector = true;
        show_stats = true;
        show_asset_shelf = true;

        editor_ui_build_default_layout(dockspace_id, main_viewport);
    }

    ImGui::DockSpaceOverViewport(dockspace_id, main_viewport);

    if (show_scene)
    {
        const bool scene_visible = ImGui::Begin("Scene View", &show_scene, panel_flags);

        if (scene_visible)
        {
            if (ImGui::RadioButton("Move", gizmo_operation == ImGuizmo::TRANSLATE))
            {
                gizmo_operation = ImGuizmo::TRANSLATE;
            }

            ImGui::SameLine();

            if (ImGui::RadioButton("Rotate", gizmo_operation == ImGuizmo::ROTATE))
            {
                gizmo_operation = ImGuizmo::ROTATE;
            }

            ImGui::SameLine();

            if (ImGui::RadioButton("Scale", gizmo_operation == ImGuizmo::SCALE))
            {
                gizmo_operation = ImGuizmo::SCALE;
            }

            ImGui::SameLine();

            if (frame->simulation_mode == EDITOR_SIMULATION_MODE_EDIT)
            {
                if (ImGui::Button("Play"))
                {
                    result.start_simulation = true;
                }
            }

            else if (frame->simulation_mode == EDITOR_SIMULATION_MODE_PLAYING)
            {
                if (ImGui::Button("Pause"))
                {
                    result.pause_simulation = true;
                }

                ImGui::SameLine();

                if (ImGui::Button("Stop"))
                {
                    result.stop_simulation = true;
                }
            }

            else
            {
                if (ImGui::Button("Resume"))
                {
                    result.resume_simulation = true;
                }

                ImGui::SameLine();

                if (ImGui::Button("Stop"))
                {
                    result.stop_simulation = true;
                }
            }

            ImGui::SameLine();

            if (ImGui::BeginMenu("Scene"))
            {
                if (ImGui::BeginMenu("Create"))
                {
                    if (ImGui::MenuItem("Empty Entity"))
                    {
                        result.create_empty_entity = true;
                    }
                    if (ImGui::MenuItem("Renderable Entity"))
                    {
                        result.create_renderable_entity = true;
                    }
                    if (ImGui::MenuItem("Cube"))
                    {
                        result.create_primitive_entity = true;
                        result.primitive_type_to_create = BUILTIN_PRIMITIVE_CUBE;
                    }
                    if (ImGui::MenuItem("Plane"))
                    {
                        result.create_primitive_entity = true;
                        result.primitive_type_to_create = BUILTIN_PRIMITIVE_PLANE;
                    }
                    if (ImGui::MenuItem("Quad"))
                    {
                        result.create_primitive_entity = true;
                        result.primitive_type_to_create = BUILTIN_PRIMITIVE_QUAD;
                    }
                    if (ImGui::MenuItem("UV Sphere"))
                    {
                        result.create_primitive_entity = true;
                        result.primitive_type_to_create = BUILTIN_PRIMITIVE_UV_SPHERE;
                    }
                    if (ImGui::MenuItem("Cylinder"))
                    {
                        result.create_primitive_entity = true;
                        result.primitive_type_to_create = BUILTIN_PRIMITIVE_CYLINDER;
                    }
                    if (ImGui::MenuItem("Programmable Plane"))
                    {
                        result.create_programmable_plane = true;
                    }

                    ImGui::EndMenu();
                }
                if (frame != nullptr && frame->has_selected_entity)
                {
                    if (frame->selected_entity_is_renderable &&
                        ImGui::MenuItem("Duplicate Selected"))
                    {
                        result.duplicate_selected_entity = true;
                    }

                    if (ImGui::MenuItem("Delete Selected"))
                    {
                        result.delete_selected_entity = true;
                    }
                }

                ImGui::Separator();

                const bool scene_persistence_enabled =
                    frame != nullptr && frame->simulation_mode == EDITOR_SIMULATION_MODE_EDIT;

                if (ImGui::MenuItem("Save Scene", nullptr, false, scene_persistence_enabled))
                {
                    result.save_scene = true;
                }
                if (ImGui::MenuItem("Load Scene", nullptr, false, scene_persistence_enabled))
                {
                    result.load_scene = true;
                }

                ImGui::EndMenu();
            }

            const ImVec2 viewport_pos = ImGui::GetCursorScreenPos();
            viewport_size = ImGui::GetContentRegionAvail();

            if (viewport_size.x > 0.0f && viewport_size.y > 0.0f)
            {

                result.viewport.x = viewport_pos.x;
                result.viewport.y = viewport_pos.y;
                result.viewport.width = viewport_size.x;
                result.viewport.height = viewport_size.y;
                result.viewport.framebuffer_width =
                    (int)(viewport_size.x * io.DisplayFramebufferScale.x);
                result.viewport.framebuffer_height =
                    (int)(viewport_size.y * io.DisplayFramebufferScale.y);
                result.viewport.focused = ImGui::IsWindowFocused();
                result.viewport.resolved_scene_texture =
                    frame != nullptr ? frame->resolved_scene_texture : 0;

                if (result.viewport.resolved_scene_texture != 0)
                {
                    ImGui::Image(ImTextureRef((ImTextureID)result.viewport.resolved_scene_texture),
                                 viewport_size,
                                 ImVec2(0.0f, 1.0f),
                                 ImVec2(1.0f, 0.0f));
                }
                else
                {
                    ImGui::Dummy(viewport_size);
                }

                result.viewport.hovered = ImGui::IsItemHovered();

                if (result.viewport.hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left) &&
                    viewport_size.x > 0.0f && viewport_size.y > 0.0f)
                {
                    const ImVec2 mouse_position = ImGui::GetMousePos();

                    result.viewport.primary_clicked = true;
                    result.viewport.primary_click_u =
                        (mouse_position.x - viewport_pos.x) / viewport_size.x;
                    result.viewport.primary_click_v =
                        (mouse_position.y - viewport_pos.y) / viewport_size.y;
                }

                result.viewport.secondary_pressed =
                    result.viewport.hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right);

                if (frame != nullptr && frame->has_selected_entity &&
                    frame->selected_entity_has_transform && frame->has_render_camera &&
                    viewport_size.x > 0.0f && viewport_size.y > 0.0f)
                {
                    float model_matrix[16];

                    ImGuizmo::RecomposeMatrixFromComponents(frame->selected_position,
                                                            frame->selected_rotation,
                                                            frame->selected_scale,
                                                            model_matrix);

                    ImGuizmo::SetDrawlist();
                    ImGuizmo::SetRect(
                        viewport_pos.x, viewport_pos.y, viewport_size.x, viewport_size.y);

                    if (ImGuizmo::Manipulate(frame->render_camera_view_matrix,
                                             frame->render_camera_projection_matrix,
                                             gizmo_operation,
                                             ImGuizmo::WORLD,
                                             model_matrix))
                    {
                        result.transform_changed = true;

                        ImGuizmo::DecomposeMatrixToComponents(model_matrix,
                                                              result.edited_position,
                                                              result.edited_rotation,
                                                              result.edited_scale);
                    }
                }
            }
        }
        ImGui::End();
    }

    if (show_hierarchy)
    {
        if (ImGui::Begin("Hierarchy", &show_hierarchy, panel_flags))
        {

            if (frame != nullptr)
            {
                for (size_t i = 0; i < frame->hierarchy_item_count; i++)
                {
                    const EditorHierarchyItem *item = &frame->hierarchy_items[i];

                    ImGui::PushID((int)item->entity_id);

                    bool selected = item->entity_id == frame->selected_entity_id;
                    if (ImGui::Selectable(item->name, selected))
                    {
                        result.selected_entity_id = item->entity_id;
                        result.selection_changed = true;
                    }
                    ImGui::PopID();
                }
            }
        }

        ImGui::End();
    }
    if (show_inspector)
    {
        if (ImGui::Begin("Inspector", &show_inspector, panel_flags))
        {
            if (frame == nullptr || !frame->has_selected_entity)
            {
                ImGui::Text("No entity selected");
            }
            else
            {
                char name_buffer[EDITOR_ENTITY_NAME_MAX_LENGTH] = {0};
                snprintf(name_buffer, sizeof(name_buffer), "%s", frame->selected_entity_name);

                if (ImGui::InputText("Name", name_buffer, sizeof(name_buffer)))
                {
                    result.rename_selected_entity = true;
                    snprintf(result.edited_name, sizeof(result.edited_name), "%s", name_buffer);
                }

                ImGui::Text("ID: %u", frame->selected_entity_id);

                if (frame->selected_entity_has_transform)
                {
                    float position[3];
                    copy_float3(position, frame->selected_position);

                    float rotation[3];
                    copy_float3(rotation, frame->selected_rotation);

                    float scale[3];
                    copy_float3(scale, frame->selected_scale);

                    bool changed = false;

                    changed |= ImGui::DragFloat3("Position", position, 0.05f);
                    changed |= ImGui::DragFloat3("Rotation", rotation, 0.5f);
                    changed |= ImGui::DragFloat3("Scale", scale, 0.05f);

                    if (changed)
                    {
                        result.transform_changed = true;

                        copy_float3(result.edited_position, position);

                        copy_float3(result.edited_rotation, rotation);

                        copy_float3(result.edited_scale, scale);
                    }
                }
                else
                {
                    ImGui::Text("No transform component");
                }

                if (frame->selected_entity_is_renderable)
                {
                    ImGui::Separator();
                    ImGui::Text("Mesh Renderer");
                    ImGui::Text("Source: %s", frame->selected_mesh_source_name);

                    if (frame->selected_mesh_model_path[0] != '\0')
                    {
                        ImGui::TextWrapped("Asset: %s", frame->selected_mesh_model_path);
                    }
                }

                if (frame->selected_entity_is_programmable_mesh)
                {
                    ImGui::Separator();
                    ImGui::Text("Programmable Mesh");
                    ImGui::Text("Type: Plane");
                    ImGui::Text("Runtime Mesh ID: %u", frame->selected_programmable_mesh_id);
                    ImGui::Text("Dimensions: %.3f x %.3f",
                                frame->selected_programmable_plane_width,
                                frame->selected_programmable_plane_depth);
                    ImGui::Text("GPU Sync: %s",
                                frame->selected_programmable_mesh_dirty ? "Pending upload" : "Current");
                }

                if (frame->selected_light_type != EDITOR_SELECTED_LIGHT_NONE)
                {
                    ImGui::Separator();
                    ImGui::Text("Light");

                    float ambient[3];
                    copy_float3(ambient, frame->selected_light_ambient);
                    copy_float3(result.edited_light_ambient, ambient);

                    float diffuse[3];
                    copy_float3(diffuse, frame->selected_light_diffuse);
                    copy_float3(result.edited_light_diffuse, diffuse);

                    float specular[3];
                    copy_float3(specular, frame->selected_light_specular);
                    copy_float3(result.edited_light_specular, specular);

                    float light_direction[3];
                    copy_float3(light_direction, frame->selected_light_direction);
                    copy_float3(result.edited_light_direction, light_direction);

                    float light_position[3];
                    copy_float3(light_position, frame->selected_light_position);
                    copy_float3(result.edited_light_position, light_position);

                    if (ImGui::ColorEdit3("Ambient", ambient))
                    {
                        result.light_changed = true;
                        copy_float3(result.edited_light_ambient, ambient);
                    }
                    if (ImGui::ColorEdit3("Diffuse", diffuse))
                    {
                        result.light_changed = true;
                        copy_float3(result.edited_light_diffuse, diffuse);
                    }
                    if (ImGui::ColorEdit3("Specular", specular))
                    {
                        result.light_changed = true;
                        copy_float3(result.edited_light_specular, specular);
                    }
                    if (frame->selected_light_type == EDITOR_SELECTED_LIGHT_DIRECTIONAL &&
                        ImGui::DragFloat3("Light Direction", light_direction))
                    {
                        result.light_changed = true;
                        copy_float3(result.edited_light_direction, light_direction);
                    }
                    if ((frame->selected_light_type == EDITOR_SELECTED_LIGHT_POINT ||
                         frame->selected_light_type == EDITOR_SELECTED_LIGHT_SPOT) &&
                        ImGui::DragFloat3("Light Position", light_position))
                    {
                        result.light_changed = true;
                        copy_float3(result.edited_light_position, light_position);
                    }
                }
            }
        }

        ImGui::End();
    }
    if (show_stats)
    {
        if (ImGui::Begin("Stats", &show_stats, panel_flags))
        {
            if (frame != nullptr)
            {
                ImGui::Text("FPS: %.2f", frame->fps);
                ImGui::Text("Delta: %.3f ms", frame->delta_time * 1000.0);
                ImGui::Text("Entities: %zu", frame->entity_count);
                ImGui::Text("Renderables: %zu", frame->renderable_count);

                ImGui::Separator();
                ImGui::Text("Loaded Meshes: %zu", frame->renderer_mesh_count);
                ImGui::Text("Loaded Vertices: %zu", frame->renderer_vertex_count);
                ImGui::Text("Loaded Triangles: %zu", frame->renderer_triangle_count);
                ImGui::Text("Loaded Textures: %zu", frame->renderer_texture_count);

                ImGui::Separator();
                ImGui::Text("Submitted Draws: %zu", frame->renderer_submitted_draw_count);
                ImGui::Text("Submitted Meshes: %zu", frame->renderer_submitted_mesh_count);
                ImGui::Text("Submitted Vertices: %zu", frame->renderer_submitted_vertex_count);
                ImGui::Text("Submitted Triangles: %zu", frame->renderer_submitted_triangle_count);
                ImGui::Text("Missing Models: %zu", frame->renderer_missing_model_count);
                ImGui::Separator();
                ImGui::Text("Resize Diagnostics");
                ImGui::Text("Logical: %.0f x %.0f", viewport_size.x, viewport_size.y);
                ImGui::Text("Framebuffer Scale: %.2f x %.2f",
                            io.DisplayFramebufferScale.x,
                            io.DisplayFramebufferScale.y);
                ImGui::Text(
                    "Target: %d x %d px", frame->renderer_viewport_width, frame->renderer_viewport_height);
                ImGui::Text("Resize Events: %zu", frame->renderer_render_target_resize_count);
                ImGui::Text("Unchanged Frames: %zu", frame->renderer_render_target_noop_count);
                ImGui::Text("Zero-Size Frames: %zu", frame->renderer_zero_size_viewport_count);
            }

            ImGui::Separator();
            ImGui::Text("Engine Update: %.3f ms", frame->profile_engine_update_ms);
            ImGui::Text("Scene Extract: %.3f ms", frame->profile_scene_extract_ms);
            ImGui::Text("Editor Begin: %.3f ms", frame->profile_editor_begin_ms);
            ImGui::Text("Renderer: %.3f ms", frame->profile_renderer_ms);
            ImGui::Text("Editor Render: %.3f ms", frame->profile_editor_render_ms);
            ImGui::Text("Present: %.3f ms", frame->profile_present_ms);
        }
    
        ImGui::End();
    }

    if (show_asset_shelf)
    {
        if (ImGui::Begin("Asset Shelf", &show_asset_shelf, panel_flags))
        {
            static int selected_asset_index = -1;
            static char asset_name[EDITOR_ENTITY_NAME_MAX_LENGTH] = {0};
            static char asset_path[EDITOR_MODEL_PATH_MAX_LENGTH] = {0};
            static std::string picker_message;

            static unsigned int observed_project_revision = 0;

            if (frame != nullptr &&
                observed_project_revision != frame->project_revision)
            {
                selected_asset_index = -1;
                asset_name[0] = '\0';
                asset_path[0] = '\0';
                picker_message.clear();
                observed_project_revision = frame->project_revision;
            }

            if (frame != nullptr &&
                frame->asset_creation_error != nullptr &&
                frame->asset_creation_error[0] != '\0')
            {
                ImGui::TextWrapped("%s", frame->asset_creation_error);
            }

            if (ImGui::BeginChild(
                    "Asset List",
                    ImVec2(0.0f, -ImGui::GetFrameHeightWithSpacing()),
                    ImGuiChildFlags_Borders))
            {
                if (frame != nullptr)
                {
                    for (size_t index = 0; index < frame->asset_item_count; index++)
                    {
                        const EditorAssetItem &asset = frame->asset_items[index];

                        ImGui::PushID(asset.model_path);

                        if (ImGui::Selectable(
                                asset.display_name,
                                selected_asset_index == (int)index))
                        {
                            selected_asset_index = (int)index;
                        }

                        if (ImGui::IsItemHovered())
                        {
                            ImGui::SetTooltip("%s", asset.model_path);
                        }

                        ImGui::PopID();
                    }
                }
            }
            ImGui::EndChild();

            const EditorAssetItem *selected_asset = nullptr;

            if (frame != nullptr &&
                selected_asset_index >= 0 &&
                (size_t)selected_asset_index < frame->asset_item_count)
            {
                selected_asset = &frame->asset_items[selected_asset_index];
            }

            ImGui::BeginDisabled(selected_asset == nullptr);

            if (ImGui::Button("Add to Scene"))
            {
                result.create_renderable_entity = true;

                snprintf(
                    result.model_path_to_create, 
                    sizeof(result.model_path_to_create), 
                    "%s",
                    selected_asset->model_path
                );
            }
            ImGui::EndDisabled();

            const bool can_register =
                frame != nullptr &&
                frame->simulation_mode == EDITOR_SIMULATION_MODE_EDIT;

            ImGui::SameLine();
            ImGui::BeginDisabled(!can_register);

            if (ImGui::Button("Register Model..."))
            {
                ImGui::OpenPopup("Register Project Model");
            }

            ImGui::EndDisabled();

            if (ImGui::BeginPopupModal(
                    "Register Project Model",
                    nullptr,
                    ImGuiWindowFlags_AlwaysAutoResize
                ))
            {
                ImGui::TextUnformatted(
                    "Register an existing .gltf file under this project's assets/models/."
                );

                ImGui::BeginDisabled(!can_register);

                ImGui::InputText(
                    "Display Name",
                    asset_name,
                    sizeof(asset_name)
                );

                ImGui::InputText(
                    "Model Path",
                    asset_path,
                    sizeof(asset_path)
                );

                std::string picked_path;
                std::string picked_name;

                ImGui::SameLine();

                if (editor_model_picker_draw(
                        frame->project_root, 
                        picked_path, 
                        picked_name
                    ))
                {
                    if (picked_path.size() >= sizeof(asset_path))
                    {
                        picker_message =
                            "That model's project relative path exceeds the supported length.";
                    }
                    else
                    {
                        snprintf(
                            asset_path, 
                            sizeof(asset_path), 
                            "%s",
                            picked_path.c_str()
                        );

                        if (picked_name.size() >= sizeof(asset_name))
                        {
                            asset_name[0] = '\0';
                            picker_message =
                                "Model selected. Enter a shorter display name before registering.";
                        }
                        else
                        {
                            snprintf(
                                asset_name,
                                sizeof(asset_name),
                                "%s",
                                picked_name.c_str()
                            );

                            picker_message.clear();
                        }
                    }
                }

                if (!picker_message.empty())
                {
                    ImGui::TextWrapped("%s", picker_message.c_str());
                }

                ImGui::TextUnformatted(
                    "Example: assets/models/outpost_kit/canister.gltf"
                );

                ImGui::BeginDisabled(
                    asset_name[0] == '\0' || asset_path[0] == '\0'
                );

                if (ImGui::Button("Register"))
                {
                    result.register_project_asset = true;

                    snprintf(
                        result.asset_name_to_register, 
                        sizeof(result.asset_name_to_register), 
                        "%s",
                        asset_name
                    );

                    snprintf(
                        result.asset_path_to_register, 
                        sizeof(result.asset_path_to_register),
                        "%s",
                        asset_path
                    );
                   
                    ImGui::CloseCurrentPopup();
                }

                ImGui::EndDisabled();
                ImGui::EndDisabled();

                ImGui::SameLine();

                if (ImGui::Button("Cancel"))
                {
                    ImGui::CloseCurrentPopup();
                }

                ImGui::EndPopup();
            }

        }

        ImGui::End();
    }

    return result;
}

void editor_ui_render(void)
{
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

void editor_ui_shutdown(void)
{
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    ui_state = {};
}

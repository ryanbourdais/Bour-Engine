#include "editor_app.h"

// openGL 4.1 Core
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include "../renderer/window.h"
#include "../editor/editor_ui.h"
#include "editor_project_files.h"
#include "../engine/timing.h"
#include "../utils/profiler.h"
#include "../controller/input.h"
#include "../engine/engine_runtime.h"

#define MAX_EDITOR_HIERARCHY_ITEMS 256
#define MAX_EDITOR_ASSET_ITEMS 64

#define ENGINE_SCENE_PATH_MAX_LENGTH 256
#define ENGINE_DEFAULT_SCENE_PATH "test_scene.json"

typedef struct EditorAppFrameProfile {
    ProcessTimer engine_update_timer;
    ProcessTimer scene_extract_timer;
    ProcessTimer editor_begin_timer;
    ProcessTimer renderer_timer;
    ProcessTimer editor_render_timer;
    ProcessTimer present_timer;
} EditorAppFrameProfile;

typedef struct EditorRuntimeFrameScratch {
    EngineRuntimeHierarchyItem runtime_hierarchy_items[
        MAX_EDITOR_HIERARCHY_ITEMS
    ];
    EditorHierarchyItem hierarchy_items[MAX_EDITOR_HIERARCHY_ITEMS];
    EditorAssetItem asset_items[MAX_EDITOR_ASSET_ITEMS];
    EngineRuntimeEntitySnapshot selected_entity;
} EditorRuntimeFrameScratch;

static EditorSelectedLightType editor_app_light_type_from_runtime(
    EngineRuntimeLightType light_type
)
{
    switch (light_type)
    {
        case ENGINE_RUNTIME_LIGHT_DIRECTIONAL:
            return EDITOR_SELECTED_LIGHT_DIRECTIONAL;
        case ENGINE_RUNTIME_LIGHT_POINT:
            return EDITOR_SELECTED_LIGHT_POINT;
        case ENGINE_RUNTIME_LIGHT_SPOT:
            return EDITOR_SELECTED_LIGHT_SPOT;
        default:
            return EDITOR_SELECTED_LIGHT_NONE;
    }
}

static const char *editor_app_mesh_source_name_from_runtime(
    EngineRuntimeMeshSourceType source_type
)
{
    switch (source_type)
    {
        case ENGINE_RUNTIME_MESH_SOURCE_ASSET:
            return "Asset";

        case ENGINE_RUNTIME_MESH_SOURCE_PRIMITIVE:
            return "Primitive";

        case ENGINE_RUNTIME_MESH_SOURCE_PROGRAMMABLE:
            return "Programmable";

        default:
            return "Unknown";
    }
}

static void editor_app_populate_runtime_frame(
    EngineRuntime *runtime,
    uint32_t selected_entity_id,
    EditorFrameData *frame,
    EditorRuntimeFrameScratch *scratch
)
{
    if (runtime == NULL || frame == NULL || scratch == NULL)
    {
        return;
    }

    *scratch = (EditorRuntimeFrameScratch){0};

    frame->asset_items = scratch->asset_items;
    frame->asset_item_count = 0;

    size_t known_asset_count = engine_runtime_get_known_asset_count(runtime);

    for (size_t index = 0;
         index < known_asset_count &&
         frame->asset_item_count < MAX_EDITOR_ASSET_ITEMS;
         index++)
    {
        EngineRuntimeKnownAsset asset = {0};

        if (!engine_runtime_get_known_asset(runtime, index, &asset))
        {
            continue;
        }

        EditorAssetItem *item =
            &scratch->asset_items[frame->asset_item_count++];

        item->display_name = asset.display_name;
        item->model_path = asset.model_path;
    }

    size_t hierarchy_count = engine_runtime_copy_hierarchy(
        runtime, 
        scratch->runtime_hierarchy_items, 
        MAX_EDITOR_HIERARCHY_ITEMS
    );

    for (size_t index = 0; index < hierarchy_count; index++)
    {
        scratch->hierarchy_items[index].entity_id =
            scratch->runtime_hierarchy_items[index].entity_id;
        scratch->hierarchy_items[index].name =
            scratch->runtime_hierarchy_items[index].name;
    }

    EngineRuntimeRenderStats render_stats =
        engine_runtime_get_render_stats(runtime);

    
    frame->entity_count = engine_runtime_get_entity_count(runtime);
    frame->renderable_count = render_stats.renderable_count;
    frame->renderer_mesh_count = render_stats.mesh_count;
    frame->renderer_vertex_count = render_stats.vertex_count;
    frame->renderer_triangle_count = render_stats.triangle_count;
    frame->renderer_texture_count = render_stats.texture_count;
    frame->renderer_submitted_draw_count =
        render_stats.submitted_draw_count;
    frame->renderer_submitted_mesh_count =
        render_stats.submitted_mesh_count;
    frame->renderer_submitted_vertex_count =
        render_stats.submitted_vertex_count;
    frame->renderer_submitted_triangle_count =
        render_stats.submitted_triangle_count;
    frame->renderer_missing_model_count =
        render_stats.missing_model_count;
    frame->renderer_viewport_width = render_stats.viewport_width;
    frame->renderer_viewport_height = render_stats.viewport_height;
    frame->renderer_render_target_resize_count =
        render_stats.render_target_resize_count;
    frame->renderer_render_target_noop_count =
        render_stats.render_target_noop_count;
    frame->renderer_zero_size_viewport_count =
        render_stats.zero_size_viewport_count;
    frame->resolved_scene_texture =
        engine_runtime_get_resolved_texture(runtime);
    
    EngineRuntimeRenderCameraSnapshot render_camera = {0};

    frame->has_render_camera =
        engine_runtime_get_render_camera_snapshot(
            runtime, 
            &render_camera
        );

    if (frame->has_render_camera)
    {
        for (size_t index = 0; index < 16; index++)
        {
            frame->render_camera_view_matrix[index] =
                render_camera.view_matrix[index];

            frame->render_camera_projection_matrix[index] =
                render_camera.projection_matrix[index];
        }
    }

    frame->hierarchy_items = scratch->hierarchy_items;
    frame->hierarchy_item_count = hierarchy_count;

    frame->selected_entity_id = selected_entity_id;
    frame->has_selected_entity = engine_runtime_get_entity_snapshot(
        runtime,
        selected_entity_id,
        &scratch->selected_entity
    );

    
    if (!frame->has_selected_entity)
    {
        frame->selected_entity_name = "No entity selected";
        return;
    }

    frame->selected_entity_name = scratch->selected_entity.name;
    frame->selected_entity_has_transform =
        scratch->selected_entity.has_transform;
    frame->selected_entity_is_renderable =
        scratch->selected_entity.has_mesh_renderer;
    frame->selected_mesh_source_name =
        editor_app_mesh_source_name_from_runtime(
            scratch->selected_entity.mesh_source_type
        );
    frame->selected_mesh_model_path =
        scratch->selected_entity.mesh_model_path;
    frame->selected_entity_is_programmable_mesh =
        scratch->selected_entity.is_programmable_mesh;
    frame->selected_programmable_mesh_id =
        scratch->selected_entity.programmable_mesh_id;
    frame->selected_programmable_plane_width =
        scratch->selected_entity.programmable_plane_width;
    frame->selected_programmable_plane_depth =
        scratch->selected_entity.programmable_plane_depth;
    frame->selected_programmable_mesh_dirty =
        scratch->selected_entity.programmable_mesh_dirty;

    for (size_t index = 0; index < 3; index++)
    {
        frame->selected_position[index] =
            scratch->selected_entity.position[index];
        frame->selected_rotation[index] =
            scratch->selected_entity.rotation[index];
        frame->selected_scale[index] =
            scratch->selected_entity.scale[index];
        frame->selected_light_ambient[index] =
            scratch->selected_entity.light_ambient[index];
        frame->selected_light_diffuse[index] =
            scratch->selected_entity.light_diffuse[index];
        frame->selected_light_specular[index] =
            scratch->selected_entity.light_specular[index];
        frame->selected_light_direction[index] =
            scratch->selected_entity.light_direction[index];
        frame->selected_light_position[index] =
            scratch->selected_entity.light_position[index];
    }

    frame->selected_light_type = editor_app_light_type_from_runtime(
        scratch->selected_entity.light_type
    );
}

struct EditorAppState
{
    GLFWwindow *window;

    EngineRuntime *authoring_runtime;
    EngineRuntime *preview_runtime;
    char project_root[ENGINE_RUNTIME_PROJECT_ROOT_MAX_LENGTH];
    unsigned int project_revision;
    EditorSimulationMode simulation_mode;
    float pending_mouse_delta_x;
    float pending_mouse_delta_y;

    EditorAppFrameProfile profile;
    ProcessTimerLogConfig profile_log_config;

    uint32_t selected_entity;
    bool editor_enabled;
    bool editor_scene_view_focused;
    bool editor_camera_capture_active;
    bool fps_enabled;
    FrameClock clock;
    double fps_title_countdown_time;

    bool stop_simulation_requested;
    char asset_creation_error[512];

    bool scene_dirty;
    EditorFileAction pending_file_action;
    bool file_change_approved;
    char file_change_error[512];
    EditorProjectInfo pending_project;
    char pending_scene_path[EDITOR_SCENE_PATH_CAPACITY];
    bool runtime_open_ready;
    bool scene_save_as_requested;
    char scene_save_error[512];
};

static EngineRuntime *editor_app_get_active_runtime(
    struct EditorAppState *engine
)
{
    if (engine == NULL)
    {
        return NULL;
    }

    if ((engine->simulation_mode ==
                EDITOR_SIMULATION_MODE_PLAYING ||
            engine->simulation_mode ==
            EDITOR_SIMULATION_MODE_PAUSED) &&
        engine->preview_runtime != NULL)
    {
        return engine->preview_runtime;
    }

    return engine->authoring_runtime;
}

static bool editor_app_start_simulation(
    struct EditorAppState *engine,
    int framebuffer_width,
    int framebuffer_height
)
{
    if (engine == NULL ||
        engine->authoring_runtime == NULL ||
        engine->preview_runtime != NULL ||
        engine->simulation_mode != EDITOR_SIMULATION_MODE_EDIT)
    {
        return false;
    }

    EngineRuntime *preview = engine_runtime_create_preview(
        engine->authoring_runtime, 
        framebuffer_width, 
        framebuffer_height
    );

    if (preview == NULL)
    {
        return false;
    }

    engine->preview_runtime = preview;
    engine->simulation_mode = EDITOR_SIMULATION_MODE_PLAYING;
    return true;
}

static void editor_app_stop_simulation(struct EditorAppState *engine)
{
    if (engine == NULL)
    {
        return;
    }

    engine_runtime_destroy(engine->preview_runtime);
    engine->preview_runtime = NULL;
    engine->simulation_mode = EDITOR_SIMULATION_MODE_EDIT;
}

static void editor_app_open_pending_runtime(
    struct EditorAppState *engine,
    int framebuffer_width,
    int framebuffer_height
)
{
    const bool opening_project =
        engine->pending_file_action == EDITOR_FILE_ACTION_OPEN_PROJECT;
    const bool opening_scene =
        engine->pending_file_action == EDITOR_FILE_ACTION_OPEN_SCENE;

    if (!engine->runtime_open_ready ||
        (!opening_project && !opening_scene) ||
        !engine->file_change_approved ||
        engine->simulation_mode != EDITOR_SIMULATION_MODE_EDIT ||
        engine->preview_runtime != NULL)
    {
        return;
    }

    if (framebuffer_width <= 0 || framebuffer_height <= 0)
    {
        return;
    }

    const char *replacement_project_root = opening_project
        ? engine->pending_project.project_root
        : engine->project_root;
    const char *replacement_scene_path = opening_project
        ? engine->pending_project.startup_scene
        : engine->pending_scene_path;

    EngineRuntimeCreateInfo create_info = {
        .scene_path = replacement_scene_path,
        .project_root = replacement_project_root,
        .entity_id_picking_enabled = true,
        .framebuffer_width = framebuffer_width,
        .framebuffer_height = framebuffer_height,
    };

    EngineRuntime *replacement = engine_runtime_create(&create_info);

    if (replacement == NULL)
    {
        engine->runtime_open_ready = false;

        snprintf(
            engine->file_change_error, 
            sizeof(engine->file_change_error), 
            "Failed to open %s: %.400s",
            opening_project ? "project" : "scene",
            opening_project
                ? replacement_project_root
                : replacement_scene_path
        );

        return;
    }

    EngineRuntime *previous = engine->authoring_runtime;
    engine->authoring_runtime = replacement;

    if (opening_project)
    {
        snprintf(
            engine->project_root,
            sizeof(engine->project_root),
            "%s",
            engine->pending_project.project_root
        );
    }

    engine->selected_entity = ENGINE_RUNTIME_INVALID_ENTITY_ID;
    engine->scene_dirty = false;
    engine->pending_mouse_delta_x = 0.0f;
    engine->pending_mouse_delta_y = 0.0f;
    engine->editor_scene_view_focused = false;
    engine->editor_camera_capture_active = false;
    engine->asset_creation_error[0] = '\0';

    glfwSetInputMode(engine->window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);

    engine->pending_file_action = EDITOR_FILE_ACTION_NONE;
    engine->pending_scene_path[0] = '\0';
    engine->file_change_approved = false;
    engine->runtime_open_ready = false;
    engine->file_change_error[0] = '\0';
    engine->scene_save_as_requested = false;
    engine->scene_save_error[0] = '\0';
    engine->project_revision++;

    engine_runtime_destroy(previous);
}

static void safe_exit()
{
    glfwTerminate(); 
}

static void error_callback(int error, const char *description)
{
    fprintf(stderr, "Error: %s\n", description);
}

static void initialize_glfw()
{
    glfwSetErrorCallback(error_callback);
}

static void set_hints()
{
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    // MSAA 8x
    glfwWindowHint(GLFW_SAMPLES, 8);
}

static void fps_counter(double *delta_time, double *title_countdown_time, GLFWwindow *window)
{
    *title_countdown_time -= *delta_time;
    if (*title_countdown_time <= 0.0 && *delta_time > 0.0)
    {
        double fps = 1.0 / *delta_time;

        // Create a string and put the FPS as the window title.
        char title[256];
        sprintf(title, "FPS = %.2lf", fps);
        glfwSetWindowTitle(window, title);
        *title_countdown_time = 0.1;
    }
}

static double elapsed_timer(double start, double end)
{
    return (end - start) * 1000.0;
}

static void mouse_callback(GLFWwindow *window, double xpos, double ypos)
{
    struct EditorAppState *engine = glfwGetWindowUserPointer(window);

    vec2s offsets = input_get_mouse_offsets(xpos, ypos);

    if (engine->editor_enabled && 
        !engine->editor_camera_capture_active)
    {
        return;
    }

    engine->pending_mouse_delta_x = offsets.x;
    engine->pending_mouse_delta_y = offsets.y;
}

static void editor_app_update_runtime(
    struct EditorAppState *engine
)
{
    if (engine == NULL)
    {
        return;
    }

    EngineRuntime *runtime = editor_app_get_active_runtime(engine);

    if (runtime == NULL)
    {
        return;
    }

    bool camera_input_enabled =
            !engine->editor_enabled ||
            engine->editor_scene_view_focused ||
            engine->editor_camera_capture_active;

    vec2s movement_axis = {0};

    if (camera_input_enabled)
    {
        movement_axis.x =
            (glfwGetKey(engine->window, GLFW_KEY_RIGHT) == GLFW_PRESS ? 1.0f : 0.0f) -
            (glfwGetKey(engine->window, GLFW_KEY_LEFT) == GLFW_PRESS ? 1.0f : 0.0f);

        movement_axis.y =
            (glfwGetKey(engine->window, GLFW_KEY_UP) == GLFW_PRESS ? 1.0f : 0.0f) -
            (glfwGetKey(engine->window, GLFW_KEY_DOWN) == GLFW_PRESS ? 1.0f : 0.0f);
    }

    EngineRuntimeInput input = {
        .movement_x = movement_axis.x,
        .movement_y = movement_axis.y,
        .mouse_delta_x = engine->pending_mouse_delta_x,
        .mouse_delta_y = engine->pending_mouse_delta_y,
        .camera_input_enabled = camera_input_enabled,
        .simulation_update_enabled =
            engine->simulation_mode == EDITOR_SIMULATION_MODE_PLAYING,
    };

    engine_runtime_update(
        runtime, 
        frame_clock_delta_time(&engine->clock),
        &input
    );

    engine->pending_mouse_delta_x = 0.0f;
    engine->pending_mouse_delta_y = 0.0f;
}

static void editor_app_update_camera_capture(
    struct EditorAppState *engine,
    bool begin_capture
)
{
    if (!engine->editor_enabled)
    {
        return;
    }

    if (engine->editor_camera_capture_active &&
        glfwGetMouseButton(
            engine->window, 
            GLFW_MOUSE_BUTTON_RIGHT
        ) != GLFW_PRESS)
    {
        engine->editor_camera_capture_active = false;
        glfwSetInputMode(
            engine->window, 
            GLFW_CURSOR, 
            GLFW_CURSOR_NORMAL
        );
        return;
    }

    if (!engine->editor_camera_capture_active && begin_capture)
    {
        engine->editor_camera_capture_active = true;
        glfwSetInputMode(
            engine->window, 
            GLFW_CURSOR, 
            GLFW_CURSOR_DISABLED
        );
    }
}

static bool editor_app_execute_command(
    struct EditorAppState *engine,
    const EngineRuntimeCommand *command,
    uint32_t *out_affected_entity_id
)
{
    if (engine == NULL || command == NULL)
    {
        return false;
    }

    EngineRuntime *runtime = editor_app_get_active_runtime(engine);

    if (runtime == NULL)
    {
        return false;
    }

    EngineRuntimeCommandResult result =
        engine_runtime_execute_command(
            runtime, 
            command, 
            out_affected_entity_id
        );

    if (result != ENGINE_RUNTIME_COMMAND_OK)
    {
        fprintf(
            stderr,
            "Runtime command failed: %d\n",
            result
        );

        return false;
    }

    if (runtime == engine->authoring_runtime)
    {
        switch (command->type)
        {
            case ENGINE_RUNTIME_COMMAND_CREATE_EMPTY_ENTITY:
            case ENGINE_RUNTIME_COMMAND_CREATE_RENDERABLE_ENTITY:
            case ENGINE_RUNTIME_COMMAND_CREATE_PRIMITIVE_ENTITY:
            case ENGINE_RUNTIME_COMMAND_CREATE_PROGRAMMABLE_PLANE:
            case ENGINE_RUNTIME_COMMAND_DELETE_ENTITY:
            case ENGINE_RUNTIME_COMMAND_DUPLICATE_ENTITY:
            case ENGINE_RUNTIME_COMMAND_RENAME_ENTITY:
            case ENGINE_RUNTIME_COMMAND_SET_TRANSFORM:
            case ENGINE_RUNTIME_COMMAND_SET_LIGHT:
                engine->scene_dirty = true;
                break;

            case ENGINE_RUNTIME_COMMAND_SAVE_SCENE:
            case ENGINE_RUNTIME_COMMAND_LOAD_SCENE:
                engine->scene_dirty = false;
                break;

            case ENGINE_RUNTIME_COMMAND_REGISTER_PROJECT_ASSET:
                break;

            default:
                break;
        }
    }

    return true;
}

static void run_editor_app_loop(struct EditorAppState *engine)
{
    while (!window_should_close(engine->window))
    {
        double current_time = glfwGetTime();

        frame_clock_update(&engine->clock, current_time);

        if (engine->fps_enabled)
        {
            fps_counter(&engine->clock.delta_time, &engine->fps_title_countdown_time, engine->window);
        }
        else
        {
            char title[256];
            sprintf(title, "Bour Engine");
            glfwSetWindowTitle(engine->window, title);
        }

        window_poll_events();

        editor_app_update_camera_capture(engine, false);

        double delta_time = frame_clock_delta_time(&engine->clock);

        EditorRuntimeFrameScratch runtime_frame_scratch = {0};

        EditorFrameData editor_frame = {
            .delta_time = delta_time,
            .fps = delta_time > 0.0 ? 1.0 / delta_time : 0.0,
            .profile_engine_update_ms = 
                engine->profile.engine_update_timer.last_ms,
            .profile_scene_extract_ms =
                engine->profile.scene_extract_timer.last_ms,
            .profile_editor_begin_ms =
                engine->profile.editor_begin_timer.last_ms,
            .profile_renderer_ms =
                engine->profile.renderer_timer.last_ms,
            .profile_editor_render_ms =
                engine->profile.editor_render_timer.last_ms,
            .profile_present_ms =
                engine->profile.present_timer.last_ms,
            .simulation_mode = engine->simulation_mode,
            .asset_creation_error = engine->asset_creation_error,
            .project_root = engine->project_root,
            .scene_path = engine_runtime_get_current_scene_path(
                    engine->authoring_runtime
            ),
            .project_revision = engine->project_revision,
            .scene_dirty = engine->scene_dirty,
            .confirm_file_change =
                engine->pending_file_action != EDITOR_FILE_ACTION_NONE &&
                !engine->file_change_approved,
            .file_change_error = engine->file_change_error,
            .choose_project =
                engine->pending_file_action == EDITOR_FILE_ACTION_OPEN_PROJECT &&
                engine->file_change_approved &&
                !engine->runtime_open_ready &&
                engine->simulation_mode == EDITOR_SIMULATION_MODE_EDIT &&
                engine->preview_runtime == NULL,
            .choose_new_project =
                engine->pending_file_action == EDITOR_FILE_ACTION_NEW_PROJECT &&
                engine->file_change_approved &&
                !engine->runtime_open_ready &&
                engine->simulation_mode == EDITOR_SIMULATION_MODE_EDIT &&
                engine->preview_runtime == NULL,
            .choose_new_scene =
                engine->pending_file_action == EDITOR_FILE_ACTION_NEW_SCENE &&
                engine->file_change_approved &&
                !engine->runtime_open_ready &&
                engine->simulation_mode == EDITOR_SIMULATION_MODE_EDIT &&
                engine->preview_runtime == NULL,
            .choose_scene_open =
                engine->pending_file_action == EDITOR_FILE_ACTION_OPEN_SCENE &&
                engine->file_change_approved &&
                !engine->runtime_open_ready &&
                engine->simulation_mode == EDITOR_SIMULATION_MODE_EDIT &&
                engine->preview_runtime == NULL,
            .choose_scene_save =
                engine->scene_save_as_requested &&
                engine->simulation_mode == EDITOR_SIMULATION_MODE_EDIT &&
                engine->preview_runtime == NULL &&
                engine->pending_file_action == EDITOR_FILE_ACTION_NONE,
            .scene_save_error = engine->scene_save_error,
        };

        process_timer_begin(
            &engine->profile.scene_extract_timer, 
            glfwGetTime()
        );

        editor_app_populate_runtime_frame(
            editor_app_get_active_runtime(engine), 
            engine->selected_entity, 
            &editor_frame, 
            &runtime_frame_scratch
        );

        process_timer_end(
            &engine->profile.scene_extract_timer, 
            glfwGetTime()
        );

        process_timer_log_report(
            &engine->profile.scene_extract_timer, 
            &engine->profile_log_config
        );

        int window_framebuffer_width = 0;
        int window_framebuffer_height = 0;

        window_get_framebuffer_size(
            engine->window,
            &window_framebuffer_width,
            &window_framebuffer_height
        );

        int runtime_framebuffer_width = window_framebuffer_width;
        int runtime_framebuffer_height = window_framebuffer_height;
        bool viewport_pick_requested = false;
        float viewport_pick_u = 0.0f;
        float viewport_pick_v = 0.0f;

        if (engine->editor_enabled)
        {
            process_timer_begin(&engine->profile.editor_begin_timer, glfwGetTime());

            EditorFrameResult editor_result = editor_ui_begin_frame(&editor_frame);

            engine->editor_scene_view_focused =
                editor_result.viewport.focused;

            editor_app_update_camera_capture(
                engine, 
                editor_result.viewport.secondary_pressed
            );

            runtime_framebuffer_width = editor_result.viewport.framebuffer_width;
            runtime_framebuffer_height = editor_result.viewport.framebuffer_height;

            if (editor_result.viewport.primary_clicked)
            {
                viewport_pick_requested = true;
                viewport_pick_u = editor_result.viewport.primary_click_u;
                viewport_pick_v = editor_result.viewport.primary_click_v;
            }

            if (editor_result.start_simulation &&
                engine->pending_file_action == EDITOR_FILE_ACTION_NONE &&
                !engine->scene_save_as_requested
            )
            {
                editor_app_start_simulation(
                    engine, 
                    runtime_framebuffer_width, 
                    runtime_framebuffer_height
                );
            }

            else if (editor_result.pause_simulation &&
                    engine->simulation_mode == EDITOR_SIMULATION_MODE_PLAYING)
            {
                engine->simulation_mode = EDITOR_SIMULATION_MODE_PAUSED;
            }

            else if (editor_result.resume_simulation &&
                    engine->simulation_mode == EDITOR_SIMULATION_MODE_PAUSED)
            {
                engine->simulation_mode = EDITOR_SIMULATION_MODE_PLAYING;
            }
            
            else if (editor_result.stop_simulation &&
                     engine->preview_runtime != NULL)
            {
                engine->simulation_mode = EDITOR_SIMULATION_MODE_PAUSED;
                engine->stop_simulation_requested = true;
            }

            editor_app_update_runtime(engine);

            process_timer_end(&engine->profile.editor_begin_timer, glfwGetTime());
            process_timer_log_report(&engine->profile.editor_begin_timer, &engine->profile_log_config);

            uint32_t affected_entity_id = ENGINE_RUNTIME_INVALID_ENTITY_ID;
            EngineRuntimeCommand command = {0};
            
            if (engine->simulation_mode == EDITOR_SIMULATION_MODE_EDIT &&
                engine->preview_runtime == NULL)
            {
                if (editor_result.file_action != EDITOR_FILE_ACTION_NONE)
                {
                    engine->pending_file_action = editor_result.file_action;
                    engine->pending_scene_path[0] = '\0';
                    engine->file_change_approved = !engine->scene_dirty;
                    engine->file_change_error[0] = '\0';
                    engine->runtime_open_ready = false;
                    engine->scene_save_as_requested = false;
                    engine->scene_save_error[0] = '\0';
                }

                if (engine->pending_file_action != EDITOR_FILE_ACTION_NONE)
                {
                    switch (editor_result.unsaved_choice) 
                    {
                        case EDITOR_UNSAVED_CHOICE_SAVE:
                        {
                            EngineRuntimeCommand save_command = {
                                .type = ENGINE_RUNTIME_COMMAND_SAVE_SCENE
                            };

                            if (editor_app_execute_command(engine, &save_command, NULL))
                            {
                                engine->file_change_approved = true;
                                engine->file_change_error[0] = '\0';
                            }
                            else
                            {
                                snprintf(
                                    engine->file_change_error, 
                                    sizeof(engine->file_change_error), 
                                    "Could not save the scene. The current scene "
                                    "has been retained."
                                );
                            }

                            break;
                        }

                        case EDITOR_UNSAVED_CHOICE_DISCARD:
                            engine->file_change_approved = true;
                            engine->file_change_error[0] = '\0';
                            break;
                        
                        case EDITOR_UNSAVED_CHOICE_CANCEL:
                            engine->pending_file_action = EDITOR_FILE_ACTION_NONE;
                            engine->pending_scene_path[0] = '\0';
                            engine->file_change_approved = false;
                            engine->file_change_error[0] = '\0';
                            engine->runtime_open_ready = false;
                            break;

                        case EDITOR_UNSAVED_CHOICE_NONE:
                            break;
                    
                    }    
                }
            }

            if (engine->simulation_mode == EDITOR_SIMULATION_MODE_EDIT &&
                engine->preview_runtime == NULL &&
                engine->pending_file_action != EDITOR_FILE_ACTION_NONE &&
                engine->file_change_approved)
            {
                if (editor_result.cancel_file_change)
                {
                    engine->pending_file_action = EDITOR_FILE_ACTION_NONE;
                    engine->pending_scene_path[0] = '\0';
                    engine->file_change_approved = false;
                    engine->runtime_open_ready = false;
                    engine->file_change_error[0] = '\0';
                }
                else if (engine->pending_file_action == EDITOR_FILE_ACTION_NEW_SCENE &&
                         editor_result.scene_creation_requested)
                {
                    if (editor_project_create_scene_from_template(
                            "templates/starter/test_scene.json",
                            engine->project_root,
                            editor_result.new_scene_path,
                            engine->file_change_error,
                            sizeof(engine->file_change_error)
                        ))
                    {
                        snprintf(
                            engine->pending_scene_path,
                            sizeof(engine->pending_scene_path),
                            "%s",
                            editor_result.new_scene_path
                        );

                        engine->pending_file_action = EDITOR_FILE_ACTION_OPEN_SCENE;
                        engine->runtime_open_ready = true;
                    }
                }
                else if (engine->pending_file_action == EDITOR_FILE_ACTION_OPEN_SCENE &&
                         editor_result.scene_open_path_selected)
                {
                    snprintf(
                        engine->pending_scene_path,
                        sizeof(engine->pending_scene_path),
                        "%s",
                        editor_result.scene_open_path
                    );

                    engine->file_change_error[0] = '\0';
                    engine->runtime_open_ready = true;
                }
                else if (engine->pending_file_action == EDITOR_FILE_ACTION_OPEN_PROJECT &&
                         editor_result.project_descriptor_selected
                )
                {
                    EditorProjectInfo candidate = {0};
                    
                    if (editor_project_load_descriptor(
                            editor_result.project_descriptor_path, 
                            &candidate, 
                            engine->file_change_error, 
                            sizeof(engine->file_change_error)
                        ))
                    {
                        engine->pending_project = candidate;
                        engine->runtime_open_ready = true;
                    }
                }
                else if (engine->pending_file_action == EDITOR_FILE_ACTION_NEW_PROJECT &&
                         editor_result.project_creation_requested)
                {
                    char destination[
                        EDITOR_PROJECT_PARENT_PATH_CAPACITY +
                        EDITOR_PROJECT_NAME_CAPACITY + 1
                    ];

                    int destination_length = snprintf(
                        destination, 
                        sizeof(destination), 
                        "%s/%s",
                        editor_result.project_parent_directory,
                        editor_result.new_project_name
                    );
                    
                    if (destination_length < 0 ||
                        (size_t)destination_length >= sizeof(destination))
                    {
                        snprintf(
                            engine->file_change_error, 
                            sizeof(engine->file_change_error), 
                            "The destination project path is too long."
                        );
                    }
                    else
                    {
                        char created_root[EDITOR_PROJECT_ROOT_CAPACITY];

                        if (editor_project_create_from_template(
                                "templates/starter", 
                                destination, 
                                created_root, 
                                sizeof(created_root), 
                                engine->file_change_error, 
                                sizeof(engine->file_change_error)
                            ))
                        {
                            char descriptor_path[
                                EDITOR_PROJECT_ROOT_CAPACITY +
                                sizeof("/bour.project.json")
                            ];
                            
                            snprintf(
                                descriptor_path, 
                                sizeof(descriptor_path), 
                                "%s/bour.project.json",
                                created_root
                            );

                            EditorProjectInfo candidate = {0};

                            if (editor_project_load_descriptor(
                                    descriptor_path, 
                                    &candidate, 
                                    engine->file_change_error, 
                                    sizeof(engine->file_change_error)
                                ))
                            {
                                engine->pending_project = candidate;
                                engine->pending_file_action = EDITOR_FILE_ACTION_OPEN_PROJECT;
                                engine->runtime_open_ready = true;
                            }
                        }
                    }
                }
            }

            if (editor_result.register_project_asset &&
                engine->simulation_mode == EDITOR_SIMULATION_MODE_EDIT &&
                engine->preview_runtime == NULL)
            {
                command = (EngineRuntimeCommand){0};
                command.type = ENGINE_RUNTIME_COMMAND_REGISTER_PROJECT_ASSET;

                snprintf(
                    command.name, 
                    sizeof(command.name), 
                    "%s",
                    editor_result.asset_name_to_register
                );

                snprintf(
                    command.model_path, 
                    sizeof(command.model_path), 
                    "%s",
                    editor_result.asset_path_to_register);

                engine->asset_creation_error[0] = '\0';

                if (!editor_app_execute_command(engine, &command, NULL))
                {
                    snprintf(
                        engine->asset_creation_error, 
                        sizeof(engine->asset_creation_error), 
                        "Could not register '%s'. Check the name, supported path, "
                        "file access, duplicate registration, and catalog write access.",
                        command.model_path
                    );
                }
            }

            if (editor_result.create_empty_entity)
            {
                command.type =
                    ENGINE_RUNTIME_COMMAND_CREATE_EMPTY_ENTITY;

                snprintf(
                    command.name, 
                    ENGINE_RUNTIME_ENTITY_NAME_MAX_LENGTH, 
                    "%s",
                    "Empty Entity"
                );

                if (editor_app_execute_command(
                        engine, 
                        &command, 
                        &affected_entity_id
                    ))
                {
                    engine->selected_entity = affected_entity_id;
                }
            }

            if (editor_result.create_renderable_entity)
            {
                command = (EngineRuntimeCommand){0};
                command.type =
                    ENGINE_RUNTIME_COMMAND_CREATE_RENDERABLE_ENTITY;

                snprintf(
                    command.model_path, 
                    sizeof(command.model_path), 
                    "%s",
                    editor_result.model_path_to_create
                );

                engine->asset_creation_error[0] = '\0';

                if (editor_app_execute_command(
                        engine, 
                        &command, 
                        &affected_entity_id
                    ))
                {
                    engine->selected_entity = affected_entity_id;
                }
                else 
                {
                    snprintf(
                        engine->asset_creation_error, 
                        sizeof(engine->asset_creation_error), 
                        "Could not add '%s'. Check that the supported model exists "
                        "under this projects assets directory.",
                        command.model_path[0] != '\0'
                            ? command.model_path
                            : "default model"
                    );
                }
            }

            if (editor_result.create_primitive_entity)
            {
                command = (EngineRuntimeCommand){0};
                command.type =
                    ENGINE_RUNTIME_COMMAND_CREATE_PRIMITIVE_ENTITY;

                bool primitive_is_valid = true;

                switch (editor_result.primitive_type_to_create) 
                {
                    case BUILTIN_PRIMITIVE_CUBE:
                        command.primitive_type =
                            ENGINE_RUNTIME_PRIMITIVE_CUBE;
                        break;

                    case BUILTIN_PRIMITIVE_PLANE:
                        command.primitive_type =
                            ENGINE_RUNTIME_PRIMITIVE_PLANE;
                        break;

                    case BUILTIN_PRIMITIVE_QUAD:
                        command.primitive_type =
                            ENGINE_RUNTIME_PRIMITIVE_QUAD;
                        break;

                    case BUILTIN_PRIMITIVE_UV_SPHERE:
                        command.primitive_type =
                            ENGINE_RUNTIME_PRIMITIVE_UV_SPHERE;
                        break;

                    case BUILTIN_PRIMITIVE_CYLINDER:
                        command.primitive_type =
                            ENGINE_RUNTIME_PRIMITIVE_CYLINDER;
                        break;

                    default:
                        command.type =
                            ENGINE_RUNTIME_COMMAND_CREATE_EMPTY_ENTITY;
                        primitive_is_valid = false;
                        break;
                }

                if (primitive_is_valid &&
                    editor_app_execute_command(
                        engine, 
                        &command, 
                        &affected_entity_id
                    ))
                {
                    engine->selected_entity = affected_entity_id;
                }
            }

            if (editor_result.create_programmable_plane)
            {
               command = (EngineRuntimeCommand){0};
               command.type =
                   ENGINE_RUNTIME_COMMAND_CREATE_PROGRAMMABLE_PLANE;
               command.programmable_plane_width = 2.0f;
               command.programmable_plane_depth = 2.0f;

               snprintf(
                    command.name, 
                    ENGINE_RUNTIME_ENTITY_NAME_MAX_LENGTH, 
                    "%s",
                    "Programmable Plane"
                );
                
               if (editor_app_execute_command(
                        engine,
                        &command,
                        &affected_entity_id
                    ))
                {
                    engine->selected_entity = affected_entity_id;
                }
            }

            if (engine->simulation_mode == EDITOR_SIMULATION_MODE_EDIT &&
                engine->preview_runtime == NULL &&
                engine->pending_file_action == EDITOR_FILE_ACTION_NONE)
            {
                if (editor_result.request_scene_save_as)
                {
                    engine->scene_save_as_requested = true;
                    engine->scene_save_error[0] = '\0';
                }

                if (engine->scene_save_as_requested)
                {
                    if (editor_result.cancel_scene_save_as)
                    {
                        engine->scene_save_as_requested = false;
                        engine->scene_save_error[0] = '\0';
                    }
                    else if (editor_result.scene_save_path_selected)
                    {
                        command = (EngineRuntimeCommand){
                            .type = ENGINE_RUNTIME_COMMAND_SAVE_SCENE,
                        };

                        snprintf(
                            command.scene_path, 
                            sizeof(command.scene_path),
                            "%s",
                            editor_result.scene_save_path
                        );

                        if (editor_app_execute_command(engine, &command, NULL))
                        {
                            engine->scene_save_as_requested = false;
                            engine->scene_save_error[0] = '\0';
                        }
                        else
                        {
                            snprintf(
                                engine->scene_save_error, 
                                sizeof(engine->scene_save_error), 
                                "Could not save scene '%s'. "
                                "The current scene path has not changed.",
                                editor_result.scene_save_path
                            );
                        }
                    }
                }
            }

            if (editor_result.save_scene &&
                engine->simulation_mode == EDITOR_SIMULATION_MODE_EDIT)
            {
                command = (EngineRuntimeCommand) {
                    .type = ENGINE_RUNTIME_COMMAND_SAVE_SCENE,
                };

                editor_app_execute_command(engine, &command, NULL);
            }

            if (editor_result.load_scene &&
                engine->simulation_mode == EDITOR_SIMULATION_MODE_EDIT)
            {
                command = (EngineRuntimeCommand) {
                    .type = ENGINE_RUNTIME_COMMAND_LOAD_SCENE,
                };

                if (editor_app_execute_command(engine, &command, NULL))
                {
                    engine->selected_entity = ENGINE_RUNTIME_INVALID_ENTITY_ID;
                }
            }

            if (editor_frame.has_selected_entity)
            {
                if (editor_result.delete_selected_entity)
                {
                    command = (EngineRuntimeCommand) {
                        .type = ENGINE_RUNTIME_COMMAND_DELETE_ENTITY,
                        .entity_id = editor_frame.selected_entity_id,
                    };

                    if (editor_app_execute_command(
                            engine, 
                            &command, 
                            NULL
                        ))
                    {
                        engine->selected_entity = ENGINE_RUNTIME_INVALID_ENTITY_ID;
                    }
                }
                else
                {
                    if (editor_result.duplicate_selected_entity)
                    {
                        command = (EngineRuntimeCommand) {
                            .type = ENGINE_RUNTIME_COMMAND_DUPLICATE_ENTITY,
                            .entity_id = editor_frame.selected_entity_id,
                        };

                        if (editor_app_execute_command(
                                engine, 
                                &command, 
                                &affected_entity_id
                            ))
                        {
                            engine->selected_entity = affected_entity_id;
                        }
                    }

                    if (editor_result.rename_selected_entity)
                    {
                        command = (EngineRuntimeCommand) {
                            .type = ENGINE_RUNTIME_COMMAND_RENAME_ENTITY,
                            .entity_id =
                                editor_frame.selected_entity_id,
                        };

                        snprintf(
                            command.name, 
                            ENGINE_RUNTIME_ENTITY_NAME_MAX_LENGTH, 
                            "%s",
                            editor_result.edited_name
                        );

                        editor_app_execute_command(
                            engine, 
                            &command, 
                            NULL
                        );
                    }

                    if (editor_result.transform_changed)
                    {
                        command = (EngineRuntimeCommand) {
                            .type = ENGINE_RUNTIME_COMMAND_SET_TRANSFORM,
                            .entity_id = editor_frame.selected_entity_id,
                            .position = {
                                editor_result.edited_position[0],
                                editor_result.edited_position[1],
                                editor_result.edited_position[2],
                            },
                            .rotation = {
                                editor_result.edited_rotation[0],
                                editor_result.edited_rotation[1],
                                editor_result.edited_rotation[2],
                            },
                            .scale = {
                                editor_result.edited_scale[0],
                                editor_result.edited_scale[1],
                                editor_result.edited_scale[2],
                            },
                        };

                        editor_app_execute_command(
                            engine, 
                            &command, 
                            NULL
                        );
                    }

                    if (editor_result.light_changed)
                    {
                        command = (EngineRuntimeCommand) {
                            .type = ENGINE_RUNTIME_COMMAND_SET_LIGHT,
                            .entity_id = editor_frame.selected_entity_id,
                            .light_ambient = {
                                editor_result.edited_light_ambient[0],
                                editor_result.edited_light_ambient[1],
                                editor_result.edited_light_ambient[2],
                            },
                            .light_diffuse = {
                                editor_result.edited_light_diffuse[0],
                                editor_result.edited_light_diffuse[1],
                                editor_result.edited_light_diffuse[2],
                            },
                            .light_specular = {
                                editor_result.edited_light_specular[0],
                                editor_result.edited_light_specular[1],
                                editor_result.edited_light_specular[2],
                            },
                            .light_direction = {
                                editor_result.edited_light_direction[0],
                                editor_result.edited_light_direction[1],
                                editor_result.edited_light_direction[2],
                            },
                            .light_position = {
                                editor_result.edited_light_position[0],
                                editor_result.edited_light_position[1],
                                editor_result.edited_light_position[2],
                            },
                        };

                        editor_app_execute_command(
                            engine, 
                            &command, 
                            NULL
                        );
                    }
                }
            }

            if (editor_result.selection_changed)
            {
                engine->selected_entity = editor_result.selected_entity_id;
            }
        }
        else {
            editor_app_update_runtime(engine);
        }
        process_timer_begin(&engine->profile.renderer_timer, glfwGetTime());

        EngineRuntimeRenderTarget render_target = {
            .framebuffer_width = runtime_framebuffer_width,
            .framebuffer_height = runtime_framebuffer_height,
            .type = engine->editor_enabled
                ? ENGINE_RUNTIME_RENDER_TARGET_OFFSCREEN_TEXTURE
                : ENGINE_RUNTIME_RENDER_TARGET_DEFAULT_FRAMEBUFFER,
        };

        engine_runtime_render(editor_app_get_active_runtime(engine), &render_target);

        process_timer_end(&engine->profile.renderer_timer, glfwGetTime());
        process_timer_log_report(&engine->profile.renderer_timer, &engine->profile_log_config);

        if (viewport_pick_requested)
        {
            engine->selected_entity = engine_runtime_pick_entity(
                editor_app_get_active_runtime(engine),
                viewport_pick_u,
                viewport_pick_v
            );
        }

        if (engine->editor_enabled)
        {
            process_timer_begin(&engine->profile.editor_render_timer, glfwGetTime());

            glBindFramebuffer(GL_FRAMEBUFFER, 0);
            glViewport(0, 0, window_framebuffer_width, window_framebuffer_height);
            glClearColor(0.08f, 0.08f, 0.08f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            editor_ui_render();

            if (engine->stop_simulation_requested)
            {
                editor_app_stop_simulation(engine);
                engine->stop_simulation_requested = false;
            }

            int project_framebuffer_width = runtime_framebuffer_width;
            int project_framebuffer_height = runtime_framebuffer_height;

            if (project_framebuffer_width <= 0 || project_framebuffer_height <= 0)
            {
                project_framebuffer_width = window_framebuffer_width;
                project_framebuffer_height = window_framebuffer_height;
            }

            editor_app_open_pending_runtime(
                engine, 
                project_framebuffer_width, 
                project_framebuffer_height
            );

            process_timer_end(&engine->profile.editor_render_timer, glfwGetTime());
            process_timer_log_report(&engine->profile.editor_render_timer, &engine->profile_log_config);
        }
        process_timer_begin(&engine->profile.present_timer, glfwGetTime());

        window_present(engine->window);
        
        process_timer_end(&engine->profile.present_timer, glfwGetTime());
        process_timer_log_report(&engine->profile.present_timer, &engine->profile_log_config);
    }
}

int editor_app_run(
    bool fullscreen,
    bool fps_enabled,
    bool vsync_enabled,
    const char *project_root
)
{
    initialize_glfw();
    if (!glfwInit())
    {
        fprintf(stderr, "GLFW init failed");
        safe_exit();
        return 1;
    }

    set_hints();

    GLFWwindow *window = window_create(fullscreen, vsync_enabled);
    if (window == NULL)
    {
        safe_exit();
        return 1;
    }

    glfwSetKeyCallback(window, NULL);

    struct EditorAppState engine = {
        .window = window,
        .editor_enabled = true,
        .editor_camera_capture_active = false,
        .selected_entity = ENGINE_RUNTIME_INVALID_ENTITY_ID,
        .fps_enabled = fps_enabled,
        .fps_title_countdown_time = 0.1,
        .profile_log_config = {
            .report_interval_samples = 300,
            .log_average_reports = true,
        },
    };

    const char *requested_project_root =
        project_root != NULL && project_root[0] != '\0'
            ? project_root
            : ".";

    int project_root_length = snprintf(
        engine.project_root, 
        sizeof(engine.project_root), 
        "%s",
        requested_project_root
    );

    if (project_root_length < 0 ||
        (size_t)project_root_length >= sizeof(engine.project_root))
    {
        fprintf(stderr, "Project root path is too long\n");
        window_destroy(window);
        safe_exit();
        return 1;
    }

    glfwSetInputMode(
        engine.window,
        GLFW_CURSOR,
        GLFW_CURSOR_NORMAL
    );

    frame_clock_init(&engine.clock, glfwGetTime());

    glfwSetWindowUserPointer(window, &engine);
    glfwSetCursorPosCallback(window, mouse_callback);

    int framebuffer_width = 0;
    int framebuffer_height = 0;

    window_get_framebuffer_size(
        engine.window, 
        &framebuffer_width, 
        &framebuffer_height
    );

    EngineRuntimeCreateInfo runtime_create_info = {
        .scene_path = ENGINE_DEFAULT_SCENE_PATH,
        .entity_id_picking_enabled = true,
        .framebuffer_width = framebuffer_width,
        .framebuffer_height = framebuffer_height,
        .project_root = engine.project_root,
    };

    engine.authoring_runtime = engine_runtime_create(&runtime_create_info);
    engine.simulation_mode = EDITOR_SIMULATION_MODE_EDIT;

    if (engine.authoring_runtime == NULL)
    {
        fprintf(stderr, "Failed to initialize runtime\n");
        process_timer_log_config_close(&engine.profile_log_config);
        window_destroy(window);
        safe_exit();
        return 1;
    }

    if (engine.editor_enabled)
    { 
        if (editor_ui_init(engine.window) != 0)
        {
            fprintf(stderr, "Failed to initialize editor UI\n");
            return 1;
        }
    }

    process_timer_init(&engine.profile.engine_update_timer, "Engine Update", 16.67, true);
    process_timer_init(&engine.profile.scene_extract_timer, "Scene Extract", 16.67, true);
    process_timer_init(&engine.profile.editor_begin_timer, "Editor Begin", 16.67, true);
    process_timer_init(&engine.profile.renderer_timer, "Renderer", 16.67, true);
    process_timer_init(&engine.profile.editor_render_timer, "Editor Render", 16.67, true);
    process_timer_init(&engine.profile.present_timer, "Present", 100.0, false);

    if (!process_timer_log_config_open(
        &engine.profile_log_config,
        "profile_averages.csv",
        "profile_warnings.csv",
        300,
        true
    ))
    {
        fprintf(stderr, "Failed to open profiler log fields\n");
    }

    run_editor_app_loop(&engine);
    process_timer_log_config_close(&engine.profile_log_config);
    
    engine_runtime_destroy(engine.preview_runtime);
    engine_runtime_destroy(engine.authoring_runtime);

    if (engine.editor_enabled)
    {
        editor_ui_shutdown();
    }
    window_destroy(window);
    safe_exit();

    return 0;
}

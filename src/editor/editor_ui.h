#pragma once

#include "../geometry/primitive_types.h"

#include <stddef.h>
#include <stdbool.h>

struct GLFWwindow;

#ifdef __cplusplus
extern "C"{
#endif

typedef struct EditorHierarchyItem {
    unsigned int entity_id;
    const char *name;
} EditorHierarchyItem;

typedef struct EditorAssetItem {
    const char *display_name;
    const char *model_path;
} EditorAssetItem;

typedef enum EditorSelectedLightType {
    EDITOR_SELECTED_LIGHT_NONE = 0,
    EDITOR_SELECTED_LIGHT_DIRECTIONAL,
    EDITOR_SELECTED_LIGHT_POINT,
    EDITOR_SELECTED_LIGHT_SPOT,
} EditorSelectedLightType;

typedef enum EditorSimulationMode {
    EDITOR_SIMULATION_MODE_EDIT = 0,
    EDITOR_SIMULATION_MODE_PLAYING,
    EDITOR_SIMULATION_MODE_PAUSED,
} EditorSimulationMode;

typedef enum EditorFileAction {
    EDITOR_FILE_ACTION_NONE = 0,
    EDITOR_FILE_ACTION_NEW_PROJECT,
    EDITOR_FILE_ACTION_OPEN_PROJECT,
    EDITOR_FILE_ACTION_OPEN_SCENE,
    EDITOR_FILE_ACTION_NEW_SCENE
} EditorFileAction;

typedef enum EditorUnsavedChoice {
    EDITOR_UNSAVED_CHOICE_NONE = 0,
    EDITOR_UNSAVED_CHOICE_SAVE,
    EDITOR_UNSAVED_CHOICE_DISCARD,
    EDITOR_UNSAVED_CHOICE_CANCEL
} EditorUnsavedChoice;

typedef struct EditorFrameData {
    double delta_time;
    double fps;
    size_t entity_count;
    size_t renderable_count;
    size_t renderer_mesh_count;    
    size_t renderer_vertex_count;
    size_t renderer_triangle_count;
    size_t renderer_texture_count;
    unsigned int selected_entity_id;
    bool has_selected_entity;
    bool selected_entity_has_transform;
    const char *selected_entity_name;
    bool selected_entity_is_renderable;
    const char *selected_mesh_source_name;
    const char *selected_mesh_model_path;
    bool selected_entity_is_programmable_mesh;
    unsigned int selected_programmable_mesh_id;
    float selected_programmable_plane_width;
    float selected_programmable_plane_depth;
    bool selected_programmable_mesh_dirty;
    float selected_position[3];
    float selected_rotation[3];
    float selected_scale[3];

    bool has_render_camera;
    float render_camera_view_matrix[16];
    float render_camera_projection_matrix[16];

    EditorSelectedLightType selected_light_type;
    float selected_light_ambient[3];
    float selected_light_diffuse[3];
    float selected_light_specular[3];
    float selected_light_direction[3];
    float selected_light_position[3];

    double profile_engine_update_ms;
    double profile_scene_extract_ms;
    double profile_editor_begin_ms;
    double profile_renderer_ms;
    double profile_editor_render_ms;
    double profile_present_ms;

    size_t renderer_submitted_draw_count;
    size_t renderer_submitted_mesh_count;
    size_t renderer_submitted_vertex_count;
    size_t renderer_submitted_triangle_count;
    size_t renderer_missing_model_count;
    int renderer_viewport_width;
    int renderer_viewport_height;
    size_t renderer_render_target_resize_count;
    size_t renderer_render_target_noop_count;
    size_t renderer_zero_size_viewport_count;

    unsigned int resolved_scene_texture;

    EditorSimulationMode simulation_mode;

    const EditorHierarchyItem *hierarchy_items;
    size_t hierarchy_item_count;

    const EditorAssetItem *asset_items;
    size_t asset_item_count;
    const char *asset_creation_error;

    const char *project_root;
    const char *scene_path;
    unsigned int project_revision;
    bool scene_dirty;
    bool confirm_file_change;
    const char *file_change_error;
    bool choose_project;
    bool choose_new_project;
    bool choose_new_scene;
    bool choose_scene_open;
    bool choose_scene_save;
    const char *scene_save_error;
} EditorFrameData;

#define EDITOR_ENTITY_NAME_MAX_LENGTH 64
#define EDITOR_MODEL_PATH_MAX_LENGTH 256

typedef struct EditorViewport {
    float x;
    float y;
    float width;
    float height;

    int framebuffer_width;
    int framebuffer_height;

    bool hovered;
    bool focused;

    bool primary_clicked;
    bool secondary_pressed;
    float primary_click_u;
    float primary_click_v;

    unsigned int resolved_scene_texture;
} EditorViewport;

#define EDITOR_PROJECT_DESCRIPTOR_PATH_CAPACITY 1280
#define EDITOR_PROJECT_PARENT_PATH_CAPACITY 1024
#define EDITOR_PROJECT_NAME_CAPACITY 128
#define EDITOR_SCENE_PATH_CAPACITY 256

typedef struct EditorFrameResult {
    EditorViewport viewport;
    unsigned int selected_entity_id;
    bool selection_changed;
    bool save_scene;
    bool load_scene;
    bool request_scene_save_as;
    bool cancel_scene_save_as;
    bool scene_save_path_selected;
    char scene_save_path[EDITOR_SCENE_PATH_CAPACITY];
    EditorFileAction file_action;
    EditorUnsavedChoice unsaved_choice;
    bool cancel_file_change;
    bool scene_creation_requested;
    char new_scene_path[EDITOR_SCENE_PATH_CAPACITY];
    bool scene_open_path_selected;
    char scene_open_path[EDITOR_SCENE_PATH_CAPACITY];
    bool project_descriptor_selected;
    char project_descriptor_path[EDITOR_PROJECT_DESCRIPTOR_PATH_CAPACITY];
    bool project_creation_requested;
    char project_parent_directory[EDITOR_PROJECT_PARENT_PATH_CAPACITY];
    char new_project_name[EDITOR_PROJECT_NAME_CAPACITY];

    bool rename_selected_entity;
    char edited_name[EDITOR_ENTITY_NAME_MAX_LENGTH];

    bool register_project_asset;
    char asset_name_to_register[EDITOR_ENTITY_NAME_MAX_LENGTH];
    char asset_path_to_register[EDITOR_MODEL_PATH_MAX_LENGTH];

    bool create_empty_entity;
    bool create_renderable_entity;
    char model_path_to_create[EDITOR_MODEL_PATH_MAX_LENGTH];
    bool create_primitive_entity;
    bool create_programmable_plane;
    BuiltinPrimitiveType primitive_type_to_create;
    bool duplicate_selected_entity;
    bool delete_selected_entity;

    bool light_changed;
    float edited_light_ambient[3];
    float edited_light_diffuse[3];
    float edited_light_specular[3];
    float edited_light_direction[3];
    float edited_light_position[3];

    bool transform_changed;
    float edited_position[3];
    float edited_rotation[3];
    float edited_scale[3];

    bool start_simulation;
    bool pause_simulation;
    bool resume_simulation;
    bool stop_simulation;
} EditorFrameResult;

int editor_ui_init(struct GLFWwindow *window);
EditorFrameResult editor_ui_begin_frame(const EditorFrameData *frame);
void editor_ui_render(void);
void editor_ui_shutdown(void);

#ifdef __cplusplus
}
#endif

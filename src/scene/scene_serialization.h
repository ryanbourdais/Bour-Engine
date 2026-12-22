#pragma once

#include "scene.h"
#include "../ecs/components.h"
typedef enum SceneSaveResult {
    SCENE_SAVE_OK = 0,
    SCENE_SAVE_INVALID_ARGUMENT,
    SCENE_SAVE_FILE_OPEN_FAILED,
    SCENE_SAVE_WRITE_FAILED,
    SCENE_SAVE_REPLACE_FAILED
} SceneSaveResult;

typedef enum SceneLoadResult {
    SCENE_LOAD_OK = 0,
    SCENE_LOAD_INVALID_ARGUMENT,
    SCENE_LOAD_FILE_OPEN_FAILED,
    SCENE_LOAD_FILE_READ_FAILED,
    SCENE_LOAD_PARSE_FAILED,
    SCENE_LOAD_INVALID_VERSION,
    SCENE_LOAD_INVALID_SCENE
} SceneLoadResult;

#define SCENE_PARSED_NAME_MAX_LENGTH ENTITY_NAME_MAX_LENGTH
#define SCENE_PARSED_PATH_MAX_LENGTH SCENE_PATH_MAX_LENGTH
typedef struct ParsedEntityV0 {
    int id;
    bool has_name;
    char name[SCENE_PARSED_NAME_MAX_LENGTH];
    bool has_transform;
    TransformComponent transform;
    bool has_camera;
    CameraComponent camera;
    bool has_skybox;
    char skybox_faces[6][SCENE_PARSED_PATH_MAX_LENGTH];
    bool has_mesh_renderer;
    bool has_directional_light;
    DirectionalLightComponent directional_light;
    bool has_point_light;
    PointLightComponent point_light;
    bool has_spot_light;
    SpotLightComponent spot_light;
    MeshSourceType mesh_source_type;
    BuiltinPrimitiveType mesh_primitive_type;
    ProgrammableMeshType mesh_programmable_type;
    float mesh_programmable_plane_width;
    float mesh_programmable_plane_depth;
    char mesh_model_path[SCENE_PARSED_PATH_MAX_LENGTH];
} ParsedEntityV0;

typedef struct ParsedSceneV0 {
    int active_camera_entity;
    int active_skybox_entity;
    ParsedEntityV0 *entities;
    int entity_count;
} ParsedSceneV0;

typedef struct SceneParseSummary {
    int active_camera_entity;
    int active_skybox_entity;
    int *entity_ids;
    int entity_count;
} SceneParseSummary;

SceneSaveResult scene_save_to_file(const Scene *scene, const char *path);
SceneLoadResult scene_load_from_file(Scene *scene, const char *path);

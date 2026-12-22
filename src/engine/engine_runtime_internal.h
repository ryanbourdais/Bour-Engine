#pragma once

#include "engine_runtime.h"

#include "../renderer/camera.h"
#include "../renderer/renderer.h"
#include "../scene/scene.h"
#include "../project/project_assets.h"

struct EngineRuntime {
    Camera camera;
    Renderer *renderer;
    Scene scene;
    ProjectAssetCatalog project_assets;
    char current_scene_path[ENGINE_RUNTIME_SCENE_PATH_MAX_LENGTH];
    char project_root[ENGINE_RUNTIME_PROJECT_ROOT_MAX_LENGTH];
    char renderer_shader_directory[ENGINE_RUNTIME_RENDERER_SHADER_DIRECTORY_MAX_LENGTH];
    bool has_current_scene_path;
    bool entity_id_picking_enabled;
};

bool engine_runtime_initialize_project_assets(EngineRuntime *runtime);

EngineRuntimeCommandResult engine_runtime_register_project_asset(
    EngineRuntime *runtime,
    const char *display_name,
    const char *model_path
);

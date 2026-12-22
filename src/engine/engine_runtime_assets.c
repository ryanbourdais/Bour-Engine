#include "engine_runtime.h"

#include <stddef.h>
#include <string.h>
#include <stdio.h>

#include "../core/project_paths.h"
#include "../project/project_assets_serialization.h"
#include "engine_runtime_internal.h"

static const EngineRuntimeKnownAsset starter_assets[] = 
{
    {
      "Supply Crate",
      "assets/models/supply_crate/supply_crate.gltf",
    },
    {
      "Outpost Scene",
      "assets/models/outpost_kit/outpost_scene.gltf",
    },
    {
      "Outpost Canister",
      "assets/models/outpost_kit/canister.gltf",
    },
    {
      "Outpost Power Unit",
      "assets/models/outpost_kit/power_unit.gltf",
    },
    {
      "Outpost Storage Locker",
      "assets/models/outpost_kit/storage_locker.gltf",
    },
    {
      "Outpost Workbench",
      "assets/models/outpost_kit/workbench.gltf",
    },
};

bool engine_runtime_initialize_project_assets(EngineRuntime *runtime)
{
    if (runtime == NULL)
    {
   return false;
    }

    project_assets_init(&runtime->project_assets);

    char catalog_path[
        ENGINE_RUNTIME_PROJECT_ROOT_MAX_LENGTH +
        sizeof("project_assets.json")
    ];

    if (project_path_resolve(
            runtime->project_root, 
            "project_assets.json", 
            catalog_path, 
            sizeof(catalog_path)
        ) != PROJECT_PATH_OK)
    {
        fprintf(stderr, "Failed to resolve project asset catalog path\n");
        return false;
    }

    ProjectAssetsLoadResult result = project_assets_load_from_file(
        &runtime->project_assets, 
        catalog_path
    );

    if (result == PROJECT_ASSETS_LOAD_OK)
    {
        return true;
    }

    if (result != PROJECT_ASSETS_LOAD_FILE_NOT_FOUND)
    {
        fprintf(
            stderr,
            "Failed to load project asset catalog '%s' (result %d)\n",
            catalog_path,
            (int)result
        );
        return false;
    }

    size_t starter_count =
        sizeof(starter_assets) / sizeof(starter_assets[0]);

    for (size_t index = 0; index < starter_count; index++)
    {
        if (!project_assets_add(
                &runtime->project_assets,
                starter_assets[index].display_name,
                starter_assets[index].model_path
            ))
        {
            return false;
        }
    }

    return true;
}

EngineRuntimeCommandResult engine_runtime_register_project_asset(
    EngineRuntime *runtime,
    const char *display_name,
    const char *model_path
)
{
    if (runtime == NULL ||
        display_name == NULL ||
        display_name[0] == '\0' ||
        strlen(display_name) >= PROJECT_ASSET_NAME_MAX_LENGTH ||
        !project_assets_model_path_is_valid(model_path))
    {
        return ENGINE_RUNTIME_COMMAND_INVALID_ARGUMENT;
    }

    ProjectAssetCatalog candidate = runtime->project_assets;

    if (!project_assets_add(&candidate, display_name, model_path))
    {
        return ENGINE_RUNTIME_COMMAND_OPERATION_FAILED;
    }

    char resolved_model_path[
        ENGINE_RUNTIME_PROJECT_ROOT_MAX_LENGTH +
        PROJECT_ASSET_PATH_MAX_LENGTH
    ];

    if (project_path_resolve(
            runtime->project_root, 
            model_path, 
            resolved_model_path, 
            sizeof(resolved_model_path)
        ) != PROJECT_PATH_OK)
    {
        return ENGINE_RUNTIME_COMMAND_INVALID_ARGUMENT;
    }

    FILE *model_file = fopen(resolved_model_path, "rb");

    if (model_file == NULL)
    {
        fprintf(
            stderr, 
            "Cannot open model for registration: %s\n",
            resolved_model_path
        );
        return ENGINE_RUNTIME_COMMAND_OPERATION_FAILED;
    }

    if (fclose(model_file) != 0)
    {
        return ENGINE_RUNTIME_COMMAND_OPERATION_FAILED;
    }

    char catalog_path[
        ENGINE_RUNTIME_PROJECT_ROOT_MAX_LENGTH +
        sizeof("project_assets.json")
    ];

    if (project_path_resolve(
            runtime->project_root, 
            "project_assets.json", 
            catalog_path, 
            sizeof(catalog_path)
        ) != PROJECT_PATH_OK)
    {
        return ENGINE_RUNTIME_COMMAND_INVALID_ARGUMENT;
    }

    ProjectAssetsSaveResult result =
        project_assets_save_to_file(&candidate, catalog_path);

    if (result != PROJECT_ASSETS_SAVE_OK)
    {
        fprintf(stderr,
                "Failed to save project asset catalog '%s' (result %d)\n",
                catalog_path,
                (int)result
            );
        return ENGINE_RUNTIME_COMMAND_OPERATION_FAILED;
    }

    runtime->project_assets = candidate;
    return ENGINE_RUNTIME_COMMAND_OK;
}

size_t engine_runtime_get_known_asset_count(
    const EngineRuntime *runtime
)
{
    return runtime != NULL ? runtime->project_assets.count : 0;
}

bool engine_runtime_get_known_asset(
    const EngineRuntime *runtime,
    size_t index,
    EngineRuntimeKnownAsset *out_asset
)
{
    if (runtime == NULL ||
        out_asset == NULL ||
        index >= runtime->project_assets.count)
    {
        return false;
    }

    const ProjectAsset *asset = &runtime->project_assets.items[index];

    out_asset->display_name = asset->display_name;
    out_asset->model_path = asset->model_path;
    return true;
}

bool engine_runtime_is_known_asset_path(
    const EngineRuntime *runtime,
    const char *model_path
)
{
    return runtime != NULL &&
        project_assets_find(&runtime->project_assets, model_path) != NULL;
}

#pragma once

#include <stdbool.h>
#include <stddef.h>

#define PROJECT_ASSET_MAX_COUNT 64
#define PROJECT_ASSET_NAME_MAX_LENGTH 64
#define PROJECT_ASSET_PATH_MAX_LENGTH 256

typedef struct ProjectAsset {
    char display_name[PROJECT_ASSET_NAME_MAX_LENGTH];
    char model_path[PROJECT_ASSET_PATH_MAX_LENGTH];
} ProjectAsset;

typedef struct ProjectAssetCatalog {
    ProjectAsset items[PROJECT_ASSET_MAX_COUNT];
    size_t count;
} ProjectAssetCatalog;

void project_assets_init(ProjectAssetCatalog *catalog);

const ProjectAsset *project_assets_find(
    const ProjectAssetCatalog *catalog,
    const char *model_path
);

bool project_assets_add(
    ProjectAssetCatalog *catalog,
    const char *display_name,
    const char *model_path
);

bool project_assets_remove(
    ProjectAssetCatalog *catalog,
    const char *model_path
);

bool project_assets_model_path_is_valid(const char *model_path);

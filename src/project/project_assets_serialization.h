#pragma once

#include "project_assets.h"

typedef enum ProjectAssetsSaveResult {
    PROJECT_ASSETS_SAVE_OK = 0,
    PROJECT_ASSETS_SAVE_INVALID_ARGUMENT,
    PROJECT_ASSETS_SAVE_FILE_OPEN_FAILED,
    PROJECT_ASSETS_SAVE_WRITE_FAILED,
    PROJECT_ASSETS_SAVE_REPLACE_FAILED
} ProjectAssetsSaveResult;

typedef enum ProjectAssetsLoadResult {
    PROJECT_ASSETS_LOAD_OK = 0,
    PROJECT_ASSETS_LOAD_INVALID_ARGUMENT,
    PROJECT_ASSETS_LOAD_FILE_OPEN_FAILED,
    PROJECT_ASSETS_LOAD_FILE_READ_FAILED,
    PROJECT_ASSETS_LOAD_PARSE_FAILED,
    PROJECT_ASSETS_LOAD_INVALID_VERSION,
    PROJECT_ASSETS_LOAD_INVALID_CATALOG,
    PROJECT_ASSETS_LOAD_FILE_NOT_FOUND
} ProjectAssetsLoadResult;

ProjectAssetsSaveResult project_assets_save_to_file(
    const ProjectAssetCatalog *catalog,
    const char *path
);

ProjectAssetsLoadResult project_assets_load_from_file(
    ProjectAssetCatalog *catalog,
    const char *path
);

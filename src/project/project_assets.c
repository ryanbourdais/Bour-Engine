#include "project_assets.h"
#include "../core/project_paths.h"

#include <stdio.h>
#include <string.h>

void project_assets_init(ProjectAssetCatalog *catalog)
{
    if (catalog != NULL)
    {
        *catalog = (ProjectAssetCatalog){0};
    }
}

const ProjectAsset *project_assets_find(
    const ProjectAssetCatalog *catalog,
    const char *model_path
)
{
    if (catalog == NULL || model_path == NULL)
    {
        return NULL;
    }

    for (size_t index = 0; index < catalog->count; index++)
    {
        if (strcmp(catalog->items[index].model_path, model_path) == 0)
        {
            return &catalog->items[index];
        }
    }

    return NULL;
}

bool project_assets_add(
    ProjectAssetCatalog *catalog,
    const char *display_name,
    const char *model_path
)
{
    if (catalog == NULL ||
        display_name == NULL || display_name[0] == '\0' ||
        model_path == NULL || model_path[0] == '\0')
    {
        return false;
    }

    if (strlen(display_name) >= PROJECT_ASSET_NAME_MAX_LENGTH ||
        strlen(model_path) >= PROJECT_ASSET_PATH_MAX_LENGTH ||
        catalog->count >= PROJECT_ASSET_MAX_COUNT ||
        project_assets_find(catalog, model_path) != NULL)
    {
        return false;
    }

    ProjectAsset *asset = &catalog->items[catalog->count];

    snprintf(
        asset->display_name,
        sizeof(asset->display_name),
        "%s",
        display_name
    );

    snprintf(
        asset->model_path, 
        sizeof(asset->model_path),
        "%s",
        model_path
    );

    catalog->count++;
    return true;
}

bool project_assets_remove(
    ProjectAssetCatalog *catalog,
    const char *model_path
)
{
    if (catalog == NULL || model_path == NULL)
    {
        return false;
    }

    for (size_t index = 0; index < catalog->count; index++)
    {
        if (strcmp(catalog->items[index].model_path, model_path) != 0)
        {
            continue;
        }

        for (size_t next = index + 1; next < catalog->count; next++)
        {
            catalog->items[next - 1] = catalog->items[next];
        }

        catalog->count--;
        catalog->items[catalog->count] = (ProjectAsset){0};
        return true;
    }

    return false;
}

bool project_assets_model_path_is_valid(const char *model_path)
{
    if (model_path == NULL || model_path[0] == '\0')
    {
        return false;
    }

    const char prefix[] = "assets/models/";
    size_t length = strlen(model_path);
    char resolved_path[PROJECT_ASSET_PATH_MAX_LENGTH + 2];

    return length < PROJECT_ASSET_PATH_MAX_LENGTH &&
        strncmp(model_path, prefix, sizeof(prefix) - 1) == 0 &&
        length >= 5 &&
        strcmp(model_path + length - 5, ".gltf") == 0 &&
        project_path_resolve(
            ".", model_path, resolved_path, sizeof(resolved_path)
        ) == PROJECT_PATH_OK;
}

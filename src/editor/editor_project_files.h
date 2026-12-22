#pragma once

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define EDITOR_PROJECT_ROOT_CAPACITY 1024
#define EDITOR_PROJECT_SCENE_CAPACITY 256

typedef struct EditorProjectInfo {
    char project_root[EDITOR_PROJECT_ROOT_CAPACITY];
    char startup_scene[EDITOR_PROJECT_SCENE_CAPACITY];
} EditorProjectInfo;

bool editor_project_load_descriptor(
    const char *descriptor_path,
    EditorProjectInfo *out_project,
    char *out_error,
    size_t error_capacity
);

bool editor_project_create_from_template(
    const char *template_root,
    const char *destination_root,
    char *out_project_root,
    size_t project_root_capacity,
    char *out_error,
    size_t error_capacity
);

bool editor_project_create_scene_from_template(
    const char *template_scene_path,
    const char *project_root,
    const char *scene_reference,
    char *out_error,
    size_t error_capacity
);

#ifdef __cplusplus
}
#endif


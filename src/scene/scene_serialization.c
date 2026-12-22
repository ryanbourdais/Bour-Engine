#include "scene_serialization.h"
#include "scene.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <jsmn.h>
#include <math.h>

#define SCENE_SAVE_PATH_CAPACITY 2048

static bool write_indent(FILE *file, int indent)
{
    if (file == NULL || indent < 0)
    {
        return false;
    }

    for(int i = 0; i < indent; i++)
    {
        if (fprintf(file, "  ") < 0)
        {
            return false;
        }
    }
    return true;
}

static bool write_vec3(FILE *file, const vec3s *value)
{
    if (file == NULL || value == NULL)
    {
        return false;
    }

    return fprintf(file, "[%.3f, %.3f, %.3f]", value->x, value->y, value->z) >= 0;
}

static bool write_name_component(FILE *file, const NameComponent *name)
{
    if (file == NULL || name == NULL)
    {
        return false;
    }

    if (name->value[0] == '\0')
    {
        
        return false;
    }

    return fprintf(file, "\"name\": \"%s\"", name->value) >= 0;
}

static bool write_transform_component(FILE *file, const TransformComponent *transform)
{
    if (file == NULL || transform == NULL)
    {
        return false;
    }

    fprintf(file, "\"transform\": {\n");
        
    write_indent(file, 4);
    fprintf(file, "\"position\": ");
    write_vec3(file, &transform->position);
    fprintf(file, ",\n");

    write_indent(file, 4);
    fprintf(file, "\"rotation\": ");
    write_vec3(file, &transform->rotation);
    fprintf(file, ",\n");

    write_indent(file, 4);
    fprintf(file, "\"scale\": ");
    write_vec3(file, &transform->scale);
    fprintf(file, "\n");

    write_indent(file, 3);
    fprintf(file, "}");

    return true;
}


static const char *builtin_primitive_type_name(
        BuiltinPrimitiveType primitive_type)
{
    switch (primitive_type) 
    {
        case BUILTIN_PRIMITIVE_CUBE:
            return "cube";

        case BUILTIN_PRIMITIVE_PLANE:
            return "plane";

        case BUILTIN_PRIMITIVE_QUAD:
            return "quad";

        case BUILTIN_PRIMITIVE_UV_SPHERE:
            return "uv_sphere";

        case BUILTIN_PRIMITIVE_CYLINDER:
            return "cylinder";

        default:
            return NULL;
    }
}

static bool write_mesh_renderer_component(
    FILE *file,
    const Scene *scene,
    const MeshRendererComponent *mesh_renderer
)
{
    if (file == NULL || scene == NULL || mesh_renderer == NULL)
    {
        return false;
    }

    switch (mesh_renderer->source_type)
    {
        case MESH_SOURCE_ASSET:
            if (mesh_renderer->model_path == NULL)
            {
                return false;
            }
            
            fprintf(file, "\"mesh_renderer\": {\n");
                
            write_indent(file, 4);
            fprintf(file, "\"source_type\": ");
            fprintf(file, "\"asset\"");
            fprintf(file, ",\n");

            write_indent(file, 4);
            fprintf(file, "\"model_path\": ");
            fprintf(file, "\"%s\"", mesh_renderer->model_path);
            fprintf(file, ",\n");

            write_indent(file, 4);
            fprintf(file, "\"material\": ");
            fprintf(file, "null");
            fprintf(file, ",\n");

            write_indent(file, 4);
            fprintf(file, "\"lod\": ");
            fprintf(file, "null\n");

            write_indent(file, 3);
            fprintf(file, "}");

            return true;
        case MESH_SOURCE_PRIMITIVE:
        {
            const char *primitive_name = builtin_primitive_type_name(
                mesh_renderer->primitive_type
            );

            if (primitive_name == NULL)
            {
                return false;
            }

            fprintf(file, "\"mesh_renderer\": {\n");

            write_indent(file, 4);
            fprintf(file, "\"source_type\": \"primitive\",\n");

            write_indent(file, 4);
            fprintf(
                file, 
                "\"primitive_type\": \"%s\",\n",
                primitive_name
            );

            write_indent(file, 4);
            fprintf(file, "\"material\": null,\n");

            write_indent(file, 4);
            fprintf(file, "\"lod\": null\n");

            write_indent(file, 3);
            fprintf(file, "}");

            return true;
        }
        
        case MESH_SOURCE_PROGRAMMABLE:
        {   
            const ProgrammableMesh *mesh =
                programmable_mesh_collection_get_const(
                    &scene->programmable_meshes, 
                    mesh_renderer->programmable_mesh_id
                );

            if (mesh == NULL ||
                mesh->type != PROGRAMMABLE_MESH_TYPE_PLANE ||
                mesh->plane_width <= 0.0f ||
                mesh->plane_depth <= 0.0f)
            {
                return false;
            }

            fprintf(file, "\"mesh_renderer\": {\n");

            write_indent(file, 4);
            fprintf(file, "\"source_type\": \"programmable\",\n");

            write_indent(file, 4);
            fprintf(file, "\"programmable_type\": \"plane\",\n");

            write_indent(file, 4);
            fprintf(file, "\"width\": %.3f,\n", mesh->plane_width);

            write_indent(file, 4);
            fprintf(file, "\"depth\": %.3f,\n", mesh->plane_depth);

            write_indent(file, 4);
            fprintf(file, "\"material\": null,\n");

            write_indent(file, 4);
            fprintf(file, "\"lod\": null\n");

            write_indent(file, 3);
            fprintf(file, "}");
            
            return true;
        }

        default:
            fprintf(stderr, "Invalid mesh source type\n");
            return false;
    }
}

static bool write_camera_component(FILE *file, const CameraComponent *camera)
{
    if (file == NULL || camera == NULL)
    {
        return false;
    }

    fprintf(file, "\"camera\": {\n");
        
    write_indent(file, 4);
    fprintf(file, "\"fov\": ");
    fprintf(file, "%.3f", camera->fov);
    fprintf(file, ",\n");

    write_indent(file, 4);
    fprintf(file, "\"near_clip\": ");
    fprintf(file, "%.3f", camera->near_clip);
    fprintf(file, ",\n");

    write_indent(file, 4);
    fprintf(file, "\"far_clip\": ");
    fprintf(file, "%.3f", camera->far_clip);
    fprintf(file, "\n");

    write_indent(file, 3);
    fprintf(file, "}");

    return true;
}

static bool write_skybox_component(FILE *file, const SkyboxComponent *skybox)
{
    if (file == NULL || skybox == NULL)
    {
        return false;
    }

    fprintf(file, "\"skybox\": {\n");
        
    write_indent(file, 4);
    fprintf(file, "\"faces\": [\n");
    
    for (size_t i = 0; i < 6; i++)
    {
        write_indent(file, 5);
        fprintf(file, "\"%s\"", skybox->faces[i]);

        if (i + 1 < 6)
        {
            fprintf(file, ",");
        }

        fprintf(file, "\n");
    }

    write_indent(file, 4);
    fprintf(file, "]\n");

    write_indent(file, 3);
    fprintf(file, "}");

    return true;
}

static bool write_light_color_fields(FILE *file, const LightColor *color)
{
    if (file == NULL || color == NULL)
    {
        return false;
    }

    write_indent(file, 4);
    fprintf(file, "\"ambient\": ");
    write_vec3(file, &color->ambient);
    fprintf(file, ",\n");
    write_indent(file, 4);
    fprintf(file, "\"diffuse\": ");
    write_vec3(file, &color->diffuse);
    fprintf(file, ",\n");
    write_indent(file, 4);
    fprintf(file, "\"specular\": ");
    write_vec3(file, &color->specular);
    
    return true;
}

static bool write_directional_light_component(FILE *file, const DirectionalLightComponent *directional_light)
{
    if (file == NULL || directional_light == NULL)
    {
        return false;
    }

    fprintf(file, "\"directional_light\": {\n");
        
    write_indent(file, 4);
    fprintf(file, "\"direction\": ");
    write_vec3(file, &directional_light->light.direction);
    fprintf(file, ",\n");
    write_light_color_fields(file, &directional_light->light.color);
    fprintf(file, "\n");
    write_indent(file, 3);
    fprintf(file, "}");

    return true;
}

static bool write_point_light_component(FILE *file, const PointLightComponent *point_light)
{
    if (file == NULL || point_light == NULL)
    {
        return false;
    }

    fprintf(file, "\"point_light\": {\n");
        
    write_indent(file, 4);
    fprintf(file, "\"position\": ");
    write_vec3(file, &point_light->light.position);
    fprintf(file, ",\n");
    write_light_color_fields(file, &point_light->light.color);
    fprintf(file, ",\n");
    write_indent(file, 4);
    fprintf(file, "\"constant\": ");
    fprintf(file, "%.3f,\n", point_light->light.constant);
    write_indent(file, 4);
    fprintf(file, "\"linear\": ");
    fprintf(file, "%.3f,\n", point_light->light.linear);
    write_indent(file, 4);
    fprintf(file, "\"quadratic\": ");
    fprintf(file, "%.3f,\n", point_light->light.quadratic);
    write_indent(file, 4);
    fprintf(file, "\"has_visual\": ");
    fprintf(file, "%s\n", point_light->light.has_visual ? "true" : "false");
    write_indent(file, 3);
    fprintf(file, "}");

    return true;
}

static bool write_spot_light_component(FILE *file, const SpotLightComponent *spot_light)
{
    if (file == NULL || spot_light == NULL)
    {
        return false;
    }

    fprintf(file, "\"spot_light\": {\n");
        
    write_indent(file, 4);
    fprintf(file, "\"position\": ");
    write_vec3(file, &spot_light->light.position);
    fprintf(file, ",\n");
    write_indent(file, 4);
    fprintf(file, "\"direction\": ");
    write_vec3(file, &spot_light->light.direction);
    fprintf(file, ",\n");
    write_light_color_fields(file, &spot_light->light.color);
    fprintf(file, ",\n");
    write_indent(file, 4);
    fprintf(file, "\"constant\": ");
    fprintf(file, "%.3f,\n", spot_light->light.constant);
    write_indent(file, 4);
    fprintf(file, "\"linear\": ");
    fprintf(file, "%.3f,\n", spot_light->light.linear);
    write_indent(file, 4);
    fprintf(file, "\"quadratic\": ");
    fprintf(file, "%.3f,\n", spot_light->light.quadratic);
    write_indent(file, 4);
    fprintf(file, "\"inner_cutoff_degrees\": ");
    fprintf(file, "%.3f,\n", spot_light->light.inner_cutoff_degrees);
    write_indent(file, 4);
    fprintf(file, "\"outer_cutoff_degrees\": ");
    fprintf(file, "%.3f\n", spot_light->light.outer_cutoff_degrees);
    write_indent(file, 3);
    fprintf(file, "}");

    return true;
}


static bool write_entity(FILE *file, const Scene *scene, EntityId entity)
{
    if (file == NULL || scene == NULL || entity == INVALID_ENTITY_ID)
    {
        return false;
    }

    const NameComponent *name =
        component_storage_get_const(&scene->names, entity);

    const TransformComponent *transform =
        component_storage_get_const(&scene->transforms, entity);

    const MeshRendererComponent *mesh_renderer =
        component_storage_get_const(&scene->mesh_renderers, entity);

    const SkyboxComponent *skybox =
        component_storage_get_const(&scene->skyboxes, entity);

    const CameraComponent *camera =
        component_storage_get_const(&scene->cameras, entity);

    const DirectionalLightComponent *directional_light =
        component_storage_get_const(&scene->directional_lights, entity);
    
    const PointLightComponent *point_light =
        component_storage_get_const(&scene->point_lights, entity);

    const SpotLightComponent *spot_light =
        component_storage_get_const(&scene->spot_lights, entity);

    if (!write_indent(file, 2))
    {
        return false;
    }

    if (fprintf(file, "{\n") < 0)
    {
        return false;
    }

    if (!write_indent(file, 3))
    {
        return false;
    }

    if (fprintf(file, "\"id\": %u", entity) < 0)
    {
        return false;
    }

    if (name != NULL && name->value[0] != '\0')
    {
        if (fprintf(file, ",\n") < 0)
        {
            return false;
        }

        if (!write_indent(file, 3))
        {
            return false;
        }

        if (!write_name_component(file, name))
        {
            return false;
        }
    }

    if (transform != NULL)
    {
        if (fprintf(file, ",\n") < 0)
        {
            return false;
        }
        if (!write_indent(file, 3))
        {
            return false;
        }
        if (!write_transform_component(file, transform))
        {
            return false;
        }
    }

    if (mesh_renderer != NULL)
    {
        if (fprintf(file, ",\n") < 0)
        {
            return false;
        }
        if (!write_indent(file, 3))
        {
            return false;
        }
        if (!write_mesh_renderer_component(file, scene, mesh_renderer))
        {
            return false;
        }
    }

    if (skybox != NULL)
    {
        if (fprintf(file, ",\n") < 0)
        {
            return false;
        }
        if (!write_indent(file, 3))
        {
            return false;
        }
        if (!write_skybox_component(file, skybox))
        {
            return false;
        }
    }

    if (camera != NULL)
    {
        if (fprintf(file, ",\n") < 0)
        {
            return false;
        }
        if (!write_indent(file, 3))
        {
            return false;
        }
        if (!write_camera_component(file, camera))
        {
            return false;
        }
    }

    if (directional_light != NULL)
    {
        if (fprintf(file, ",\n") < 0)
        {
            return false;
        }
        if (!write_indent(file, 3))
        {
            return false;
        }
        if (!write_directional_light_component(file, directional_light))
        {
            return false;
        }
    }
    if (point_light != NULL)
    {
        if (fprintf(file, ",\n") < 0)
        {
            return false;
        }
        if (!write_indent(file, 3))
        {
            return false;
        }
        if (!write_point_light_component(file, point_light))
        {
            return false;
        }
    }
    if (spot_light != NULL)
    {
        if (fprintf(file, ",\n") < 0)
        {
            return false;
        }
        if (!write_indent(file, 3))
        {
            return false;
        }
        if (!write_spot_light_component(file, spot_light))
        {
            return false;
        }
    }

    if (fprintf(file, "\n") < 0)
    {
        return false;
    }
    if (!write_indent(file, 2))
    {
        return false;
    }

    return fprintf(file, "}") >= 0;
}

static bool write_scene_json(FILE *file, const Scene *scene)
{
    if (fprintf(file,
        "{\n"
        "  \"version\": 0,\n"
        "  \"active_camera\": {\n"
        "    \"entity\": %u\n"
        "  },\n"
        "  \"active_skybox\": {\n"
        "    \"entity\": %u\n"
        "  },\n"
        "  \"entities\": [\n",
        scene->active_camera,
        scene->active_skybox
    ) < 0)
    {
        return false;
    }

    for (size_t i = 0; i < scene->entities.count; i++)
    {
        EntityId entity = scene->entities.entities[i];

        if (!write_entity(file, scene, entity))
        {
            return false;
        }

        if (i + 1 < scene->entities.count)
        {
            if (fprintf(file, ",") < 0)
            {
                return false;
            }
        }

        if (fprintf(file, "\n") < 0)
        {
            return false;
        }
    }

    if (fprintf(file,
        "  ]\n"
        "}\n"
    ) < 0)
    {
        return false;
    }

    return true;
}

SceneSaveResult scene_save_to_file(const Scene *scene, const char *path)
{
    if (scene == NULL || path == NULL || path[0] == '\0')
    {
        return SCENE_SAVE_INVALID_ARGUMENT;
    }

    char temporary_path[SCENE_SAVE_PATH_CAPACITY];

    int path_length = snprintf(
        temporary_path, 
        sizeof(temporary_path), 
        "%s.tmp",
        path
    );

    if (path_length < 0 ||
        (size_t)path_length >= sizeof(temporary_path))
    {
        return SCENE_SAVE_INVALID_ARGUMENT;
    }

    FILE *file = fopen(temporary_path, "wx");

    if (file == NULL)
    {
        return SCENE_SAVE_FILE_OPEN_FAILED;
    }

    bool written = write_scene_json(file, scene);

    if (ferror(file))
    {
        written = false;
    }

    if (fclose(file) != 0)
    {
        written = false;
    }

    if (!written)
    {
        remove(temporary_path);
        return SCENE_SAVE_WRITE_FAILED;
    }

    if (rename(temporary_path, path) != 0)
    {
        remove(temporary_path);
        return SCENE_SAVE_REPLACE_FAILED;
    }

    return SCENE_SAVE_OK;
}

static bool json_token_equals(const char *json, const jsmntok_t *token, const char *value)
{
    if (json == NULL || token == NULL || value == NULL)
    {
        return false;
    }

    if (token->type != JSMN_STRING)
    {
        return false;
    }

    size_t value_length = strlen(value);
    size_t token_length = (size_t)(token->end - token->start);

    return token_length == value_length &&
        strncmp(json + token->start, value, value_length) == 0;
}

static bool parse_builtin_primitive_type(
    const char *json,
    const jsmntok_t *token,
    BuiltinPrimitiveType *out_primitive_type )
{
    if (json == NULL || token == NULL || out_primitive_type == NULL)
    {
        return false;
    }

    if (json_token_equals(json, token, "cube"))
    {
        *out_primitive_type = BUILTIN_PRIMITIVE_CUBE;
    }
    else if (json_token_equals(json, token, "plane"))
    {
        *out_primitive_type = BUILTIN_PRIMITIVE_PLANE;
    }
    else if (json_token_equals(json, token, "quad"))
    {
        *out_primitive_type = BUILTIN_PRIMITIVE_QUAD;
    }
    else if (json_token_equals(json, token, "uv_sphere"))
    {
        *out_primitive_type = BUILTIN_PRIMITIVE_UV_SPHERE;
    }
    else if (json_token_equals(json, token, "cylinder"))
    {
        *out_primitive_type = BUILTIN_PRIMITIVE_CYLINDER;
    }
    else {
        return false;
    }

    return true;
}

static int json_skip_token(const jsmntok_t *tokens, int index)
{
    int next = index + 1;

    if (tokens[index].type == JSMN_OBJECT)
    {
        for (int i = 0; i < tokens[index].size * 2; i++)
        {
            next = json_skip_token(tokens, next);
        }
    }
    else if (tokens[index].type == JSMN_ARRAY)
    {
        for (int i = 0; i < tokens[index].size; i++)
        {
            next = json_skip_token(tokens, next);
        }
    }

    return next;
}

static bool json_token_to_int(const char *json, const jsmntok_t *token, int *out_value)
{
    if (json == NULL || token == NULL || out_value == NULL)
    {
        return false;
    }

    if (token->type != JSMN_PRIMITIVE)
    {
        return false;
    }

    char buffer[32];
    size_t length = (size_t)(token->end - token->start);
    if (length == 0 || length >= sizeof(buffer))
    {
        return false;
    }
    
    memcpy(buffer, json + token->start, length);
    buffer[length] = '\0';

    char *end = NULL;
    long value = strtol(buffer, &end, 10);
    if (end == buffer || *end != '\0')
    {
        return false;
    }

    *out_value = (int)value;
    return true;
}

static bool json_token_to_bool(const char *json, const jsmntok_t *token, bool *out_value)
{
    if (json == NULL || token == NULL || out_value == NULL)
    {
        return false;
    }

    if (token->type != JSMN_PRIMITIVE)
    {
        return false;
    }

    size_t length = (size_t)(token->end - token->start);

    if (length == 4 && strncmp(json + token->start, "true", 4) == 0)
    {
        *out_value = true;
        return true;
    }
    if (length == 5 && strncmp(json + token->start, "false", 5) == 0)
    {
        *out_value = false;
        return true;
    }

    return false;
}

static bool json_object_find_field(const char *json, const jsmntok_t *tokens, int object_index, const char *field_name, int *out_value_index)
{
    if (json == NULL || tokens == NULL || field_name == NULL || out_value_index == NULL)
    {
        return false;
    }

    if (tokens[object_index].type != JSMN_OBJECT)
    {
        return false;
    }

    int index = object_index + 1;

    for (int pair = 0; pair < tokens[object_index].size; pair++)
    {
        const jsmntok_t *key = &tokens[index];

        if (json_token_equals(json, key, field_name))
        {
            *out_value_index = index + 1;
            return true;
        }
 
        index = json_skip_token(tokens, index + 1);
    }

    return false;
}

static bool json_object_get_int_field(const char *json, const jsmntok_t *tokens, int object_index, const char *field_name, int *out_value)
{
    if (json == NULL || tokens == NULL || field_name == NULL || out_value == NULL)
    {
        return false;
    }

    const jsmntok_t *object = &tokens[object_index];

    if (object->type != JSMN_OBJECT)
    {
        return false;
    }

    int index = object_index + 1;

    for (int pair = 0; pair < object->size; pair++)
    {
        const jsmntok_t *key = &tokens[index];
        const jsmntok_t *value = &tokens[index + 1];

        if (json_token_equals(json, key, field_name))
        {
            return json_token_to_int(json, value, out_value);
        }

        index = json_skip_token(tokens, index + 1);
    }

    return false;

}

static bool json_object_get_positive_int_field(const char *json, const jsmntok_t *tokens, int object_index, const char *field_name, int *out_value)
{
    if (!json_object_get_int_field(json, tokens, object_index, field_name, out_value))
    {
        return false;
    }

    return *out_value > 0;
}


static void scene_parse_summary_init(SceneParseSummary *summary)
{
    summary->active_camera_entity = 0;
    summary->active_skybox_entity = 0;
    summary->entity_ids = NULL;
    summary->entity_count = 0;    
}

static void scene_parse_summary_shutdown(SceneParseSummary *summary)
{
    free(summary->entity_ids);
    summary->entity_ids = NULL;
    summary->entity_count = 0;   
    summary->active_camera_entity = 0;
    summary->active_skybox_entity = 0;
}

static bool scene_parse_summary_has_entity(const SceneParseSummary *summary, int entity_id)
{
    for (int i = 0; i < summary->entity_count; i++)
    {
        if (summary->entity_ids[i] == entity_id)
        {
        return true;
        }
    }

    return false;
}

static void parsed_scene_v0_init(ParsedSceneV0 *scene)
{
    scene->active_camera_entity = 0;
    scene->active_skybox_entity = 0;
    scene->entities = NULL;
    scene->entity_count = 0;
}

static void parsed_scene_v0_shutdown(ParsedSceneV0 *scene)
{
    free(scene->entities);
    scene->entities = NULL;
    scene->entity_count = 0;
    scene->active_camera_entity = 0;
    scene->active_skybox_entity = 0;
}

static bool json_token_copy_string(const char *json, const jsmntok_t *token, char *out_buffer, size_t out_buffer_size)
{
    if (json == NULL || token == NULL || out_buffer == NULL || out_buffer_size == 0)
    {
        return false;
    }

    if (token->type != JSMN_STRING)
    {
        return false;
    }

    size_t length = (size_t)(token->end - token->start);
    if (length >= out_buffer_size)
    {
        return false;
    }

    memcpy(out_buffer, json + token->start, length);
    out_buffer[length] = '\0';
    
    return true;
}

static bool json_token_to_float(const char *json, const jsmntok_t *token, float *out_value)
{
    if (json == NULL || token == NULL || out_value == NULL)
    {
        return false;
    }

    if (token->type != JSMN_PRIMITIVE)
    {
        return false;
    }

    char buffer[32];
    size_t length = (size_t)(token->end - token->start);
    if (length == 0 || length >= sizeof(buffer))
    {
        return false;
    }
    
    memcpy(buffer, json + token->start, length);
    buffer[length] = '\0';

    char *end = NULL;
    float value = strtof(buffer, &end);
    if (end == buffer || *end != '\0')
    {
        return false;
    }

    *out_value = value;
    return true;
}

static bool json_array_to_vec3(const char *json, const jsmntok_t *tokens, int array_index, vec3s *out_value)
{
    if (json == NULL || tokens == NULL || out_value == NULL)
    {
        return false;
    }

    const jsmntok_t *array = &tokens[array_index];

    if (array->type != JSMN_ARRAY || array->size != 3)
    {
        return false;
    }

    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;

    if (!json_token_to_float(json, &tokens[array_index + 1], &x))
    {
        return false;
    }

    if (!json_token_to_float(json, &tokens[array_index + 2], &y))
    {
        return false;
    }
    if (!json_token_to_float(json, &tokens[array_index + 3], &z))
    {
        return false;
    }

    *out_value = (vec3s){{ x, y, z}};
    return true;
}

static SceneLoadResult parse_transform_component_v0(const char *json, const jsmntok_t *tokens, int transform_index, TransformComponent *out_transform)
{
    if (json == NULL || tokens == NULL || out_transform == NULL)
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (tokens[transform_index].type != JSMN_OBJECT)
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    int position_index = -1;
    int rotation_index = -1;
    int scale_index = -1;

    if (!json_object_find_field(json, tokens, transform_index, "position", &position_index))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }
    if (!json_object_find_field(json, tokens, transform_index, "rotation", &rotation_index))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }
    if (!json_object_find_field(json, tokens, transform_index, "scale", &scale_index))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }
    if (!json_array_to_vec3(json, tokens, position_index, &out_transform->position))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }
    if (!json_array_to_vec3(json, tokens, rotation_index, &out_transform->rotation))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }
    if (!json_array_to_vec3(json, tokens, scale_index, &out_transform->scale))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    return SCENE_LOAD_OK;
}

static SceneLoadResult parse_camera_component_v0(const char *json, const jsmntok_t *tokens, int camera_index, CameraComponent *out_camera)
{
    if (json == NULL || tokens == NULL || out_camera == NULL)
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (tokens[camera_index].type != JSMN_OBJECT)
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    int fov_index = -1;
    int far_clip_index = -1;
    int near_clip_index = -1;

    if (!json_object_find_field(json, tokens, camera_index, "fov", &fov_index))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }
    if (!json_object_find_field(json, tokens, camera_index, "far_clip", &far_clip_index))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }
    if (!json_object_find_field(json, tokens, camera_index, "near_clip", &near_clip_index))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }
    if (!json_token_to_float(json, &tokens[fov_index], &out_camera->fov))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }
    if (!json_token_to_float(json, &tokens[far_clip_index], &out_camera->far_clip))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }
    if (!json_token_to_float(json, &tokens[near_clip_index], &out_camera->near_clip))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    return SCENE_LOAD_OK;
}

static bool parsed_scene_entity_has_camera(const ParsedSceneV0 *scene, int entity_id)
{
    if (scene == NULL)
    {
        return false;
    }

    for (int i = 0; i < scene->entity_count; i++)
  {
        if (scene->entities[i].id == entity_id)
        {
            return scene->entities[i].has_camera;
        }
    }

    return false;
}

static bool parsed_scene_entity_has_skybox(const ParsedSceneV0 *scene, int entity_id)
{
    if (scene == NULL)
    {
        return false;
    }

    for (int i = 0; i < scene->entity_count; i++)
    {
        if (scene->entities[i].id == entity_id)
        {
            return scene->entities[i].has_skybox;
        }
    }

    return false;
}

static SceneLoadResult parse_skybox_component_v0(const char *json, const jsmntok_t *tokens, int skybox_index, char out_faces[6][SCENE_PARSED_PATH_MAX_LENGTH])
{
    if (json == NULL || tokens == NULL || out_faces == NULL)
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (tokens[skybox_index].type != JSMN_OBJECT)
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    int faces_index = -1;
    if (!json_object_find_field(json, tokens, skybox_index, "faces", &faces_index))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    const jsmntok_t *faces = &tokens[faces_index];

    if (faces->type != JSMN_ARRAY || faces->size != 6)
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    int face_token_index = faces_index + 1;

    for (int i = 0; i < 6; i++)
    {
        if (!json_token_copy_string(json, &tokens[face_token_index], out_faces[i], SCENE_PARSED_PATH_MAX_LENGTH))
        {
            return SCENE_LOAD_INVALID_SCENE;
        }

        face_token_index = json_skip_token(tokens, face_token_index);
    }

    return SCENE_LOAD_OK;
}

static SceneLoadResult parse_mesh_renderer_component_v0(
    const char *json,
    const jsmntok_t *tokens, 
    int mesh_renderer_index, 
    ParsedEntityV0 *out_entity
)
{
   if (json == NULL || tokens == NULL || out_entity == NULL)
   {
       return SCENE_LOAD_INVALID_SCENE;
   }
   if (tokens[mesh_renderer_index].type != JSMN_OBJECT)
   {
       return SCENE_LOAD_INVALID_SCENE;
   }

    int source_type_index = -1;
    if (!json_object_find_field(
            json, 
            tokens, 
            mesh_renderer_index, 
            "source_type", 
            &source_type_index))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (tokens[source_type_index].type != JSMN_STRING)
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (json_token_equals(json, &tokens[source_type_index], "asset"))
    {
        int model_path_index = -1;
        if (!json_object_find_field(
                json,
                tokens,
                mesh_renderer_index,
                "model_path",
                &model_path_index))
        {
            return SCENE_LOAD_INVALID_SCENE;
        }

        if (!json_token_copy_string(
                json, 
                &tokens[model_path_index], 
                out_entity->mesh_model_path, 
                SCENE_PARSED_PATH_MAX_LENGTH))
        {
            return SCENE_LOAD_INVALID_SCENE;
        }
        
        out_entity->mesh_source_type = MESH_SOURCE_ASSET;
        return SCENE_LOAD_OK;
    }

    if (json_token_equals(json, &tokens[source_type_index], "primitive"))
    {
        int primitive_type_index = -1;
        if (!json_object_find_field(
                json, 
                tokens, 
                mesh_renderer_index, 
                "primitive_type", 
                &primitive_type_index))
        {
            return SCENE_LOAD_INVALID_SCENE;
        }

        if (tokens[primitive_type_index].type != JSMN_STRING)
        {
            return SCENE_LOAD_INVALID_SCENE;
        }

        if (!parse_builtin_primitive_type(
                json, 
                &tokens[primitive_type_index], 
                &out_entity->mesh_primitive_type))
        {
            return SCENE_LOAD_INVALID_SCENE;
        }

        out_entity->mesh_source_type = MESH_SOURCE_PRIMITIVE;
        return SCENE_LOAD_OK;
    }

    if (json_token_equals(json, &tokens[source_type_index], "programmable"))
    {
        int programmable_type_index = -1;
        int width_index = -1;
        int depth_index = -1;

        if (!json_object_find_field(
                json, 
                tokens, 
                mesh_renderer_index, 
                "programmable_type", 
                &programmable_type_index
            ) ||
            !json_object_find_field(
                json,
                tokens,
                mesh_renderer_index,
                "width",
                &width_index
            ) ||
            !json_object_find_field(
                json, 
                tokens, 
                mesh_renderer_index, 
                "depth", 
                &depth_index
            ))
        {
            return SCENE_LOAD_INVALID_SCENE;
        }

        if (!json_token_equals(
                json, 
                &tokens[programmable_type_index], 
                "plane"
            ) ||
            !json_token_to_float(
                json,
                &tokens[width_index],
                &out_entity->mesh_programmable_plane_width
            ) ||
            !json_token_to_float(
                json, 
                &tokens[depth_index], 
                &out_entity->mesh_programmable_plane_depth
            ) ||
           !isfinite(out_entity->mesh_programmable_plane_width) ||
           !isfinite(out_entity->mesh_programmable_plane_depth) ||
           out_entity->mesh_programmable_plane_width <= 0.0f ||
           out_entity->mesh_programmable_plane_depth <= 0.0f)
        {
            return SCENE_LOAD_INVALID_SCENE;
        }

        out_entity->mesh_source_type = MESH_SOURCE_PROGRAMMABLE;
        out_entity->mesh_programmable_type =
            PROGRAMMABLE_MESH_TYPE_PLANE;

        return SCENE_LOAD_OK;
    }
   return SCENE_LOAD_INVALID_SCENE;
}

static SceneLoadResult parse_light_color_fields_v0(
    const char *json, 
    const jsmntok_t *tokens, 
    int light_index, 
    LightColor *out_color
)
{
    if (json == NULL || tokens == NULL || out_color == NULL)
    {
       return SCENE_LOAD_INVALID_SCENE;
    }
    if (tokens[light_index].type != JSMN_OBJECT)
    {
        return SCENE_LOAD_INVALID_SCENE;
    }
    
    int ambient_index = -1;
    int diffuse_index = -1;
    int specular_index = -1;

    if (!json_object_find_field(json, tokens, light_index, "ambient", &ambient_index))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (!json_object_find_field(json, tokens, light_index, "diffuse", &diffuse_index))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (!json_object_find_field(json, tokens, light_index, "specular", &specular_index))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (!json_array_to_vec3(json, tokens, ambient_index, &out_color->ambient))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (!json_array_to_vec3(json, tokens, diffuse_index, &out_color->diffuse))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (!json_array_to_vec3(json, tokens, specular_index, &out_color->specular))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    return SCENE_LOAD_OK;
            
}

static SceneLoadResult parse_directional_light_component_v0(
    const char *json,
    const jsmntok_t *tokens,
    int light_index,
    DirectionalLightComponent *out_light
)
{
   if (json == NULL || tokens == NULL || out_light == NULL)
   {
       return SCENE_LOAD_INVALID_SCENE;
   }

   if (tokens[light_index].type != JSMN_OBJECT)
   {
       return SCENE_LOAD_INVALID_SCENE;
   }

   int direction_index = -1;
   
   if (!json_object_find_field(json, tokens, light_index, "direction", &direction_index))
   {
       return SCENE_LOAD_INVALID_SCENE;
   }

   if (!json_array_to_vec3(json, tokens, direction_index, &out_light->light.direction))
   {
       return SCENE_LOAD_INVALID_SCENE;
   }

   return parse_light_color_fields_v0(json, tokens, light_index, &out_light->light.color);
}

static SceneLoadResult parse_point_light_component_v0(
    const char *json,
    const jsmntok_t *tokens,
    int light_index,
    PointLightComponent *out_light
)
{
    if (json == NULL || tokens == NULL || out_light == NULL)
    {
       return SCENE_LOAD_INVALID_SCENE;
    }
    
    if (tokens[light_index].type != JSMN_OBJECT)
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    int position_index = -1;
    int constant_index = -1;
    int linear_index = -1;
    int quadratic_index = -1;
    int has_visual_index = -1;

    if (!json_object_find_field(json, tokens, light_index, "position", &position_index))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (!json_object_find_field(json, tokens, light_index, "constant", &constant_index))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (!json_object_find_field(json, tokens, light_index, "linear", &linear_index))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (!json_object_find_field(json, tokens, light_index, "quadratic", &quadratic_index))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (!json_object_find_field(json, tokens, light_index, "has_visual", &has_visual_index))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (!json_array_to_vec3(json, tokens, position_index, &out_light->light.position))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (parse_light_color_fields_v0(json, tokens, light_index, &out_light->light.color) != SCENE_LOAD_OK)
    {
        return SCENE_LOAD_INVALID_SCENE;
}

    if (!json_token_to_float(json, &tokens[constant_index], &out_light->light.constant))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (!json_token_to_float(json, &tokens[linear_index], &out_light->light.linear))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (!json_token_to_float(json, &tokens[quadratic_index], &out_light->light.quadratic))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (!json_token_to_bool(json, &tokens[has_visual_index], &out_light->light.has_visual))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    return SCENE_LOAD_OK;
}

static SceneLoadResult parse_spot_light_component_v0(
    const char *json, 
    const jsmntok_t *tokens, 
    int light_index, 
    SpotLightComponent *out_light
)
{
    if (json == NULL || tokens == NULL || out_light == NULL)
    {
       return SCENE_LOAD_INVALID_SCENE;
    }
    
    if (tokens[light_index].type != JSMN_OBJECT)
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    int position_index = -1;
    int direction_index = -1;
    int constant_index = -1;
    int linear_index = -1;
    int quadratic_index = -1;
    int inner_cutoff_index = -1;
    int outer_cutoff_index = -1;

    if (!json_object_find_field(json, tokens, light_index, "position", &position_index))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (!json_object_find_field(json, tokens, light_index, "direction", &direction_index))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (!json_object_find_field(json, tokens, light_index, "constant", &constant_index))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (!json_object_find_field(json, tokens, light_index, "linear", &linear_index))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (!json_object_find_field(json, tokens, light_index, "quadratic", &quadratic_index))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (!json_object_find_field(json, tokens, light_index, "inner_cutoff_degrees", &inner_cutoff_index))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (!json_object_find_field(json, tokens, light_index, "outer_cutoff_degrees", &outer_cutoff_index))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (!json_array_to_vec3(json, tokens, position_index, &out_light->light.position))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (!json_array_to_vec3(json, tokens, direction_index, &out_light->light.direction))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (parse_light_color_fields_v0(json, tokens, light_index, &out_light->light.color) != SCENE_LOAD_OK)
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (!json_token_to_float(json, &tokens[constant_index], &out_light->light.constant))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (!json_token_to_float(json, &tokens[linear_index], &out_light->light.linear))
    {
        return SCENE_LOAD_INVALID_SCENE;
}

    if (!json_token_to_float(json, &tokens[quadratic_index], &out_light->light.quadratic))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (!json_token_to_float(json, &tokens[inner_cutoff_index], &out_light->light.inner_cutoff_degrees))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (!json_token_to_float(json, &tokens[outer_cutoff_index], &out_light->light.outer_cutoff_degrees))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }
    return SCENE_LOAD_OK;
}

static SceneLoadResult parse_entity_v0_shallow(const char *json, const jsmntok_t *tokens, int entity_index, ParsedEntityV0 *out_entity)
{
    if (json == NULL || tokens == NULL || out_entity == NULL)
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (tokens[entity_index].type != JSMN_OBJECT)
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    out_entity->id = 0;
    out_entity->has_name = false;
    out_entity->name[0] = '\0';
    out_entity->has_transform = false;
    transform_component_init(&out_entity->transform);
    out_entity->has_camera = false;
    out_entity->camera.fov = 45.0f;
    out_entity->camera.near_clip = 0.1f;
    out_entity->camera.far_clip = 100.0f;
    out_entity->has_skybox = false;
    out_entity->has_mesh_renderer = false;
    out_entity->mesh_source_type = MESH_SOURCE_ASSET;
    out_entity->mesh_primitive_type = BUILTIN_PRIMITIVE_COUNT;
    out_entity->mesh_programmable_type = PROGRAMMABLE_MESH_TYPE_NONE;
    out_entity->mesh_programmable_plane_width = 0.0f;
    out_entity->mesh_programmable_plane_depth = 0.0f;
    out_entity->mesh_model_path[0] = '\0';
    out_entity->has_directional_light = false;
    out_entity->has_point_light = false;
    out_entity->has_spot_light = false;

    memset(&out_entity->directional_light, 0, sizeof(out_entity->directional_light));
    memset(&out_entity->spot_light, 0, sizeof(out_entity->spot_light));
    memset(&out_entity->point_light, 0, sizeof(out_entity->point_light));

    for (int i = 0; i < 6; i++)
    {
        out_entity->skybox_faces[i][0] = '\0';
    }

    int index = entity_index + 1;

    for (int pair = 0; pair < tokens[entity_index].size; pair++)
    {
        const jsmntok_t *key = &tokens[index];
        const jsmntok_t *value = &tokens[index + 1];

        if (json_token_equals(json, key, "id"))
        {
            if (!json_token_to_int(json, value, &out_entity->id) || out_entity->id <= 0)
            {
                return SCENE_LOAD_INVALID_SCENE;
            }
        }
        else if (json_token_equals(json, key, "name"))
        {
            if (!json_token_copy_string(json, value, out_entity->name, sizeof(out_entity->name)))
            {
                return SCENE_LOAD_INVALID_SCENE;
            }

            out_entity->has_name = true;
        }
        else if (json_token_equals(json, key, "transform"))
        {
            SceneLoadResult result = parse_transform_component_v0(json, tokens, index + 1, &out_entity->transform);

            if (result != SCENE_LOAD_OK)
            {
                return result;
            }
            out_entity->has_transform = true;
        }
        else if (json_token_equals(json, key, "camera"))
        {
            SceneLoadResult result = parse_camera_component_v0(json, tokens, index + 1, &out_entity->camera);
            if (result != SCENE_LOAD_OK)
            {
                return result;
            }
            out_entity->has_camera = true;
        }
        else if (json_token_equals(json, key, "skybox"))
        {
            SceneLoadResult result = parse_skybox_component_v0(json, tokens, index + 1, out_entity->skybox_faces);

            if (result != SCENE_LOAD_OK)
            {
                return result;
            }

            out_entity->has_skybox = true;
        }
        else if (json_token_equals(json, key, "mesh_renderer"))
        {
            SceneLoadResult result = parse_mesh_renderer_component_v0(json, tokens, index + 1, out_entity);

            if (result != SCENE_LOAD_OK)
            {
                return result;
            }
            out_entity->has_mesh_renderer = true;
        }
        else if (json_token_equals(json, key, "directional_light"))
        {
            SceneLoadResult result = parse_directional_light_component_v0(json, tokens, index + 1, &out_entity->directional_light);

            if (result != SCENE_LOAD_OK)
            {
                return result;
            }
            
            out_entity->has_directional_light = true;
        }
        else if (json_token_equals(json, key, "point_light"))
        {
            SceneLoadResult result = parse_point_light_component_v0(
                json,
                tokens,
                index + 1,
                &out_entity->point_light
            );
            if (result != SCENE_LOAD_OK)
            {
                return result;
            }

            out_entity->has_point_light = true;
        }
        else if (json_token_equals(json, key, "spot_light"))
        {
            SceneLoadResult result = parse_spot_light_component_v0(
                json, 
                tokens, 
                index + 1, 
                &out_entity->spot_light
            );

            if (result != SCENE_LOAD_OK)
            {
                return result;
            }

            out_entity->has_spot_light = true;
        }

        index = json_skip_token(tokens, index + 1);
    }

    if (out_entity->id <= 0)
    {
        return SCENE_LOAD_INVALID_SCENE;
    }
    return SCENE_LOAD_OK;
}

static SceneLoadResult parse_entities_v0_shallow(const char *json, const jsmntok_t *tokens, int entities_index, ParsedSceneV0 *out_scene)
{
    const jsmntok_t *entities = &tokens[entities_index];

    if (entities->type != JSMN_ARRAY)
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (entities->size == 0)
    {
        out_scene->entities = NULL;
        out_scene->entity_count = 0;
        return SCENE_LOAD_OK;
    }

    out_scene->entities = malloc((size_t)entities->size * sizeof(ParsedEntityV0));
    if (out_scene->entities == NULL)
    {
        return SCENE_LOAD_FILE_READ_FAILED;
    }

    out_scene->entity_count = entities->size;

    int index = entities_index + 1;

    for (int i = 0; i < entities->size; i++)
    {
        SceneLoadResult result = parse_entity_v0_shallow(json, tokens, index, &out_scene->entities[i]);

        if (result != SCENE_LOAD_OK)
        {
            return result;
        }

        index = json_skip_token(tokens, index);
    }

    return SCENE_LOAD_OK;
}

static SceneLoadResult validate_scene_entities_shallow(const char *json, const jsmntok_t *tokens, int entities_index, SceneParseSummary *summary)
{
    const jsmntok_t *entities = &tokens[entities_index];

    if (entities->type != JSMN_ARRAY)
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (entities->size > 0)
    {
        summary->entity_ids = malloc((size_t)entities->size * sizeof(int));
        if (summary->entity_ids == NULL)
        {
            return SCENE_LOAD_FILE_READ_FAILED;
        }
    }

    int index = entities_index + 1;

    for (int i = 0; i < entities->size; i++)
    {
        if (tokens[index].type != JSMN_OBJECT)
        {
            return SCENE_LOAD_INVALID_SCENE;
        }

        int entity_id = 0;
        if (!json_object_get_positive_int_field(json, tokens, index, "id", &entity_id))
        {
            return SCENE_LOAD_INVALID_SCENE;
        }

        for (int seen = 0; seen < summary->entity_count; seen++)
        {
            if (summary->entity_ids[seen] == entity_id)
            {
                return SCENE_LOAD_INVALID_SCENE;
            }
        }

        summary->entity_ids[summary->entity_count] = entity_id;
        summary->entity_count++;

        index = json_skip_token(tokens, index);
    }

    return SCENE_LOAD_OK;
}

static SceneLoadResult validate_scene_v0_top_level(const char *json, const jsmntok_t *tokens, int token_count, SceneParseSummary *summary)
{
    if (token_count <= 0 || tokens[0].type != JSMN_OBJECT)
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    bool found_version = false;
    bool found_active_camera = false;
    bool found_active_skybox = false;
    bool found_entities = false;

    int index = 1;
    for (int pair = 0; pair < tokens[0].size; pair++)
    {
        const jsmntok_t *key = &tokens[index];
        const jsmntok_t *value = &tokens[index + 1];

        if (json_token_equals(json, key, "version"))
        {
            int version = -1;
            if (!json_token_to_int(json, value, &version))
            {
                return SCENE_LOAD_INVALID_SCENE;
            }
            if (version != 0)
            {
                return SCENE_LOAD_INVALID_VERSION;
            }
            found_version = true;
        }
        else if (json_token_equals(json, key, "active_camera"))
        {
            int entity = 0;

            if (!json_object_get_int_field(json, tokens, index + 1, "entity", &entity))
            {
                return SCENE_LOAD_INVALID_SCENE;
            }

            if (entity <= 0)
            {
                return SCENE_LOAD_INVALID_SCENE;
            }

            found_active_camera = true;
            summary->active_camera_entity = entity;
        }
        else if (json_token_equals(json, key, "active_skybox"))
        {
            int entity = 0;

            if (!json_object_get_int_field(json, tokens, index + 1, "entity", &entity))
            {
                return SCENE_LOAD_INVALID_SCENE;
            }

            if (entity <= 0)
            {
                return SCENE_LOAD_INVALID_SCENE;
            }
            summary->active_skybox_entity = entity;
            found_active_skybox = true;
        }
        else if (json_token_equals(json, key, "entities"))
        {
            SceneLoadResult entity_result = validate_scene_entities_shallow(json, tokens, index + 1, summary);

            if (entity_result != SCENE_LOAD_OK)
            {   
                return entity_result;
            }

            found_entities = true;
        }
        index = json_skip_token(tokens, index + 1);
    }

    if (!found_version || !found_active_camera || !found_active_skybox || !found_entities)
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    if (!scene_parse_summary_has_entity(summary, summary->active_camera_entity))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }
    if (!scene_parse_summary_has_entity(summary, summary->active_skybox_entity))
    {
        return SCENE_LOAD_INVALID_SCENE;
    }

    return SCENE_LOAD_OK;
}

static SceneLoadResult read_file_to_buffer(const char *path, char **out_buffer, size_t *out_size)
{
    if (path == NULL || out_buffer == NULL || out_size == NULL)
    {
        return SCENE_LOAD_INVALID_ARGUMENT;
    }

    *out_buffer = NULL;
    *out_size = 0;

    FILE *file = fopen(path, "rb");
    if (file == NULL)
    {
        return SCENE_LOAD_FILE_OPEN_FAILED;
    }

    if (fseek(file, 0, SEEK_END) != 0)
    {
        fclose(file);
        return SCENE_LOAD_FILE_READ_FAILED;
    }

    long file_size = ftell(file);
    if (file_size < 0)
    {
        fclose(file);
        return SCENE_LOAD_FILE_READ_FAILED;
    }

    if (fseek(file, 0, SEEK_SET) != 0)
    {
        fclose(file);
        return SCENE_LOAD_FILE_READ_FAILED;
    }

    char *buffer = malloc((size_t)file_size + 1);
    if (buffer == NULL)
    {
        fclose(file);
        return SCENE_LOAD_FILE_READ_FAILED;
    }

    size_t bytes_read = fread(buffer, 1, (size_t)file_size, file);
    if (bytes_read != (size_t)file_size)
    {
        free(buffer);
        fclose(file);
        return SCENE_LOAD_FILE_READ_FAILED;
    }

    buffer[file_size] = '\0';

    if (fclose(file) != 0)
    {
        free(buffer);
        return SCENE_LOAD_FILE_READ_FAILED;
    }

    *out_buffer = buffer;
    *out_size = (size_t)file_size;

    return SCENE_LOAD_OK;
}

static SceneLoadResult parse_scene_json(const char *json, size_t json_size, SceneParseSummary *out_summary, ParsedSceneV0 *out_scene)
{
    if (json == NULL || json_size == 0 || out_summary == NULL || out_scene == NULL)
    {
        return SCENE_LOAD_PARSE_FAILED;
    }

    jsmn_parser parser;
    jsmn_init(&parser);

    int token_count = jsmn_parse(&parser, json, json_size, NULL, 0);
    if (token_count < 0)
    {
        return SCENE_LOAD_PARSE_FAILED;
    }

    jsmntok_t *tokens = malloc((size_t)token_count * sizeof(jsmntok_t));
    if (tokens == NULL)
    {
        return SCENE_LOAD_FILE_READ_FAILED;
    }

    jsmn_init(&parser);
    int parsed = jsmn_parse(&parser, json, json_size, tokens, (unsigned int)token_count);
    if (parsed < 0)
    {
        free(tokens);
        return SCENE_LOAD_PARSE_FAILED;
    }

    if (parsed == 0 || tokens[0].type != JSMN_OBJECT)
    {
        free(tokens);
        return SCENE_LOAD_INVALID_SCENE;
    }

    scene_parse_summary_init(out_summary);
    parsed_scene_v0_init(out_scene);

    SceneLoadResult validation_result = validate_scene_v0_top_level(json, tokens, parsed, out_summary);

    if (validation_result != SCENE_LOAD_OK)
    {
        parsed_scene_v0_shutdown(out_scene);
        scene_parse_summary_shutdown(out_summary);
        free(tokens);
        return validation_result;
    }

    out_scene->active_camera_entity = out_summary->active_camera_entity;
    out_scene->active_skybox_entity = out_summary->active_skybox_entity;

    int entities_index = -1;
    if (!json_object_find_field(json, tokens, 0, "entities", &entities_index))
    {
        parsed_scene_v0_shutdown(out_scene);
        scene_parse_summary_shutdown(out_summary);
        free(tokens);
        return SCENE_LOAD_INVALID_SCENE;
    }

    SceneLoadResult entities_parse_result = parse_entities_v0_shallow(json, tokens, entities_index, out_scene);

    if (entities_parse_result != SCENE_LOAD_OK)
    {
        parsed_scene_v0_shutdown(out_scene);
        scene_parse_summary_shutdown(out_summary);
        free(tokens);
        return entities_parse_result;
    }

    if (!parsed_scene_entity_has_camera(out_scene, out_scene->active_camera_entity))
    {
        parsed_scene_v0_shutdown(out_scene);
        scene_parse_summary_shutdown(out_summary);
        free(tokens);
        return SCENE_LOAD_INVALID_SCENE;
    }
    
    if (!parsed_scene_entity_has_skybox(out_scene, out_scene->active_skybox_entity))
    {
        parsed_scene_v0_shutdown(out_scene);
        scene_parse_summary_shutdown(out_summary);
        free(tokens);
        return SCENE_LOAD_INVALID_SCENE;
    }

    free(tokens);
    return validation_result;
}

static void scene_rebind_loaded_path_pointers(Scene *scene)
{
    size_t model_path_index = 0;

    for (size_t i = 0; i < scene->mesh_renderers.count; i++)
    {
        MeshRendererComponent *mesh_renderer =
            component_storage_at(&scene->mesh_renderers, i);

        if (mesh_renderer == NULL)
        {
            continue;
        }

        if (mesh_renderer->source_type == MESH_SOURCE_ASSET &&
            mesh_renderer->model_path != NULL &&
            model_path_index < scene->loaded_model_path_count)
        {
            mesh_renderer->model_path = scene->loaded_model_paths[model_path_index];
            model_path_index++;
        }
    }

    SkyboxComponent *skybox = 
        component_storage_get(&scene->skyboxes, scene->active_skybox);

    if (skybox != NULL)
    {
        for (int face = 0; face < 6; face++)
        {
            skybox->faces[face] = scene->loaded_skybox_faces[face];
        }
    }
}

static SceneLoadResult apply_parsed_scene_to_runtime(Scene *scene, const ParsedSceneV0 *parsed)
{
    if (scene == NULL || parsed == NULL)
    {
        return SCENE_LOAD_INVALID_ARGUMENT;
    }

    Scene loaded_scene;
    scene_init_empty(&loaded_scene);

    for (int i = 0; i < parsed->entity_count; i++)
    {
        const ParsedEntityV0 *parsed_entity = &parsed->entities[i];

        if (!entity_registry_create_with_id(&loaded_scene.entities, parsed_entity->id))
        {
            scene_shutdown(&loaded_scene);
            return SCENE_LOAD_INVALID_SCENE;
        }

        if (parsed_entity->has_name)
        {
            NameComponent name = {0};
            snprintf(name.value, ENTITY_NAME_MAX_LENGTH, "%s", parsed_entity->name);

            if (!component_storage_add(&loaded_scene.names, parsed_entity->id, &name))
            {
                scene_shutdown(&loaded_scene);
                return SCENE_LOAD_INVALID_SCENE;
            }
        }

        if (parsed_entity->has_transform)
        {
            if (!component_storage_add(&loaded_scene.transforms, parsed_entity->id, &parsed_entity->transform))
            {
                scene_shutdown(&loaded_scene);
                return SCENE_LOAD_INVALID_SCENE;
            }
        }

        if (parsed_entity->has_camera)
        {
            if (!component_storage_add(&loaded_scene.cameras, parsed_entity->id, &parsed_entity->camera))
            {
                scene_shutdown(&loaded_scene);
                return SCENE_LOAD_INVALID_SCENE;
            }
        }

        if (parsed_entity->has_skybox && parsed_entity->id == parsed->active_skybox_entity)
        {
            SkyboxComponent skybox = {0};
        
            for (int face = 0; face < 6; face++)
            {
                snprintf(loaded_scene.loaded_skybox_faces[face], SCENE_PATH_MAX_LENGTH, "%s", parsed_entity->skybox_faces[face]);
                skybox.faces[face] = loaded_scene.loaded_skybox_faces[face];
            }
            
            if (!component_storage_add(&loaded_scene.skyboxes, parsed_entity->id, &skybox))
            {
                scene_shutdown(&loaded_scene);
                return SCENE_LOAD_INVALID_SCENE;
            }
        }

        if (parsed_entity->has_mesh_renderer)
        {
            MeshRendererComponent mesh_renderer = {
                .source_type = parsed_entity->mesh_source_type,
                .model_path = NULL,
                .primitive_type = parsed_entity->mesh_primitive_type,
                .programmable_mesh_id = PROGRAMMABLE_MESH_ID_INVALID,
            };

            if (parsed_entity->mesh_source_type == MESH_SOURCE_ASSET)
            {
                if (loaded_scene.loaded_model_path_count >= MAX_RENDERABLES)
                {
                    scene_shutdown(&loaded_scene);
                    return SCENE_LOAD_INVALID_SCENE;
                }

                size_t path_index = loaded_scene.loaded_model_path_count;

                snprintf(
                    loaded_scene.loaded_model_paths[path_index], 
                    SCENE_PATH_MAX_LENGTH, 
                    "%s",
                    parsed_entity->mesh_model_path
                );

                loaded_scene.loaded_model_path_count++;

                mesh_renderer.model_path =
                    loaded_scene.loaded_model_paths[path_index];
            }
            else if (parsed_entity->mesh_source_type == MESH_SOURCE_PROGRAMMABLE)
            {
                if (parsed_entity->mesh_programmable_type !=
                        PROGRAMMABLE_MESH_TYPE_PLANE ||
                    !programmable_mesh_collection_create_plane(
                        &loaded_scene.programmable_meshes, 
                        parsed_entity->mesh_programmable_plane_width, 
                        parsed_entity->mesh_programmable_plane_depth, 
                        &mesh_renderer.programmable_mesh_id
                    ))
                {
                    scene_shutdown(&loaded_scene);
                    return SCENE_LOAD_INVALID_SCENE;
                }
            }
            else if (parsed_entity->mesh_source_type != MESH_SOURCE_PRIMITIVE)
            {
                scene_shutdown(&loaded_scene);
                return SCENE_LOAD_INVALID_SCENE;
            }

            if (!component_storage_add(
                    &loaded_scene.mesh_renderers, 
                    parsed_entity->id, 
                    &mesh_renderer))
            {
                scene_shutdown(&loaded_scene);
                return SCENE_LOAD_INVALID_SCENE;
            }
        }

        if (parsed_entity->has_directional_light)
        {
            if (!component_storage_add(
                        &loaded_scene.directional_lights, 
                        parsed_entity->id, 
                        &parsed_entity->directional_light))
            {
                scene_shutdown(&loaded_scene);
                return SCENE_LOAD_INVALID_SCENE;
            }
        }
        if (parsed_entity->has_spot_light)
        {
            if (!component_storage_add(
                        &loaded_scene.spot_lights, 
                        parsed_entity->id, 
                        &parsed_entity->spot_light))
            {
                scene_shutdown(&loaded_scene);
                return SCENE_LOAD_INVALID_SCENE;
            }
        }
        if (parsed_entity->has_point_light)
        {
            if (!component_storage_add(
                        &loaded_scene.point_lights, 
                        parsed_entity->id, 
                        &parsed_entity->point_light))
            {
                scene_shutdown(&loaded_scene);
                return SCENE_LOAD_INVALID_SCENE;
            }
        }
    }

    loaded_scene.active_camera = (EntityId)parsed->active_camera_entity;
    loaded_scene.active_skybox = (EntityId)parsed->active_skybox_entity;

    scene_shutdown(scene);
    *scene = loaded_scene;
    scene_rebind_loaded_path_pointers(scene);

    return SCENE_LOAD_OK;
}

SceneLoadResult scene_load_from_file(Scene *scene, const char *path)
{
    if (scene == NULL || path == NULL)
    {
        return SCENE_LOAD_INVALID_ARGUMENT;
    }

    char *json = NULL;
    size_t json_size = 0;
    SceneLoadResult read_result = read_file_to_buffer(path, &json, &json_size);
    if (read_result != SCENE_LOAD_OK)
    {
        return read_result;
    }

    SceneParseSummary summary;
    ParsedSceneV0 parsed_scene;
    SceneLoadResult parse_result = parse_scene_json(json, json_size, &summary, &parsed_scene);

    if (parse_result == SCENE_LOAD_OK)
    {
        parse_result = apply_parsed_scene_to_runtime(scene, &parsed_scene);
        
        parsed_scene_v0_shutdown(&parsed_scene);
        scene_parse_summary_shutdown(&summary);
    }

    free(json);

    return parse_result;
}

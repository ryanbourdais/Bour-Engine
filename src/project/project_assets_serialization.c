#include "project_assets_serialization.h"
#include "project_assets.h"
#include "../core/project_paths.h"
#include "../core/json_string.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#define JSMN_STATIC
#define JSMN_STRICT
#include <jsmn.h>

#define PROJECT_ASSETS_SAVE_PATH_CAPACITY 2048
#define PROJECT_ASSETS_MAX_FILE_SIZE (1024 * 1024)

static bool write_json_string(FILE *file, const char *text)
{
    if (fputc('"', file) == EOF)
    {
        return false;
    }

    for (const unsigned char *character = (const unsigned char *)text;
         *character != '\0';
         character++)
    {
        if (*character == '"' || *character == '\\')
        {
            if (fputc('\\', file) == EOF ||
                fputc(*character, file) == EOF)
            {
                return false;
            }
        }
        else if (*character < 0x20)
        {
            if (fprintf(file, "\\u%04x", (unsigned int)*character) < 0)
            {
   return false;
            }
   }
        else if (fputc(*character, file) == EOF)
        {
            return false;
        }
    }

    return fputc('"', file) != EOF;
}

ProjectAssetsSaveResult project_assets_save_to_file(
    const ProjectAssetCatalog *catalog,
    const char *path
)
{

    if (catalog == NULL ||
        catalog->count > PROJECT_ASSET_MAX_COUNT ||
        path == NULL ||
        path[0] == '\0')
    {
        return PROJECT_ASSETS_SAVE_INVALID_ARGUMENT; 
    }
    
    char temporary_path[PROJECT_ASSETS_SAVE_PATH_CAPACITY];

    int path_length = snprintf(
        temporary_path, 
        sizeof(temporary_path), 
        "%s.tmp",
        path
    );

    if (path_length < 0 ||
        (size_t)path_length >= sizeof(temporary_path))
    {
        return PROJECT_ASSETS_SAVE_INVALID_ARGUMENT;
    }

    FILE *file = fopen(temporary_path, "wx");

    if (file == NULL)
    {
        return PROJECT_ASSETS_SAVE_FILE_OPEN_FAILED;
    }

    bool write_succeeded =
        fputs("{\n  \"version\": 1,\n  \"assets\": [", file) != EOF;

    for (size_t index = 0;
         write_succeeded && index < catalog->count;
         index++)
    {
        const ProjectAsset *asset = &catalog->items[index];

        write_succeeded =
            fputs(index == 0 ? "\n" : ",\n", file) != EOF &&
            fputs("    {\n    \"display_name\": ", file) != EOF &&
            write_json_string(file, asset->display_name) &&
            fputs(",\n    \"model_path\": ", file) != EOF &&
            write_json_string(file, asset->model_path) &&
            fputs("\n    }", file) != EOF;
    }

    if (write_succeeded)
    {
        write_succeeded = fputs("\n  ]\n}\n", file) != EOF;
    }

    if (fclose(file) != 0)
    {
        write_succeeded = false;
    }

    if (!write_succeeded)
    {
        remove(temporary_path);
        return PROJECT_ASSETS_SAVE_WRITE_FAILED;
    }

    if (rename(temporary_path, path) != 0)
    {
        remove(temporary_path);
        return PROJECT_ASSETS_SAVE_REPLACE_FAILED;
    }

    return PROJECT_ASSETS_SAVE_OK;
}


static ProjectAssetsLoadResult read_catalog_buffer(const char *path, char **out_buffer, size_t *out_size)
{
    if (path == NULL ||
        path[0] == '\0' ||
        out_buffer == NULL ||
        out_size == NULL)
    {
        return PROJECT_ASSETS_LOAD_INVALID_ARGUMENT;
    }

    *out_buffer = NULL;
    *out_size = 0;

    FILE *file = fopen(path, "rb");
    if (file == NULL)
    {
        return errno == ENOENT
            ? PROJECT_ASSETS_LOAD_FILE_NOT_FOUND
            : PROJECT_ASSETS_LOAD_FILE_OPEN_FAILED;
    }

    if (fseek(file, 0, SEEK_END) != 0)
    {
        fclose(file);
        return PROJECT_ASSETS_LOAD_FILE_READ_FAILED;
    }

    long file_size = ftell(file);
    if (file_size < 0)
    {
        fclose(file);
        return PROJECT_ASSETS_LOAD_FILE_READ_FAILED;
    }
    if (file_size > PROJECT_ASSETS_MAX_FILE_SIZE)
    {
        fclose(file);
        return PROJECT_ASSETS_LOAD_INVALID_CATALOG;
    }

    if (fseek(file, 0, SEEK_SET) != 0)
    {
        fclose(file);
        return PROJECT_ASSETS_LOAD_FILE_READ_FAILED;
    }

    char *buffer = malloc((size_t)file_size + 1);
    if (buffer == NULL)
    {
        fclose(file);
        return PROJECT_ASSETS_LOAD_FILE_READ_FAILED;
    }

    size_t bytes_read = fread(buffer, 1, (size_t)file_size, file);
    if (bytes_read != (size_t)file_size)
    {
        free(buffer);
        fclose(file);
        return PROJECT_ASSETS_LOAD_FILE_READ_FAILED;
    }

    buffer[file_size] = '\0';

    if (fclose(file) != 0)
    {
        free(buffer);
        return PROJECT_ASSETS_LOAD_FILE_READ_FAILED;
    }

    *out_buffer = buffer;
    *out_size = (size_t)file_size;

    return PROJECT_ASSETS_LOAD_OK;
}

static ProjectAssetsLoadResult tokenize_catalog_json(
    const char *json,
    size_t json_size,
    jsmntok_t **out_tokens,
    int *out_token_count
)
{
    if (json == NULL ||
        out_tokens == NULL ||
        out_token_count == NULL)
    {
        return PROJECT_ASSETS_LOAD_INVALID_ARGUMENT;
    }

    *out_tokens = NULL;
    *out_token_count = 0;

    if (json_size == 0 ||
        json_size > PROJECT_ASSETS_MAX_FILE_SIZE ||
        memchr(json, '\0', json_size) != NULL)
    {
        return PROJECT_ASSETS_LOAD_PARSE_FAILED;
    }

    jsmn_parser parser;
    jsmn_init(&parser);

    int token_count = jsmn_parse(
        &parser,
        json,
        json_size,
        NULL,
        0
    );

    if (token_count <= 0)
    {
        return PROJECT_ASSETS_LOAD_PARSE_FAILED;
    }

    jsmntok_t *tokens =
        malloc((size_t)token_count * sizeof(*tokens));

    if (tokens == NULL)
    {
        return PROJECT_ASSETS_LOAD_FILE_READ_FAILED;
    }

    jsmn_init(&parser);

    int parsed_count = jsmn_parse(
        &parser,
        json,
        json_size,
        tokens,
        (unsigned int)token_count
    );

    if (parsed_count <= 0)
    {
        free(tokens);
        return PROJECT_ASSETS_LOAD_PARSE_FAILED;
    }

    *out_tokens = tokens;
    *out_token_count = parsed_count;

    return PROJECT_ASSETS_LOAD_OK;
}

static bool catalog_token_equals(
    const char *json,
    const jsmntok_t *token,
    const char *text
)
{
    size_t length = strlen(text);

    return (size_t)(token->end - token->start) == length &&
            memcmp(json + token->start, text, length) == 0;
}

static bool catalog_json_gap_matches(
    const char *json,
    size_t start,
    size_t end,
    const char *expected
)
{
   if (start > end)
   {
       return false;
   }

   for (size_t index = start; index < end; index++)
   {
        char character = json[index];

        if (character == ' ' || character == '\t' ||
            character == '\r' || character == '\n')
        {
            continue;
        }

        if (*expected == '\0' || character != *expected)
        {
            return false;
        }

        expected++;
   }

   return *expected == '\0';
}

static ProjectAssetsLoadResult validate_catalog_document(
    const char *json,
    size_t json_size,
    const jsmntok_t *tokens,
    int token_count,
    int *out_assets_index
)
{
    *out_assets_index = -1;

    if (token_count < 5 ||
        tokens[0].type != JSMN_OBJECT ||
        tokens[0].size != 2)
    {
        return PROJECT_ASSETS_LOAD_INVALID_CATALOG;
    }

    const jsmntok_t *root = &tokens[0];

    if (!catalog_json_gap_matches(json, 0, root->start, "") ||
        !catalog_json_gap_matches(json, root->end, json_size, ""))
    {
        return PROJECT_ASSETS_LOAD_PARSE_FAILED;
    }

    bool found_version = false;
    int index = 1;
    size_t cursor = (size_t)root->start + 1;

    for (int field = 0; field < 2; field++)
    {
        if (index + 1 >= token_count)
        {
            return PROJECT_ASSETS_LOAD_INVALID_CATALOG;
        }

        const jsmntok_t *key = &tokens[index];
        const jsmntok_t *value = &tokens[index + 1];

        if (key->type != JSMN_STRING || key->size != 1)
        {
            return PROJECT_ASSETS_LOAD_INVALID_CATALOG;
        }


        if (catalog_token_equals(json, key, "version"))
        {
            if (found_version)
            {
                return PROJECT_ASSETS_LOAD_INVALID_CATALOG;
            }

            if (value->type != JSMN_PRIMITIVE ||
                !catalog_token_equals(json, value, "1"))
            {
                return PROJECT_ASSETS_LOAD_INVALID_VERSION;
            }

            found_version = true;
        }
        else if (catalog_token_equals(json, key, "assets"))
        {
            if (*out_assets_index != -1 ||
                value->type != JSMN_ARRAY ||
                value->size > PROJECT_ASSET_MAX_COUNT)
            {
                return PROJECT_ASSETS_LOAD_INVALID_CATALOG;
            }

            *out_assets_index = index + 1;
        }
        else
        {
            return PROJECT_ASSETS_LOAD_INVALID_CATALOG;
        }

        if (!catalog_json_gap_matches(
                json, cursor, (size_t)key->start - 1, 
                field == 0 ? "" : ","
            ) ||
            !catalog_json_gap_matches(
                json, (size_t)key->end + 1, value->start, ":"
            ))
        {
            return PROJECT_ASSETS_LOAD_PARSE_FAILED;
        }

        cursor = (size_t)value->end;
        index += 2;

        while (index < token_count &&
                tokens[index].start < value->end)
        {
            index++;
        }
    }

    if (!found_version ||
        *out_assets_index == -1 ||
        index != token_count)
    {
        return PROJECT_ASSETS_LOAD_INVALID_CATALOG;
    }

    if (!catalog_json_gap_matches(
            json, cursor, (size_t)root->end - 1, ""
        ))
    {
        return PROJECT_ASSETS_LOAD_PARSE_FAILED;
    }

    return PROJECT_ASSETS_LOAD_OK;
}

static bool catalog_decode_json_string(
    const char *json,
    const jsmntok_t *token,
    char *out_buffer,
    size_t out_capacity
)
{
    if (token->type != JSMN_STRING)
    {
        return false;
    }

    return json_string_decode(
        json + token->start, 
        (size_t)(token->end - token->start), 
        out_buffer, 
        out_capacity
    );
}

static ProjectAssetsLoadResult parse_catalog_asset(
    const char *json,
    const jsmntok_t *tokens,
    int token_count,
    int *in_out_index,
    ProjectAssetCatalog *catalog
)
{
    int index = *in_out_index;

    if (index >= token_count ||
        tokens[index].type != JSMN_OBJECT ||
        tokens[index].size != 2)
    {
        return PROJECT_ASSETS_LOAD_INVALID_CATALOG;
    }

    const jsmntok_t *object = &tokens[index++];
    size_t cursor = (size_t)object->start + 1;

    ProjectAsset asset = {0};
    bool found_name = false;
    bool found_path = false;

    for (int field = 0; field < 2; field++)
    {
        if (index + 1 >= token_count)
        {
            return PROJECT_ASSETS_LOAD_INVALID_CATALOG;
        }

        const jsmntok_t *key = &tokens[index];
        const jsmntok_t *value = &tokens[index + 1];

        if (key->type != JSMN_STRING ||
            key->size != 1 ||
            value->type != JSMN_STRING ||
            value->size != 0 ||
            value->end >= object->end)
        {
            return PROJECT_ASSETS_LOAD_INVALID_CATALOG;
        }

        if (!catalog_json_gap_matches(
                json, cursor, (size_t)key->start - 1, 
                field == 0 ? "" : ","
            ) ||
            !catalog_json_gap_matches(
                json, (size_t)key->end + 1, 
                (size_t)value->start - 1, ":"
            ))
        {
            return PROJECT_ASSETS_LOAD_PARSE_FAILED;
        }
    
        if (catalog_token_equals(json, key, "display_name"))
        {
            if (found_name ||
                !catalog_decode_json_string(
                    json, value, 
                    asset.display_name, sizeof(asset.display_name)
                ))
            {
                return PROJECT_ASSETS_LOAD_INVALID_CATALOG;
            }

            found_name = true;
        }
        else if (catalog_token_equals(json, key, "model_path"))
        {
            if (found_path ||
                !catalog_decode_json_string(
                    json, value,
                    asset.model_path, sizeof(asset.model_path)
                ))
            {
                return PROJECT_ASSETS_LOAD_INVALID_CATALOG;
            }

            found_path = true;
        }
        else
        {
            return PROJECT_ASSETS_LOAD_INVALID_CATALOG;
        }

        cursor = (size_t)value->end + 1;
        index += 2;
    }

    if (!found_name || !found_path)
    {
        return PROJECT_ASSETS_LOAD_INVALID_CATALOG;
    }

    if (!catalog_json_gap_matches(
            json, cursor, (size_t)object->end - 1, ""
        ))
    {
        return PROJECT_ASSETS_LOAD_PARSE_FAILED;
    }

    if (!project_assets_model_path_is_valid(asset.model_path))
    {
        return PROJECT_ASSETS_LOAD_INVALID_CATALOG;
    }

    if (!project_assets_add(
            catalog, asset.display_name, asset.model_path
        ))
    {
        return PROJECT_ASSETS_LOAD_INVALID_CATALOG;
    }

    *in_out_index = index;
    return PROJECT_ASSETS_LOAD_OK;
}

ProjectAssetsLoadResult project_assets_load_from_file(
    ProjectAssetCatalog *catalog,
    const char *path
)
{
    if (catalog == NULL || path == NULL || path[0] == '\0')
    {
        return PROJECT_ASSETS_LOAD_INVALID_ARGUMENT;
    }

    char *json = NULL;
    size_t json_size = 0;

    ProjectAssetsLoadResult result =
        read_catalog_buffer(path, &json, &json_size);

    if (result != PROJECT_ASSETS_LOAD_OK)
    {
        return result;
    }

    jsmntok_t *tokens = NULL;
    int token_count = 0;
    int assets_index = -1;

    result = tokenize_catalog_json(
        json, json_size, &tokens, &token_count
    );

    if (result == PROJECT_ASSETS_LOAD_OK)
    {
        result = validate_catalog_document(
            json, json_size, tokens, token_count, &assets_index
        );
    }

    ProjectAssetCatalog loaded_catalog;
    project_assets_init(&loaded_catalog);

    if (result == PROJECT_ASSETS_LOAD_OK)
    {
        const jsmntok_t *array = &tokens[assets_index];
        int index = assets_index + 1;
        size_t cursor = (size_t)array->start + 1;

        for (int item = 0; item < array->size; item++)
        {
            if (index >= token_count ||
                tokens[index].start >= array->end)
            {
                result = PROJECT_ASSETS_LOAD_INVALID_CATALOG;
                break;
            }

            if (!catalog_json_gap_matches(
                    json, cursor, tokens[index].start, 
                    item == 0 ? "" : ","
                ))
            {
                result = PROJECT_ASSETS_LOAD_PARSE_FAILED;
                break;
            }

            int object_index = index;

            result = parse_catalog_asset(
                json, tokens, token_count, &index, &loaded_catalog
            );

            if (result != PROJECT_ASSETS_LOAD_OK)
            {
               break;
            }

            cursor = (size_t)tokens[object_index].end;
        }

        if (result == PROJECT_ASSETS_LOAD_OK &&
            !catalog_json_gap_matches(
                json, cursor, (size_t)array->end - 1, ""
            ))
        {
            result = PROJECT_ASSETS_LOAD_PARSE_FAILED;
        }
    }

    free(tokens);
    free(json);

    if (result == PROJECT_ASSETS_LOAD_OK)
    {
        *catalog = loaded_catalog;
    }

    return result;
}


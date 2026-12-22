#pragma once

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

bool json_string_decode(
    const char *json,
    size_t json_length,
    char *out_buffer,
    size_t out_capacity
);

#ifdef __cplusplus
}
#endif

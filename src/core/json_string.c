#include "json_string.h"

#include <string.h>

static bool json_read_hex4(
    const char *json,
    size_t end,
    size_t *cursor,
    unsigned int *out_value
)
{
    if (*cursor > end || end - *cursor < 4)
    {
        return false;
    }

    unsigned int value = 0;

    for (size_t offset = 0; offset < 4; offset++)
    {
        char character = json[*cursor + offset];
        unsigned int digit;

        if (character >= '0' && character <= '9')
        {
            digit = (unsigned int)(character - '0');
        }
        else if (character >= 'a' && character <= 'f')
        {
            digit = (unsigned int)(character - 'a') + 10;
        }
        else if (character >= 'A' && character <= 'F')
        {
            digit = (unsigned int)(character - 'A') + 10;
        }
        else
        {
            return false;
        }

        value = value * 16 + digit;
    }

    *cursor += 4;
    *out_value = value;
    return true;
}

static size_t json_encode_utf8(
    unsigned int value,
    unsigned char bytes[4]
)
{
    if (value == 0 ||
        value > 0x10ffff ||
        (value >= 0xd800 && value <= 0xdfff))
    {
        return 0;
    }

    if (value <= 0x7f)
    {
        bytes[0] = (unsigned char)value;
        return 1;
    }

    if (value <= 0x7ff)
    {
        bytes[0] = (unsigned char)(0xc0 | (value >> 6));
        bytes[1] = (unsigned char)(0x80 | (value & 0x3f));
        return 2;
    }

    if (value <= 0xffff)
    {
        bytes[0] = (unsigned char)(0xe0 | (value >> 12));
        bytes[1] = (unsigned char)(0x80 | ((value >> 6) & 0x3f));
        bytes[2] = (unsigned char)(0x80 | (value & 0x3f));
        return 3;
    }

    bytes[0] = (unsigned char)(0xf0 | (value >> 18));
    bytes[1] = (unsigned char)(0x80 | ((value >> 12) & 0x3f));
    bytes[2] = (unsigned char)(0x80 | ((value >> 6) & 0x3f));
    bytes[3] = (unsigned char)(0x80 | (value & 0x3f));
    return 4;
}

bool json_string_decode(
    const char *json,
    size_t json_length,
    char *out_buffer,
    size_t out_capacity
)
{
    if (json == NULL || out_buffer == NULL || out_capacity == 0)
    {
        return false;
    }

    size_t cursor = 0;
    size_t end = json_length;
    size_t written = 0;

    out_buffer[0] = '\0';

    while (cursor < end)
    {
        unsigned char character = (unsigned char)json[cursor++];
        unsigned char bytes[4];
        size_t byte_count = 1;

        if (character < 0x20)
        {
            return false;
        }

        if (character != '\\')
        {
            bytes[0] = character;
        }
        else
        {
            if (cursor == end)
            {
                return false;
            }

            unsigned int value;
            char escape = json[cursor++];

            switch (escape)
            {
                case '"':  value = '"';  break;
                case '\\': value = '\\'; break;
                case '/':  value = '/';  break;
                case 'b':  value = '\b'; break;
                case 'f':  value = '\f'; break;
                case 'n':  value = '\n'; break;
                case 'r':  value = '\r'; break;
                case 't':  value = '\t'; break;

                case 'u':
                {
                   if (!json_read_hex4(json, end, &cursor, &value))
                   {
                       return false;
                   }

                   if (value >= 0xd800 && value <= 0xdbff)
                   {
                       if (end - cursor < 6 ||
                           json[cursor] != '\\' ||
                           json[cursor + 1] != 'u')
                       {
                           return false;
                       }

                       cursor += 2;
                       unsigned int low;

                       if (!json_read_hex4(json, end, &cursor, &low) ||
                            low < 0xdc00 || low > 0xdfff)
                       {
                           return false;
                       }

                       value = 0x10000 +
                           ((value - 0xd800) << 10) +
                           (low - 0xdc00);
                   }

                   break;
                }

                default:
                    return false;
            }

            byte_count = json_encode_utf8(value, bytes);

            if (byte_count == 0)
            {
                return false;
            }
        }   

        if (byte_count >= out_capacity - written)
        {
            return false;
        }

        memcpy(out_buffer + written, bytes, byte_count);
        written += byte_count;
        out_buffer[written] = '\0';
    }

    return true;
}

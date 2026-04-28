#include <stdint.h>
#include <stddef.h>
#include "path.h"
#include "string.h"

int path_parse(const char *path, char components[][13], int max_components)
{
    if (!path || max_components <= 0) {
        return -1;
    }

    /* Handle root path */
    if (path[0] == '\0' || (path[0] == '/' && path[1] == '\0')) {
        return 0;
    }

    int comp_count = 0;
    const char *start = path;

    /* Skip leading slash */
    if (start[0] == '/') {
        start++;
    }

    while (*start && comp_count < max_components) {
        /* Find next slash or end */
        const char *end = start;
        while (*end && *end != '/') {
            end++;
        }

        int len = end - start;

        /* Skip empty components (multiple slashes) */
        if (len == 0) {
            start = end + 1;
            continue;
        }

        /* Copy component (max 12 chars for 8.3 filename) */
        if (len > 12) {
            return -1;
        }

        memcpy(components[comp_count], start, len);
        components[comp_count][len] = '\0';

        /* Validate component */
        if (path_validate_component(components[comp_count]) != 0) {
            return -1;
        }

        comp_count++;
        start = end + 1;
    }

    return comp_count;
}

int path_validate_component(const char *component)
{
    if (!component || component[0] == '\0') {
        return -1;
    }

    int len = 0;
    for (int i = 0; component[i] && i < 12; i++) {
        char c = component[i];
        len++;

        /* Only allow alphanumeric, dash, underscore, and dot */
        if (!((c >= 'a' && c <= 'z') ||
              (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') ||
              c == '-' || c == '_' || c == '.')) {
            return -1;
        }
    }

    if (len > 12) {
        return -1;
    }

    return 0;
}

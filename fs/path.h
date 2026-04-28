#ifndef PATH_H
#define PATH_H

#include <stdint.h>

/*
 * Parse a filesystem path and extract components
 * Example: "/documents/notes.txt" -> ["documents", "notes.txt"]
 * Returns number of path components, 0 for root, -1 on error
 */
int path_parse(const char *path, char components[][13], int max_components);

/*
 * Check if a path component is valid
 * Returns 0 if valid, -1 if invalid
 */
int path_validate_component(const char *component);

#endif

#ifndef CCODE_PATH_H
#define CCODE_PATH_H

#include <stdbool.h>

char *ccode_expand_path(const char *path, const char *base_dir);
char *ccode_join_paths(const char *path1, const char *path2);
char *ccode_join_paths_3(const char *path1, const char *path2, const char *path3);
char *ccode_get_dirname(const char *path);
char *ccode_get_basename(const char *path);
char *ccode_get_extension(const char *path);
int ccode_path_is_absolute(const char *path);
char *ccode_path_normalize(const char *path);
char *ccode_path_relative(const char *from, const char *to);
char *ccode_resolve_path(const char *path);
int ccode_contains_path_traversal(const char *path);
char *ccode_normalize_path_for_config(const char *path);
char *ccode_get_home_dir(void);
char *ccode_sanitize_path(const char *name);
char *ccode_sanitize_path_with_hash(const char *name);
char *ccode_to_relative_path(const char *absolute_path);
#ifdef _WIN32
char *ccode_posix_path_to_windows(const char *posix_path);
#endif

#endif

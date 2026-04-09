#ifndef CCODE_FS_H
#define CCODE_FS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

int ccode_file_exists(const char *path);
int ccode_dir_exists(const char *path);

char *ccode_read_file(const char *path, size_t *out_size);
char *ccode_read_file_range(const char *path, long offset, size_t max_bytes, size_t *out_bytes_read, size_t *out_total_size);
char *ccode_read_file_tail(const char *path, size_t max_bytes, size_t *out_bytes_read, size_t *out_total_size);
int ccode_write_file(const char *path, const char *content, size_t size);
int ccode_append_file(const char *path, const char *content, size_t size);

int ccode_mkdir_recursive(const char *path);
int ccode_remove_file(const char *path);
int ccode_remove_dir(const char *path);
int ccode_remove_recursive(const char *path);

char *ccode_get_cwd(void);
int ccode_set_cwd(const char *path);

typedef struct CCodeDirEntry {
    char *name;
    int is_dir;
    int is_file;
} CCodeDirEntry;

CCodeDirEntry *ccode_read_dir(const char *path, int *out_count);
void ccode_free_dir_entries(CCodeDirEntry *entries, int count);
int ccode_is_dir_empty(const char *path);

int ccode_get_file_size(const char *path, uint64_t *out_size);
int ccode_get_file_mtime(const char *path, uint64_t *out_mtime);
int ccode_is_file(const char *path);
int ccode_is_dir(const char *path);
int ccode_is_symlink(const char *path);

char *ccode_realpath(const char *path);
char *ccode_readlink(const char *path);

int ccode_copy_file(const char *src, const char *dest);
int ccode_rename_file(const char *old_path, const char *new_path);

int ccode_create_symlink(const char *target, const char *link_path);

#endif

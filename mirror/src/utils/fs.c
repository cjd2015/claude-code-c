#include "fs.h"
#include "ccode/utils/stddefs.h"

#ifdef _WIN32

#define F_OK 0
#define R_OK 4
#define W_OK 2
#define X_OK 1
#define realpath _fullpath
#define access _access
#define rmdir _rmdir
#define unlink _unlink
#define popen _popen
#define pclose _pclose
#define strdup _strdup
#define mkdir(path, mode) _mkdir(path)
#define lstat stat
#define chdir _chdir
#define getcwd _getcwd
#else

#endif

static int is_dir_path(const char *path) {
    struct stat st;
    if (stat(path, &st) != 0) return 0;
    return S_ISDIR(st.st_mode);
}

static int is_file_path(const char *path) {
    struct stat st;
    if (stat(path, &st) != 0) return 0;
    return S_ISREG(st.st_mode);
}

int ccode_file_exists(const char *path) {
    return access(path, F_OK) == 0;
}

int ccode_dir_exists(const char *path) {
    return is_dir_path(path);
}

char *ccode_read_file(const char *path, size_t *out_size) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return NULL;

    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return NULL;
    }

    long size = ftell(fp);
    if (size < 0) {
        fclose(fp);
        return NULL;
    }

    if (fseek(fp, 0, SEEK_SET) != 0) {
        fclose(fp);
        return NULL;
    }

    char *buffer = (char *)malloc(size + 1);
    if (!buffer) {
        fclose(fp);
        return NULL;
    }

    size_t read_size = fread(buffer, 1, size, fp);
    buffer[read_size] = '\0';
    fclose(fp);

    if (out_size) *out_size = read_size;
    return buffer;
}

int ccode_write_file(const char *path, const char *content, size_t size) {
    FILE *fp = fopen(path, "wb");
    if (!fp) return -1;

    size_t written = fwrite(content, 1, size, fp);
    fclose(fp);

    return (written == size) ? 0 : -1;
}

int ccode_append_file(const char *path, const char *content, size_t size) {
    FILE *fp = fopen(path, "ab");
    if (!fp) return -1;

    size_t written = fwrite(content, 1, size, fp);
    fclose(fp);

    return (written == size) ? 0 : -1;
}

int ccode_mkdir_recursive(const char *path) {
    if (!path || !path[0]) return -1;

    if (is_dir_path(path)) return 0;

    size_t len = strlen(path);
    char *path_copy = (char *)malloc(len + 2);
    if (!path_copy) return -1;

    strcpy(path_copy, path);

#ifdef _WIN32
    char sep = '\\';
#else
    char sep = '/';
#endif

    for (size_t i = 1; path_copy[i]; i++) {
        if (path_copy[i] == '/' || path_copy[i] == '\\') {
            path_copy[i] = '\0';
            if (!is_dir_path(path_copy)) {
#ifdef _WIN32
                if (mkdir(path_copy) != 0 && errno != EEXIST) {
#else
                if (mkdir(path_copy, 0755) != 0 && errno != EEXIST) {
#endif
                    free(path_copy);
                    return -1;
                }
            }
            path_copy[i] = sep;
        }
    }

#ifdef _WIN32
    if (mkdir(path_copy) != 0 && errno != EEXIST) {
#else
    if (mkdir(path_copy, 0755) != 0 && errno != EEXIST) {
#endif
        free(path_copy);
        return -1;
    }

    free(path_copy);
    return 0;
}

int ccode_remove_file(const char *path) {
    return unlink(path);
}

int ccode_remove_dir(const char *path) {
    return rmdir(path);
}

char *ccode_get_cwd(void) {
    static char cwd[1024] = {0};
    if (cwd[0] == '\0') {
#ifdef _WIN32
        if (_getcwd(cwd, sizeof(cwd)) == NULL) {
#else
        if (getcwd(cwd, sizeof(cwd)) == NULL) {
#endif
            return NULL;
        }
    }
    return cwd;
}

int ccode_set_cwd(const char *path) {
    return chdir(path);
}

CCodeDirEntry *ccode_read_dir(const char *path, int *out_count) {
    *out_count = 0;

#ifdef _WIN32
    WIN32_FIND_DATA data;
    HANDLE h = FindFirstFileA(path, &data);
    if (h == INVALID_HANDLE_VALUE) return NULL;

    CCodeDirEntry *entries = NULL;
    int capacity = 32;
    int count = 0;
    entries = (CCodeDirEntry *)malloc(capacity * sizeof(CCodeDirEntry));

    do {
        if (count >= capacity) {
            capacity *= 2;
            CCodeDirEntry *new_entries = (CCodeDirEntry *)realloc(entries, capacity * sizeof(CCodeDirEntry));
            if (!new_entries) {
                for (int i = 0; i < count; i++) free(entries[i].name);
                free(entries);
                FindClose(h);
                return NULL;
            }
            entries = new_entries;
        }

        entries[count].name = strdup(data.cFileName);
        entries[count].is_dir = (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
        entries[count].is_file = (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0;
        count++;
    } while (FindNextFileA(h, &data));

    FindClose(h);
    *out_count = count;
    return entries;

#else
    DIR *dir = opendir(path);
    if (!dir) return NULL;

    CCodeDirEntry *entries = NULL;
    int capacity = 32;
    int count = 0;
    entries = (CCodeDirEntry *)malloc(capacity * sizeof(CCodeDirEntry));

    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL) {
        if (count >= capacity) {
            capacity *= 2;
            CCodeDirEntry *new_entries = (CCodeDirEntry *)realloc(entries, capacity * sizeof(CCodeDirEntry));
            if (!new_entries) {
                for (int i = 0; i < count; i++) free(entries[i].name);
                free(entries);
                closedir(dir);
                return NULL;
            }
            entries = new_entries;
        }

        entries[count].name = strdup(entry->d_name);
        entries[count].is_dir = (entry->d_type == DT_DIR);
        entries[count].is_file = (entry->d_type == DT_REG);
        count++;
    }

    closedir(dir);
    *out_count = count;
    return entries;
#endif
}

void ccode_free_dir_entries(CCodeDirEntry *entries, int count) {
    if (!entries) return;
    for (int i = 0; i < count; i++) {
        free(entries[i].name);
    }
    free(entries);
}

int ccode_get_file_size(const char *path, uint64_t *out_size) {
    struct stat st;
    if (stat(path, &st) != 0) return -1;
    *out_size = (uint64_t)st.st_size;
    return 0;
}

int ccode_is_file(const char *path) {
    return is_file_path(path);
}

int ccode_is_dir(const char *path) {
    return is_dir_path(path);
}

int ccode_is_symlink(const char *path) {
#ifdef _WIN32
    DWORD attrs = GetFileAttributesA(path);
    if (attrs == INVALID_FILE_ATTRIBUTES) return 0;
    return (attrs & FILE_ATTRIBUTE_REPARSE_POINT) != 0;
#else
    struct stat st;
    if (lstat(path, &st) != 0) return 0;
    return S_ISLNK(st.st_mode);
#endif
}

char *ccode_realpath(const char *path) {
    char *resolved = (char *)malloc(1024);
    if (!resolved) return NULL;

    char *result = realpath(path, resolved);
    if (!result) {
        free(resolved);
        return NULL;
    }
    return result;
}

char *ccode_readlink(const char *path) {
#ifdef _WIN32
    return NULL;
#else
    char *buf = (char *)malloc(256);
    if (!buf) return NULL;

    ssize_t len = readlink(path, buf, 255);
    if (len < 0) {
        free(buf);
        return NULL;
    }
    buf[len] = '\0';
    return buf;
#endif
}

int ccode_copy_file(const char *src, const char *dest) {
    FILE *s = fopen(src, "rb");
    if (!s) return -1;

    FILE *d = fopen(dest, "wb");
    if (!d) {
        fclose(s);
        return -1;
    }

    char buffer[8192];
    size_t n;
    while ((n = fread(buffer, 1, sizeof(buffer), s)) > 0) {
        if (fwrite(buffer, 1, n, d) != n) {
            fclose(s);
            fclose(d);
            return -1;
        }
    }

    fclose(s);
    fclose(d);
    return 0;
}

int ccode_rename_file(const char *old_path, const char *new_path) {
    return rename(old_path, new_path);
}

int ccode_create_symlink(const char *target, const char *link_path) {
#ifdef _WIN32
    return CreateSymbolicLinkA(link_path, target, 0) ? 0 : -1;
#else
    return symlink(target, link_path);
#endif
}

char *ccode_read_file_range(const char *path, long offset, size_t max_bytes, size_t *out_bytes_read, size_t *out_total_size) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return NULL;

    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return NULL;
    }

    long total_size = ftell(fp);
    if (total_size < 0) {
        fclose(fp);
        return NULL;
    }

    if (out_total_size) *out_total_size = (size_t)total_size;

    if (offset >= total_size) {
        fclose(fp);
        char *empty = (char *)malloc(1);
        if (!empty) return NULL;
        empty[0] = '\0';
        if (out_bytes_read) *out_bytes_read = 0;
        return empty;
    }

    size_t bytes_to_read = (size_t)(total_size - offset);
    if (bytes_to_read > max_bytes) {
        bytes_to_read = max_bytes;
    }

    if (fseek(fp, offset, SEEK_SET) != 0) {
        fclose(fp);
        return NULL;
    }

    char *buffer = (char *)malloc(bytes_to_read + 1);
    if (!buffer) {
        fclose(fp);
        return NULL;
    }

    size_t bytes_read = fread(buffer, 1, bytes_to_read, fp);
    buffer[bytes_read] = '\0';
    fclose(fp);

    if (out_bytes_read) *out_bytes_read = bytes_read;
    return buffer;
}

char *ccode_read_file_tail(const char *path, size_t max_bytes, size_t *out_bytes_read, size_t *out_total_size) {
    FILE *fp = fopen(path, "rb");
    if (!fp) return NULL;

    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return NULL;
    }

    long total_size = ftell(fp);
    if (total_size < 0) {
        fclose(fp);
        return NULL;
    }

    if (out_total_size) *out_total_size = (size_t)total_size;

    if (total_size == 0) {
        fclose(fp);
        char *empty = (char *)malloc(1);
        if (!empty) return NULL;
        empty[0] = '\0';
        if (out_bytes_read) *out_bytes_read = 0;
        return empty;
    }

    long offset = total_size - (long)max_bytes;
    if (offset < 0) offset = 0;
    size_t bytes_to_read = (size_t)(total_size - offset);

    if (fseek(fp, offset, SEEK_SET) != 0) {
        fclose(fp);
        return NULL;
    }

    char *buffer = (char *)malloc(bytes_to_read + 1);
    if (!buffer) {
        fclose(fp);
        return NULL;
    }

    size_t bytes_read = fread(buffer, 1, bytes_to_read, fp);
    buffer[bytes_read] = '\0';
    fclose(fp);

    if (out_bytes_read) *out_bytes_read = bytes_read;
    return buffer;
}

int ccode_get_file_mtime(const char *path, uint64_t *out_mtime) {
    struct stat st;
    if (stat(path, &st) != 0) return -1;
#ifdef _WIN32
    *out_mtime = (uint64_t)st.st_mtime;
#else
    *out_mtime = (uint64_t)st.st_mtime;
#endif
    return 0;
}

int ccode_is_dir_empty(const char *path) {
    int count = 0;
    CCodeDirEntry *entries = ccode_read_dir(path, &count);
    if (!entries) return 1;
    ccode_free_dir_entries(entries, count);
    return count == 0;
}

static int remove_dir_recursive_internal(const char *path) {
    struct stat st;
    if (lstat(path, &st) != 0) {
        if (errno == ENOENT) return 0;
        return -1;
    }

    if (S_ISDIR(st.st_mode)) {
        int count = 0;
        CCodeDirEntry *entries = ccode_read_dir(path, &count);
        if (!entries) return -1;

        for (int i = 0; i < count; i++) {
            if (strcmp(entries[i].name, ".") == 0 || strcmp(entries[i].name, "..") == 0) {
                continue;
            }

            size_t path_len = strlen(path);
            size_t name_len = strlen(entries[i].name);
            char *child_path = (char *)malloc(path_len + 1 + name_len + 1);
            if (!child_path) {
                ccode_free_dir_entries(entries, count);
                return -1;
            }

#ifdef _WIN32
            sprintf(child_path, "%s\\%s", path, entries[i].name);
#else
            sprintf(child_path, "%s/%s", path, entries[i].name);
#endif

            if (remove_dir_recursive_internal(child_path) != 0) {
                free(child_path);
                ccode_free_dir_entries(entries, count);
                return -1;
            }
            free(child_path);
        }

        ccode_free_dir_entries(entries, count);
        return rmdir(path);
    } else {
        return unlink(path);
    }
}

int ccode_remove_recursive(const char *path) {
    if (!path || !path[0]) return -1;
    return remove_dir_recursive_internal(path);
}

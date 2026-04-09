#include "path.h"
#include "fs.h"
#include "ccode/utils/stddefs.h"

#ifdef _WIN32

#else

#endif

static char *strdup_safe(const char *s) {
    if (!s) return NULL;
    size_t len = strlen(s);
    char *d = (char *)malloc(len + 1);
    if (d) {
        memcpy(d, s, len + 1);
    }
    return d;
}

static char *strndup_safe(const char *s, size_t n) {
    if (!s) return NULL;
    size_t len = strlen(s);
    if (len > n) len = n;
    char *d = (char *)malloc(len + 1);
    if (d) {
        memcpy(d, s, len);
        d[len] = '\0';
    }
    return d;
}

char *ccode_get_home_dir(void) {
#ifdef _WIN32
    static char home_dir[512] = {0};
    if (home_dir[0] == '\0') {
        const char *userprofile = getenv("USERPROFILE");
        if (userprofile) {
            strncpy(home_dir, userprofile, sizeof(home_dir) - 1);
        }
    }
    return home_dir[0] ? home_dir : NULL;
#else
    struct passwd *pw = getpwuid(getuid());
    return pw ? pw->pw_dir : NULL;
#endif
}

char *ccode_expand_path(const char *path, const char *base_dir) {
    if (!path) return NULL;

    const char *trimmed = path;
    while (*trimmed == ' ' || *trimmed == '\t') trimmed++;

    if (!trimmed[0]) {
        return ccode_path_normalize(base_dir ? base_dir : ccode_get_cwd());
    }

    if (trimmed[0] == '~' && trimmed[1] == '\0') {
        return strdup_safe(ccode_get_home_dir());
    }

    if (trimmed[0] == '~' && trimmed[1] == '/') {
        const char *home = ccode_get_home_dir();
        if (!home) return NULL;
        size_t home_len = strlen(home);
        size_t path_len = strlen(trimmed + 1);
        char *result = (char *)malloc(home_len + path_len + 1);
        if (result) {
            memcpy(result, home, home_len);
            memcpy(result + home_len, trimmed + 1, path_len + 1);
        }
        return result;
    }

    if (ccode_path_is_absolute(trimmed)) {
        return ccode_path_normalize(trimmed);
    }

    const char *base = base_dir ? base_dir : ccode_get_cwd();
    if (!base) return NULL;

    return ccode_join_paths(base, trimmed);
}

char *ccode_join_paths(const char *path1, const char *path2) {
    if (!path1) return strdup_safe(path2);
    if (!path2) return strdup_safe(path1);

    size_t len1 = strlen(path1);
    char sep = '/';

#ifdef _WIN32
    sep = '\\';
#endif

    int needs_sep = (len1 > 0 && path1[len1 - 1] != '/' && path1[len1 - 1] != '\\');

    size_t len2 = strlen(path2);
    char *result = (char *)malloc(len1 + len2 + (needs_sep ? 1 : 0) + 1);
    if (!result) return NULL;

    memcpy(result, path1, len1);
    if (needs_sep) {
        result[len1] = sep;
        len1++;
    }
    memcpy(result + len1, path2, len2 + 1);

    return ccode_path_normalize(result);
}

char *ccode_join_paths_3(const char *path1, const char *path2, const char *path3) {
    char *tmp = ccode_join_paths(path1, path2);
    if (!tmp) return NULL;

    char *result = ccode_join_paths(tmp, path3);
    free(tmp);
    return result;
}

char *ccode_get_dirname(const char *path) {
    if (!path) return NULL;

    const char *end = path + strlen(path) - 1;
    while (end > path && (*end == '/' || *end == '\\')) end--;

    if (end <= path) {
        char *result = (char *)malloc(2);
        result[0] = '.';
        result[1] = '\0';
        return result;
    }

    const char *sep = strrchr(path, '/');
    const char *bsep = strrchr(path, '\\');
    if (bsep > sep) sep = bsep;

    if (!sep || sep == path) {
        char *result = (char *)malloc(2);
        result[0] = '.';
        result[1] = '\0';
        return result;
    }

    return strndup_safe(path, sep - path);
}

char *ccode_get_basename(const char *path) {
    if (!path) return NULL;

    const char *sep = strrchr(path, '/');
    const char *bsep = strrchr(path, '\\');
    if (bsep > sep) sep = bsep;

    const char *base = sep ? sep + 1 : path;
    return strdup_safe(base);
}

char *ccode_get_extension(const char *path) {
    if (!path) return NULL;

    char *base = ccode_get_basename(path);
    if (!base) return NULL;

    char *dot = strrchr(base, '.');
    if (!dot || dot == base) {
        free(base);
        return NULL;
    }

    return strdup_safe(dot + 1);
}

int ccode_path_is_absolute(const char *path) {
    if (!path) return 0;

#ifdef _WIN32
    if (path[0] == '\\' || path[0] == '/') return 1;
    if (isalpha(path[0]) && path[1] == ':') return 1;
    return 0;
#else
    return path[0] == '/';
#endif
}

char *ccode_path_normalize(const char *path) {
    if (!path) return NULL;

    char *result = (char *)malloc(strlen(path) + 1);
    if (!result) return NULL;

    const char *src = path;
    char *dst = result;
    int has_root = 0;

#ifdef _WIN32
    if (isalpha(src[0]) && src[1] == ':') {
        *dst++ = *src++;
        *dst++ = *src++;
        has_root = 1;
    } else if (src[0] == '/' || src[0] == '\\') {
        *dst++ = '\\';
        src++;
        has_root = 1;
    }
#else
    if (src[0] == '/') {
        *dst++ = '/';
        src++;
        has_root = 1;
    }
#endif

    while (*src) {
        if ((src[0] == '/' || src[0] == '\\') && (src[1] == '/' || src[1] == '\\')) {
            src++;
            continue;
        }

        if (src[0] == '.' && src[1] == '.' && (src[2] == '/' || src[2] == '\\' || src[2] == '\0')) {
            if (!has_root) {
                if (dst > result && dst[-1] != '/') {
                    while (dst > result && dst[-1] != '/' && dst[-1] != '\\') dst--;
                }
                if (dst > result && (dst[-1] == '/' || dst[-1] == '\\')) dst--;
            }
            src += 2;
            if (src[0]) src++;
            continue;
        }

        if (src[0] == '.' && (src[1] == '/' || src[1] == '\\' || src[1] == '\0')) {
            src += src[1] ? 2 : 1;
            continue;
        }

        if (dst > result && dst[-1] != '/' && dst[-1] != '\\') {
            *dst++ = '/';
        }
        *dst++ = *src++;
    }

    *dst = '\0';

    if (result[0] == '\0') {
        free(result);
        return strdup_safe(".");
    }

    return result;
}

char *ccode_path_relative(const char *from, const char *to) {
    if (!from || !to) return NULL;

    char *abs_from = ccode_resolve_path(from);
    char *abs_to = ccode_resolve_path(to);

    if (!abs_from || !abs_to) {
        free(abs_from);
        free(abs_to);
        return strdup_safe(to);
    }

    char *from_ptr = abs_from;
    char *to_ptr = abs_to;

#ifdef _WIN32
    while (tolower(*from_ptr) == tolower(*to_ptr)) {
        if (*from_ptr == '\0') break;
        from_ptr++;
        to_ptr++;
    }
#else
    while (*from_ptr == *to_ptr) {
        if (*from_ptr == '\0') break;
        from_ptr++;
        to_ptr++;
    }
#endif

    free(abs_from);

    if (*to_ptr == '\0' && (*(to_ptr - 1) == '/' || *(to_ptr - 1) == '\\')) {
        to_ptr--;
    }

    int dotdot_count = 0;
    const char *p = to_ptr;
    while (*p) {
        if (*p == '/' || *p == '\\') dotdot_count++;
        p++;
    }

    size_t result_len = dotdot_count * 3 + strlen(to_ptr) + 1;
    char *result = (char *)malloc(result_len);
    if (!result) {
        free(abs_to);
        return NULL;
    }

    char *r = result;
    for (int i = 0; i < dotdot_count; i++) {
        memcpy(r, "..", 2);
        r += 2;
        *r++ = '/';
    }

    if (to_ptr[0] != '\0') {
        if (dotdot_count > 0 && to_ptr[-1] != '/') {
            to_ptr--;
        }
        strcpy(r, to_ptr);
    } else if (r > result && r[-1] == '/') {
        r[-1] = '\0';
    } else {
        *r = '\0';
    }

    free(abs_to);
    return result;
}

char *ccode_resolve_path(const char *path) {
    if (!path) return NULL;

    if (ccode_path_is_absolute(path)) {
        return ccode_path_normalize(path);
    }

    const char *cwd = ccode_get_cwd();
    if (!cwd) return NULL;

    char *joined = ccode_join_paths(cwd, path);
    if (!joined) return NULL;

    char *resolved = ccode_path_normalize(joined);
    free(joined);
    return resolved;
}

int ccode_contains_path_traversal(const char *path) {
    if (!path) return 0;

    const char *p = path;
    int prev_was_sep = 0;

    while (*p) {
        if (*p == '/' || *p == '\\') {
            if (prev_was_sep && p[1] == '.' && p[2] == '.') {
                return 1;
            }
            prev_was_sep = 1;
        } else {
            prev_was_sep = 0;
        }
        p++;
    }

    if (p > path + 2 && p[-1] == '.' && p[-2] == '.') {
        return 1;
    }

    return 0;
}

char *ccode_normalize_path_for_config(const char *path) {
    if (!path) return NULL;

    char *normalized = ccode_path_normalize(path);
    if (!normalized) return NULL;

    char *result = normalized;
    while (*result) {
        if (*result == '\\') *result = '/';
        result++;
    }

    return normalized;
}

static unsigned int ccode_djb2_hash(const char *str) {
    unsigned int hash = 5381;
    int c;
    while ((c = *str++)) {
        hash = ((hash << 5) + hash) + c;
    }
    return hash;
}

char *ccode_sanitize_path(const char *name) {
    if (!name) return NULL;

    const char *src = name;
    char *sanitized = (char *)malloc(strlen(name) + 1);
    if (!sanitized) return NULL;

    char *dst = sanitized;
    while (*src) {
        if ((*src >= 'a' && *src <= 'z') ||
            (*src >= 'A' && *src <= 'Z') ||
            (*src >= '0' && *src <= '9')) {
            *dst++ = *src;
        } else {
            *dst++ = '-';
        }
        src++;
    }
    *dst = '\0';

    return sanitized;
}

char *ccode_sanitize_path_with_hash(const char *name) {
    if (!name) return NULL;

    char *sanitized = ccode_sanitize_path(name);
    if (!sanitized) return NULL;

    if (strlen(sanitized) <= 200) {
        return sanitized;
    }

    char hash_str[16];
    unsigned int h = ccode_djb2_hash(name);
    snprintf(hash_str, sizeof(hash_str), "%x", h);

    size_t new_len = 200 + 1 + strlen(hash_str) + 1;
    char *result = (char *)malloc(new_len);
    if (!result) {
        free(sanitized);
        return NULL;
    }

    memcpy(result, sanitized, 200);
    result[200] = '-';
    strcpy(result + 201, hash_str);

    free(sanitized);
    return result;
}

char *ccode_to_relative_path(const char *absolute_path) {
    if (!absolute_path) return NULL;

    const char *cwd = ccode_get_cwd();
    if (!cwd) return NULL;

    char *rel = ccode_path_relative(cwd, absolute_path);
    if (!rel) return NULL;

    if (rel[0] == '.' && rel[1] == '.' && (rel[2] == '/' || rel[2] == '\\' || rel[2] == '\0')) {
        free(rel);
        return strdup_safe(absolute_path);
    }

    return rel;
}

#ifdef _WIN32
char *ccode_posix_path_to_windows(const char *posix_path) {
    if (!posix_path || posix_path[0] != '/') return NULL;
    if (!isalpha(posix_path[1]) || posix_path[2] != '/') return NULL;

    char drive = (char)toupper(posix_path[1]);
    const char *rest = posix_path + 3;
    size_t rest_len = strlen(rest);

    char *result = (char *)malloc(3 + rest_len + 1);
    if (!result) return NULL;

    result[0] = drive;
    result[1] = ':';
    result[2] = '\\';
    memcpy(result + 3, rest, rest_len + 1);

    return ccode_path_normalize(result);
}
#endif

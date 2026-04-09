#include "string.h"
#include "ccode/utils/stddefs.h"

char *ccode_str_trim_new(const char *str) {
    if (str == NULL) return NULL;
    while (*str && (*str == ' ' || *str == '\t' || *str == '\n' || *str == '\r')) str++;
    const char *end = str + strlen(str);
    while (end > str && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\n' || end[-1] == '\r')) end--;
    size_t len = (size_t)(end - str);
    char *result = (char *)malloc(len + 1);
    if (result != NULL) {
        memcpy(result, str, len);
        result[len] = '\0';
    }
    return result;
}

int ccode_str_trim_inplace(char *str) {
    if (str == NULL) return -1;
    char *start = str;
    while (*start && (*start == ' ' || *start == '\t' || *start == '\n' || *start == '\r')) start++;
    char *end = str + strlen(str);
    while (end > start && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\n' || end[-1] == '\r')) end--;
    size_t len = (size_t)(end - start);
    if (start != str) memmove(str, start, len);
    str[len] = '\0';
    return 0;
}

char *ccode_strdup(const char *str) {
    if (str == NULL) return NULL;
    size_t len = strlen(str);
    char *result = (char *)malloc(len + 1);
    if (result != NULL) {
        memcpy(result, str, len + 1);
    }
    return result;
}

char *ccode_strndup(const char *str, size_t n) {
    if (str == NULL) return NULL;
    size_t len = strlen(str);
    if (len > n) len = n;
    char *result = (char *)malloc(len + 1);
    if (result != NULL) {
        memcpy(result, str, len);
        result[len] = '\0';
    }
    return result;
}

int ccode_str_starts_with(const char *str, const char *prefix) {
    if (str == NULL || prefix == NULL) return 0;
    size_t prefix_len = strlen(prefix);
    size_t str_len = strlen(str);
    if (prefix_len > str_len) return 0;
    return strncmp(str, prefix, prefix_len) == 0;
}

int ccode_str_ends_with(const char *str, const char *suffix) {
    if (str == NULL || suffix == NULL) return 0;
    size_t suffix_len = strlen(suffix);
    size_t str_len = strlen(str);
    if (suffix_len > str_len) return 0;
    return strcmp(str + str_len - suffix_len, suffix) == 0;
}

char *ccode_str_to_upper(const char *str) {
    if (str == NULL) return NULL;
    size_t len = strlen(str);
    char *result = (char *)malloc(len + 1);
    if (result != NULL) {
        for (size_t i = 0; i <= len; i++) {
            result[i] = (char)toupper((unsigned char)str[i]);
        }
    }
    return result;
}

char *ccode_str_to_lower(const char *str) {
    if (str == NULL) return NULL;
    size_t len = strlen(str);
    char *result = (char *)malloc(len + 1);
    if (result != NULL) {
        for (size_t i = 0; i <= len; i++) {
            result[i] = (char)tolower((unsigned char)str[i]);
        }
    }
    return result;
}

char *ccode_str_capitalize(const char *str) {
    if (str == NULL || str[0] == '\0') return NULL;
    size_t len = strlen(str);
    char *result = (char *)malloc(len + 1);
    if (result != NULL) {
        result[0] = (char)toupper((unsigned char)str[0]);
        for (size_t i = 1; i <= len; i++) {
            result[i] = str[i];
        }
    }
    return result;
}

char **ccode_str_split(const char *str, char delimiter, size_t *count) {
    if (str == NULL || count == NULL) return NULL;
    *count = 0;
    
    size_t len = strlen(str);
    size_t parts = 1;
    for (size_t i = 0; i < len; i++) {
        if (str[i] == delimiter) parts++;
    }
    
    char **result = (char **)calloc(parts, sizeof(char *));
    if (result == NULL) return NULL;
    
    size_t idx = 0;
    const char *start = str;
    for (size_t i = 0; i <= len; i++) {
        if (str[i] == delimiter || str[i] == '\0') {
            size_t part_len = (size_t)(str + i - start);
            if (part_len > 0) {
                result[idx] = (char *)malloc(part_len + 1);
                if (result[idx] != NULL) {
                    memcpy(result[idx], start, part_len);
                    result[idx][part_len] = '\0';
                }
            } else {
                result[idx] = ccode_strdup("");
            }
            idx++;
            start = str + i + 1;
        }
    }
    
    *count = parts;
    return result;
}

void ccode_str_free_split(char **parts, size_t count) {
    if (parts == NULL) return;
    for (size_t i = 0; i < count; i++) {
        free(parts[i]);
    }
    free(parts);
}

char *ccode_str_join(const char **parts, size_t count, const char *delimiter) {
    if (parts == NULL || delimiter == NULL) return NULL;
    
    size_t delim_len = strlen(delimiter);
    size_t total_len = 0;
    
    for (size_t i = 0; i < count; i++) {
        if (parts[i] != NULL) {
            total_len += strlen(parts[i]);
            if (i < count - 1) total_len += delim_len;
        }
    }
    
    char *result = (char *)malloc(total_len + 1);
    if (result == NULL) return NULL;
    
    char *dst = result;
    for (size_t i = 0; i < count; i++) {
        if (parts[i] != NULL && parts[i][0] != '\0') {
            size_t part_len = strlen(parts[i]);
            memcpy(dst, parts[i], part_len);
            dst += part_len;
            if (i < count - 1) {
                memcpy(dst, delimiter, delim_len);
                dst += delim_len;
            }
        }
    }
    *dst = '\0';
    
    return result;
}

static char *ccode_str_replace_impl(const char *str, const char *old, const char *new_str, int all) {
    if (str == NULL || old == NULL || new_str == NULL) return NULL;
    
    size_t old_len = strlen(old);
    if (old_len == 0) return ccode_strdup(str);
    
    size_t new_len = strlen(new_str);
    size_t str_len = strlen(str);
    
    size_t count = 0;
    const char *p = str;
    while ((p = strstr(p, old)) != NULL) {
        count++;
        p += old_len;
        if (!all) break;
    }
    
    if (count == 0) return ccode_strdup(str);
    
    size_t result_len = str_len + count * (new_len - old_len);
    char *result = (char *)malloc(result_len + 1);
    if (result == NULL) return NULL;
    
    char *dst = result;
    const char *src = str;
    while (*src != '\0') {
        const char *match = strstr(src, old);
        if (match == NULL) {
            strcpy(dst, src);
            break;
        }
        size_t prefix_len = (size_t)(match - src);
        memcpy(dst, src, prefix_len);
        dst += prefix_len;
        memcpy(dst, new_str, new_len);
        dst += new_len;
        src = match + old_len;
        if (!all) {
            strcpy(dst, src);
            dst += strlen(src);
            break;
        }
    }
    *dst = '\0';
    
    return result;
}

char *ccode_str_replace(const char *str, const char *old, const char *new_str) {
    return ccode_str_replace_impl(str, old, new_str, 0);
}

char *ccode_str_replace_all(const char *str, const char *old, const char *new_str) {
    return ccode_str_replace_impl(str, old, new_str, 1);
}

char *ccode_str_escape_shell(const char *str) {
    if (str == NULL) return NULL;
    
    size_t len = strlen(str);
    size_t extra = 0;
    for (size_t i = 0; i < len; i++) {
        if (str[i] == '\'' || str[i] == '!' || str[i] == '$' || str[i] == '`') {
            extra += 2;
        }
    }
    
    char *result = (char *)malloc(len + extra + 3);
    if (result == NULL) return NULL;
    
    result[0] = '\'';
    size_t dst = 1;
    for (size_t i = 0; i < len; i++) {
        if (str[i] == '\'') {
            result[dst++] = '\'';
            result[dst++] = '\\';
            result[dst++] = '\'';
            result[dst++] = '\'';
        } else {
            result[dst++] = str[i];
        }
    }
    result[dst++] = '\'';
    result[dst] = '\0';
    
    return result;
}

char *ccode_str_escape_json(const char *str) {
    if (str == NULL) return NULL;
    
    size_t len = strlen(str);
    size_t extra = 0;
    for (size_t i = 0; i < len; i++) {
        if (str[i] == '"' || str[i] == '\\' || str[i] == '\n' || str[i] == '\r' || str[i] == '\t') {
            extra++;
        }
    }
    
    char *result = (char *)malloc(len + extra + 1);
    if (result == NULL) return NULL;
    
    size_t dst = 0;
    for (size_t i = 0; i < len; i++) {
        char c = str[i];
        if (c == '"') {
            result[dst++] = '\\';
            result[dst++] = '"';
        } else if (c == '\\') {
            result[dst++] = '\\';
            result[dst++] = '\\';
        } else if (c == '\n') {
            result[dst++] = '\\';
            result[dst++] = 'n';
        } else if (c == '\r') {
            result[dst++] = '\\';
            result[dst++] = 'r';
        } else if (c == '\t') {
            result[dst++] = '\\';
            result[dst++] = 't';
        } else {
            result[dst++] = c;
        }
    }
    result[dst] = '\0';
    
    return result;
}

char *ccode_str_template(const char *tmpl, const char *(*get_var)(const char *key, void *ctx), void *ctx) {
    if (tmpl == NULL || get_var == NULL) return NULL;
    
    size_t tpl_len = strlen(tmpl);
    size_t result_capacity = tpl_len + 1;
    char *result = (char *)malloc(result_capacity);
    if (result == NULL) return NULL;
    
    result[0] = '\0';
    size_t result_len = 0;
    
    const char *p = tmpl;
    while (*p != '\0') {
        if (*p == '$' && *(p + 1) == '{') {
            const char *start = p + 2;
            const char *end = strchr(start, '}');
            if (end == NULL) {
                result[result_len++] = *p++;
                continue;
            }
            
            size_t key_len = (size_t)(end - start);
            char *key = (char *)malloc(key_len + 1);
            if (key != NULL) {
                memcpy(key, start, key_len);
                key[key_len] = '\0';
                
                const char *value = get_var(key, ctx);
                free(key);
                
                if (value != NULL) {
                    size_t value_len = strlen(value);
                    size_t new_result_len = result_len + value_len;
                    if (new_result_len + 1 > result_capacity) {
                        result_capacity = new_result_len + 1;
                        char *new_result = (char *)realloc(result, result_capacity);
                        if (new_result == NULL) {
                            free(result);
                            return NULL;
                        }
                        result = new_result;
                    }
                    memcpy(result + result_len, value, value_len);
                    result_len += value_len;
                }
            }
            p = end + 1;
        } else {
            if (result_len + 2 > result_capacity) {
                result_capacity *= 2;
                char *new_result = (char *)realloc(result, result_capacity);
                if (new_result == NULL) {
                    free(result);
                    return NULL;
                }
                result = new_result;
            }
            result[result_len++] = *p++;
        }
    }
    
    result[result_len] = '\0';
    return result;
}

size_t ccode_str_count(const char *str, char c) {
    if (str == NULL) return 0;
    size_t count = 0;
    const char *p = str;
    while ((p = strchr(p, c)) != NULL) {
        count++;
        p++;
    }
    return count;
}

char *ccode_str_repeat(const char *str, int count) {
    if (str == NULL || count <= 0) return NULL;
    
    size_t str_len = strlen(str);
    size_t result_len = str_len * (size_t)count;
    char *result = (char *)malloc(result_len + 1);
    if (result == NULL) return NULL;
    
    for (int i = 0; i < count; i++) {
        memcpy(result + i * str_len, str, str_len);
    }
    result[result_len] = '\0';
    
    return result;
}

int ccode_str_contains(const char *haystack, const char *needle) {
    if (haystack == NULL || needle == NULL) return 0;
    return strstr(haystack, needle) != NULL;
}

char *ccode_str_substring(const char *str, size_t start, size_t len) {
    if (str == NULL) return NULL;
    size_t str_len = strlen(str);
    if (start >= str_len) return ccode_strdup("");
    if (start + len > str_len) len = str_len - start;
    
    char *result = (char *)malloc(len + 1);
    if (result != NULL) {
        memcpy(result, str + start, len);
        result[len] = '\0';
    }
    return result;
}

char *ccode_str_strip_prefix(const char *str, const char *prefix) {
    if (str == NULL || prefix == NULL) return ccode_strdup(str);
    size_t prefix_len = strlen(prefix);
    if (strlen(str) >= prefix_len && strncmp(str, prefix, prefix_len) == 0) {
        return ccode_strdup(str + prefix_len);
    }
    return ccode_strdup(str);
}

char *ccode_str_strip_suffix(const char *str, const char *suffix) {
    if (str == NULL || suffix == NULL) return ccode_strdup(str);
    size_t str_len = strlen(str);
    size_t suffix_len = strlen(suffix);
    if (str_len >= suffix_len && strcmp(str + str_len - suffix_len, suffix) == 0) {
        return ccode_strndup(str, str_len - suffix_len);
    }
    return ccode_strdup(str);
}

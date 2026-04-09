#define _GNU_SOURCE
#include "error.h"
#include "ccode/utils/stddefs.h"

CCodeError *ccode_error_create(const char *message) {
    if (!message) message = "";
    CCodeError *err = calloc(1, sizeof(CCodeError));
    if (!err) return NULL;
    err->message = strdup(message);
    err->name = strdup("Error");
    return err;
}

void ccode_error_free(CCodeError *err) {
    if (!err) return;
    free(err->message);
    free(err->name);
    free(err->stack);
    if (err->cause) ccode_error_free(err->cause);
    free(err);
}

ShellError *ccode_shell_error_create(const char *stdout_str, const char *stderr_str, int code, bool interrupted) {
    ShellError *err = calloc(1, sizeof(ShellError));
    if (!err) return NULL;
    err->stdout_output = stdout_str ? strdup(stdout_str) : strdup("");
    err->stderr_output = stderr_str ? strdup(stderr_str) : strdup("");
    err->code = code;
    err->interrupted = interrupted;
    err->message = strdup("Shell command failed");
    err->name = strdup("ShellError");
    return err;
}

void ccode_shell_error_free(ShellError *err) {
    if (!err) return;
    free(err->message);
    free(err->name);
    free(err->stdout_output);
    free(err->stderr_output);
    free(err);
}

ConfigParseError *ccode_config_parse_error_create(const char *message, const char *file_path, void *default_config) {
    ConfigParseError *err = calloc(1, sizeof(ConfigParseError));
    if (!err) return NULL;
    err->message = message ? strdup(message) : strdup("");
    err->name = strdup("ConfigParseError");
    err->file_path = file_path ? strdup(file_path) : NULL;
    err->default_config = default_config;
    return err;
}

void ccode_config_parse_error_free(ConfigParseError *err) {
    if (!err) return;
    free(err->message);
    free(err->name);
    free(err->file_path);
    free(err);
}

TelemetrySafeError *ccode_telemetry_safe_error_create(const char *message, const char *telemetry_message) {
    TelemetrySafeError *err = calloc(1, sizeof(TelemetrySafeError));
    if (!err) return NULL;
    err->message = message ? strdup(message) : strdup("");
    err->name = strdup("TelemetrySafeError");
    err->telemetry_message = telemetry_message ? strdup(telemetry_message) : strdup(message ? message : "");
    return err;
}

void ccode_telemetry_safe_error_free(TelemetrySafeError *err) {
    if (!err) return;
    free(err->message);
    free(err->name);
    free(err->telemetry_message);
    free(err);
}

bool ccode_is_abort_error(void *e) {
    if (!e) return false;
    CCodeError *err = (CCodeError *)e;
    if (err->name && strcmp(err->name, "AbortError") == 0) return true;
    if (err->name && strcmp(err->name, "APIUserAbortError") == 0) return true;
    return false;
}

bool ccode_has_exact_error_message(void *e, const char *message) {
    if (!e || !message) return false;
    CCodeError *err = (CCodeError *)e;
    return err->message && strcmp(err->message, message) == 0;
}

char *ccode_error_message(void *e) {
    if (!e) return strdup("");
    CCodeError *err = (CCodeError *)e;
    return strdup(err->message ? err->message : "");
}

char *ccode_get_errno_code(void *e) {
    if (!e) return NULL;
    CCodeError *err = (CCodeError *)e;
    if (!err->message) return NULL;
    if (strstr(err->message, "ENOENT") != NULL) return strdup("ENOENT");
    if (strstr(err->message, "EACCES") != NULL) return strdup("EACCES");
    if (strstr(err->message, "EPERM") != NULL) return strdup("EPERM");
    if (strstr(err->message, "ENOTDIR") != NULL) return strdup("ENOTDIR");
    if (strstr(err->message, "ELOOP") != NULL) return strdup("ELOOP");
    if (strstr(err->message, "ECONNREFUSED") != NULL) return strdup("ECONNREFUSED");
    if (strstr(err->message, "ENOTFOUND") != NULL) return strdup("ENOTFOUND");
    if (strstr(err->message, "ECONNABORTED") != NULL) return strdup("ECONNABORTED");
    return NULL;
}

bool ccode_is_enoent(void *e) {
    char *code = ccode_get_errno_code(e);
    if (!code) return false;
    bool result = strcmp(code, "ENOENT") == 0;
    free(code);
    return result;
}

char *ccode_get_errno_path(void *e) {
    if (!e) return NULL;
    CCodeError *err = (CCodeError *)e;
    if (!err->message) return NULL;
    const char *path_prefix = "ENOENT: no such file or directory, ";
    const char *p = strstr(err->message, path_prefix);
    if (p) {
        p += strlen(path_prefix);
        size_t len = strcspn(p, "\0");
        char *result = malloc(len + 1);
        if (result) {
            strncpy(result, p, len);
            result[len] = '\0';
            return result;
        }
    }
    return NULL;
}

char *ccode_short_error_stack(void *e, int max_frames) {
    if (!e) return strdup("");
    CCodeError *err = (CCodeError *)e;
    if (!err->stack) return strdup(err->message ? err->message : "");

    char *line_buf = NULL;
    size_t line_cap = 0;
    int line_len;
    int frame_count = 0;
    size_t result_len = 0;
    char *result = malloc(256);
    if (!result) return NULL;
    result[0] = '\0';

    char *stack_copy = strdup(err->stack);
    char *line = strtok(stack_copy, "\n");
    
    if (line) {
        size_t len = strlen(line);
        result_len = len + 1;
        result = realloc(result, result_len + 1);
        if (result) strcpy(result, line);
    }

    while ((line = strtok(NULL, "\n")) != NULL) {
        if (strncmp(line, "    at ", 7) == 0) {
            frame_count++;
            if (frame_count > max_frames) break;
        }
        size_t len = strlen(line);
        result = realloc(result, result_len + len + 2);
        if (result) {
            result[result_len] = '\n';
            strcpy(result + result_len + 1, line);
            result_len += len + 1;
        }
    }

    free(stack_copy);
    return result;
}

bool ccode_is_fs_inaccessible(void *e) {
    if (!e) return false;
    char *code = ccode_get_errno_code(e);
    if (!code) return false;
    bool result = (strcmp(code, "ENOENT") == 0 ||
                   strcmp(code, "EACCES") == 0 ||
                   strcmp(code, "EPERM") == 0 ||
                   strcmp(code, "ENOTDIR") == 0 ||
                   strcmp(code, "ELOOP") == 0);
    free(code);
    return result;
}

CCodeAxiosErrorInfo ccode_classify_axios_error(void *e) {
    CCodeAxiosErrorInfo info = { .kind = CCODE_AXIOS_ERROR_KIND_OTHER, .status = 0, .message = NULL };
    if (!e) return info;

    CCodeError *err = (CCodeError *)e;
    info.message = strdup(err->message ? err->message : "");

    char *code = ccode_get_errno_code(e);
    if (code) {
        if (strcmp(code, "ECONNABORTED") == 0) {
            info.kind = CCODE_AXIOS_ERROR_KIND_TIMEOUT;
        } else if (strcmp(code, "ECONNREFUSED") == 0 || strcmp(code, "ENOTFOUND") == 0) {
            info.kind = CCODE_AXIOS_ERROR_KIND_NETWORK;
        }
        free(code);
    }

    return info;
}

void ccode_axios_error_info_free(CCodeAxiosErrorInfo *info) {
    if (!info) return;
    free(info->message);
    info->message = NULL;
}

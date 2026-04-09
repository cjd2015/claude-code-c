#ifndef CCODE_ERROR_H
#define CCODE_ERROR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct CCodeError {
    char *message;
    char *name;
    struct CCodeError *cause;
    char *stack;
} CCodeError;

typedef struct ShellError {
    char *message;
    char *name;
    char *stdout_output;
    char *stderr_output;
    int code;
    bool interrupted;
} ShellError;

typedef struct ConfigParseError {
    char *message;
    char *name;
    char *file_path;
    void *default_config;
} ConfigParseError;

typedef struct TelemetrySafeError {
    char *message;
    char *name;
    char *telemetry_message;
} TelemetrySafeError;

CCodeError *ccode_error_create(const char *message);
void ccode_error_free(CCodeError *err);

ShellError *ccode_shell_error_create(const char *stdout_str, const char *stderr_str, int code, bool interrupted);
void ccode_shell_error_free(ShellError *err);

ConfigParseError *ccode_config_parse_error_create(const char *message, const char *file_path, void *default_config);
void ccode_config_parse_error_free(ConfigParseError *err);

TelemetrySafeError *ccode_telemetry_safe_error_create(const char *message, const char *telemetry_message);
void ccode_telemetry_safe_error_free(TelemetrySafeError *err);

bool ccode_is_abort_error(void *e);
bool ccode_has_exact_error_message(void *e, const char *message);
char *ccode_error_message(void *e);
char *ccode_get_errno_code(void *e);
bool ccode_is_enoent(void *e);
char *ccode_get_errno_path(void *e);
char *ccode_short_error_stack(void *e, int max_frames);
bool ccode_is_fs_inaccessible(void *e);

typedef enum {
    CCODE_AXIOS_ERROR_KIND_AUTH,
    CCODE_AXIOS_ERROR_KIND_TIMEOUT,
    CCODE_AXIOS_ERROR_KIND_NETWORK,
    CCODE_AXIOS_ERROR_KIND_HTTP,
    CCODE_AXIOS_ERROR_KIND_OTHER
} CCodeAxiosErrorKind;

typedef struct {
    CCodeAxiosErrorKind kind;
    int status;
    char *message;
} CCodeAxiosErrorInfo;

CCodeAxiosErrorInfo ccode_classify_axios_error(void *e);
void ccode_axios_error_info_free(CCodeAxiosErrorInfo *info);

#endif

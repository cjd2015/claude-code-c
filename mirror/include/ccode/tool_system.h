#ifndef CCODE_TOOL_SYSTEM_H
#define CCODE_TOOL_SYSTEM_H

#include <stdbool.h>
#include <stddef.h>

#define CCODE_TOOL_MAX_NAME 64
#define CCODE_TOOL_MAX_DESC 256
#define CCODE_TOOL_MAX_ARGS 4096
#define CCODE_TOOL_MAX_RESULT 8192
#define CCODE_TOOL_MAX_COUNT 128

typedef enum {
  CCODE_TOOL_TYPE_BASH = 0,
  CCODE_TOOL_TYPE_READ,
  CCODE_TOOL_TYPE_WRITE,
  CCODE_TOOL_TYPE_EDIT,
  CCODE_TOOL_TYPE_GLOB,
  CCODE_TOOL_TYPE_GREP,
  CCODE_TOOL_TYPE_WEBFETCH,
  CCODE_TOOL_TYPE_TODOWRITE,
  CCODE_TOOL_TYPE_MCP,
  CCODE_TOOL_TYPE_CUSTOM
} ccode_tool_type_t;

typedef struct {
  char name[CCODE_TOOL_MAX_NAME];
  char description[CCODE_TOOL_MAX_DESC];
  ccode_tool_type_t type;
  bool enabled;
} ccode_tool_def_t;

typedef struct {
  char name[CCODE_TOOL_MAX_NAME];
  char args[CCODE_TOOL_MAX_ARGS];
  bool success;
  char result[CCODE_TOOL_MAX_RESULT];
  size_t result_length;
  int exit_code;
} ccode_tool_call_t;

typedef struct ccode_tool_system ccode_tool_system_t;

ccode_tool_system_t *ccode_tool_system_create(void);
void ccode_tool_system_destroy(ccode_tool_system_t *system);

int ccode_tool_system_register_tool(ccode_tool_system_t *system, const ccode_tool_def_t *tool);
int ccode_tool_system_execute(ccode_tool_system_t *system, const char *tool_name, 
                               const char *args, ccode_tool_call_t *result);

int ccode_tool_system_execute_bash(ccode_tool_system_t *system, const char *command, 
                                    char *output, size_t output_size);
int ccode_tool_system_execute_read(ccode_tool_system_t *system, const char *file_path,
                                    char *output, size_t output_size);
int ccode_tool_system_execute_write(ccode_tool_system_t *system, const char *file_path,
                                     const char *content);
int ccode_tool_system_execute_glob(ccode_tool_system_t *system, const char *pattern,
                                    char *output, size_t output_size);
int ccode_tool_system_execute_grep(ccode_tool_system_t *system, const char *pattern,
                                    const char *path, char *output, size_t output_size);
int ccode_tool_system_execute_webfetch(ccode_tool_system_t *system, const char *url,
                                        char *output, size_t output_size);
int ccode_tool_system_execute_todowrite(ccode_tool_system_t *system, const char *args,
                                         char *output, size_t output_size);

void ccode_tool_system_list_tools(ccode_tool_system_t *system);
int ccode_tool_system_get_tool_count(ccode_tool_system_t *system);

#endif
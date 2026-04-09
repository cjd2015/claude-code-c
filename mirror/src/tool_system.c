#include "ccode/tool_system.h"
#include "ccode/app.h"
#include "ccode/utils/stddefs.h"

#ifdef _WIN32

#else

#endif

#define MAX_TOOLS 64

struct ccode_tool_system {
  ccode_tool_def_t tools[MAX_TOOLS];
  int tool_count;
};

static ccode_tool_def_t DEFAULT_TOOLS[] = {
  {"Bash", "Execute shell commands", CCODE_TOOL_TYPE_BASH, true},
  {"Read", "Read file contents", CCODE_TOOL_TYPE_READ, true},
  {"Write", "Write content to file", CCODE_TOOL_TYPE_WRITE, true},
  {"Edit", "Edit existing file", CCODE_TOOL_TYPE_EDIT, true},
  {"Glob", "Find files by pattern", CCODE_TOOL_TYPE_GLOB, true},
  {"Grep", "Search file contents", CCODE_TOOL_TYPE_GREP, true},
  {"WebFetch", "Fetch web content (URL)", CCODE_TOOL_TYPE_WEBFETCH, true},
  {"TodoWrite", "Manage task list", CCODE_TOOL_TYPE_TODOWRITE, true},
  {"MCP", "Model Context Protocol tools", CCODE_TOOL_TYPE_MCP, false},
  {"Search", "Web search", CCODE_TOOL_TYPE_WEBFETCH, true},
  {"TodoRead", "Read tasks from file", CCODE_TOOL_TYPE_TODOWRITE, true},
};

ccode_tool_system_t *ccode_tool_system_create(void) {
  ccode_tool_system_t *system = (ccode_tool_system_t *)malloc(sizeof(ccode_tool_system_t));
  if (system == NULL) return NULL;
  
  memset(system, 0, sizeof(*system));
  
  for (int i = 0; i < sizeof(DEFAULT_TOOLS)/sizeof(DEFAULT_TOOLS[0]); i++) {
    system->tools[i] = DEFAULT_TOOLS[i];
  }
  system->tool_count = sizeof(DEFAULT_TOOLS)/sizeof(DEFAULT_TOOLS[0]);
  
  return system;
}

void ccode_tool_system_destroy(ccode_tool_system_t *system) {
  if (system != NULL) {
    free(system);
  }
}

int ccode_tool_system_register_tool(ccode_tool_system_t *system, const ccode_tool_def_t *tool) {
  if (system == NULL || tool == NULL) return -1;
  if (system->tool_count >= MAX_TOOLS) return -1;
  
  system->tools[system->tool_count++] = *tool;
  return 0;
}

int ccode_tool_system_get_tool_count(ccode_tool_system_t *system) {
  if (system == NULL) return 0;
  return system->tool_count;
}

void ccode_tool_system_list_tools(ccode_tool_system_t *system) {
  if (system == NULL) return;
  
  printf("\n=== Available Tools ===\n\n");
  for (int i = 0; i < system->tool_count; i++) {
    printf("  %-12s - %s%s\n", 
           system->tools[i].name, 
           system->tools[i].description,
           system->tools[i].enabled ? "" : " [disabled]");
  }
  printf("\n");
}

int ccode_tool_system_execute(ccode_tool_system_t *system, const char *tool_name,
                              const char *args, ccode_tool_call_t *result) {
  if (system == NULL || tool_name == NULL || result == NULL) return -1;
  
  memset(result, 0, sizeof(*result));
  strncpy(result->name, tool_name, sizeof(result->name) - 1);
  
  if (args != NULL) {
    strncpy(result->args, args, sizeof(result->args) - 1);
  }
  
  for (int i = 0; i < system->tool_count; i++) {
    if (_stricmp(system->tools[i].name, tool_name) == 0) {
      if (!system->tools[i].enabled) {
        result->success = false;
        snprintf(result->result, sizeof(result->result), "Tool '%s' is disabled", tool_name);
        return 0;
      }
      
      switch (system->tools[i].type) {
        case CCODE_TOOL_TYPE_BASH:
          return ccode_tool_system_execute_bash(system, args, result->result, sizeof(result->result));
        case CCODE_TOOL_TYPE_READ:
          return ccode_tool_system_execute_read(system, args, result->result, sizeof(result->result));
        case CCODE_TOOL_TYPE_WRITE:
          return ccode_tool_system_execute_write(system, args, result->result);
        case CCODE_TOOL_TYPE_GLOB:
          return ccode_tool_system_execute_glob(system, args, result->result, sizeof(result->result));
        case CCODE_TOOL_TYPE_GREP: {
          char *pipe = strchr(args, '|');
          if (pipe != NULL) {
            char pattern[256] = {0};
            char path[256] = {0};
            strncpy(pattern, args, pipe - args < 255 ? pipe - args : 255);
            strncpy(path, pipe + 1, 255);
            return ccode_tool_system_execute_grep(system, pattern, path, result->result, sizeof(result->result));
          }
          return ccode_tool_system_execute_grep(system, args, ".", result->result, sizeof(result->result));
        }
        case CCODE_TOOL_TYPE_WEBFETCH:
          return ccode_tool_system_execute_webfetch(system, args, result->result, sizeof(result->result));
        case CCODE_TOOL_TYPE_TODOWRITE:
          return ccode_tool_system_execute_todowrite(system, args, result->result, sizeof(result->result));
        default:
          snprintf(result->result, sizeof(result->result), "Tool '%s' not implemented", tool_name);
          return 0;
      }
    }
  }
  
  result->success = false;
  snprintf(result->result, sizeof(result->result), "Unknown tool: %s", tool_name);
  return 0;
}

#ifdef _WIN32
static int run_command(const char *cmd, char *output, size_t output_size) {
  if (output == NULL || output_size == 0) return -1;
  
  SECURITY_ATTRIBUTES sa = {sizeof(SECURITY_ATTRIBUTES), NULL, TRUE};
  HANDLE stdout_read, stdout_write;
  
  if (!CreatePipe(&stdout_read, &stdout_write, &sa, 0)) {
    return -1;
  }
  
  STARTUPINFOA si = {0};
  si.cb = sizeof(si);
  si.dwFlags = STARTF_USESTDHANDLES;
  si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
  si.hStdOutput = stdout_write;
  si.hStdError = stdout_write;
  
  PROCESS_INFORMATION pi = {0};
  
  char cmd_line[4096];
  snprintf(cmd_line, sizeof(cmd_line), "cmd.exe /c %s", cmd);
  
  if (!CreateProcessA(NULL, cmd_line, NULL, NULL, TRUE, 
                      CREATE_NO_WINDOW, NULL, NULL, &si, &pi)) {
    CloseHandle(stdout_read);
    CloseHandle(stdout_write);
    return -1;
  }
  
  CloseHandle(stdout_write);
  
  DWORD bytes_read;
  size_t total = 0;
  output[0] = '\0';
  
  while (ReadFile(stdout_read, output + total, (DWORD)(output_size - total - 1), &bytes_read, NULL) && 
         bytes_read > 0) {
    total += bytes_read;
    output[total] = '\0';
    if (total >= output_size - 1) break;
  }
  
  WaitForSingleObject(pi.hProcess, INFINITE);
  
  DWORD exit_code;
  GetExitCodeProcess(pi.hProcess, &exit_code);
  
  CloseHandle(stdout_read);
  CloseHandle(pi.hProcess);
  CloseHandle(pi.hThread);
  
  return (int)exit_code;
}
#else
static int run_command(const char *cmd, char *output, size_t output_size) {
  if (output == NULL || output_size == 0) return -1;
  
  FILE *fp = popen(cmd, "r");
  if (fp == NULL) return -1;
  
  size_t total = 0;
  output[0] = '\0';
  
  char buf[256];
  while (fgets(buf, sizeof(buf), fp) != NULL) {
    size_t len = strlen(buf);
    if (total + len < output_size - 1) {
      strcat(output, buf);
      total += len;
    }
  }
  
  int status = pclose(fp);
  return WEXITSTATUS(status);
}
#endif

int ccode_tool_system_execute_bash(ccode_tool_system_t *system, const char *command,
                                   char *output, size_t output_size) {
  (void)system;
  
  if (command == NULL || output == NULL) return -1;
  
  output[0] = '\0';
  int exit_code = run_command(command, output, output_size);
  
  if (exit_code != 0) {
    size_t len = strlen(output);
    if (len < output_size - 20) {
      snprintf(output + len, output_size - len, "\n[Exit code: %d]", exit_code);
    }
  }
  
  return 0;
}

int ccode_tool_system_execute_read(ccode_tool_system_t *system, const char *file_path,
                                    char *output, size_t output_size) {
  (void)system;
  
  if (file_path == NULL || output == NULL) return -1;
  
  FILE *f = fopen(file_path, "r");
  if (f == NULL) {
    snprintf(output, output_size, "Error: Cannot read file '%s'", file_path);
    return -1;
  }
  
  size_t bytes_read = fread(output, 1, output_size - 1, f);
  output[bytes_read] = '\0';
  
  fclose(f);
  return 0;
}

int ccode_tool_system_execute_write(ccode_tool_system_t *system, const char *args,
                                     char *output, size_t output_size) {
  (void)system;
  (void)output_size;
  
  if (args == NULL) return -1;
  
  char file_path[256] = {0};
  char content[4096] = {0};
  
  char *pipe = strchr(args, '|');
  if (pipe != NULL) {
    size_t path_len = pipe - args < 255 ? pipe - args : 255;
    strncpy(file_path, args, path_len);
    strncpy(content, pipe + 1, sizeof(content) - 1);
  } else {
    snprintf(output, output_size, "Write tool requires path|content format");
    return -1;
  }
  
  FILE *f = fopen(file_path, "w");
  if (f == NULL) {
    snprintf(output, output_size, "Error: Cannot write to file '%s'", file_path);
    return -1;
  }
  
  fwrite(content, 1, strlen(content), f);
  fclose(f);
  
  snprintf(output, output_size, "Successfully wrote to %s", file_path);
  return 0;
}

int ccode_tool_system_execute_glob(ccode_tool_system_t *system, const char *pattern,
                                    char *output, size_t output_size) {
  (void)system;
  
  if (pattern == NULL || output == NULL) return -1;
  
#ifdef _WIN32
  char cmd[512];
  snprintf(cmd, sizeof(cmd), "dir /b /s %s 2>nul", pattern);
#else
  char cmd[512];
  snprintf(cmd, sizeof(cmd), "find . -name '%s' 2>/dev/null", pattern);
#endif
  
  return run_command(cmd, output, output_size);
}

int ccode_tool_system_execute_grep(ccode_tool_system_t *system, const char *pattern,
                                    const char *path, char *output, size_t output_size) {
  (void)system;
  
  if (pattern == NULL || output == NULL) return -1;
  
#ifdef _WIN32
  char cmd[512];
  snprintf(cmd, sizeof(cmd), "findstr /s /n \"%s\" %s 2>nul", pattern, path);
#else
  char cmd[512];
  snprintf(cmd, sizeof(cmd), "grep -rn \"%s\" %s 2>/dev/null", pattern, path);
#endif

  return run_command(cmd, output, output_size);
}

int ccode_tool_system_execute_webfetch(ccode_tool_system_t *system, const char *url,
                                        char *output, size_t output_size) {
  (void)system;
  
  if (url == NULL || output == NULL) return -1;
  
#ifdef _WIN32
  wchar_t wUrl[1024];
  MultiByteToWideChar(CP_UTF8, 0, url, -1, wUrl, 1024);
  
  HINTERNET session = WinHttpOpen(L"ClaudeCodeC/1.0",
                                   WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                   WINHTTP_NO_PROXY_NAME,
                                   WINHTTP_NO_PROXY_BYPASS, 0);
  if (!session) {
    snprintf(output, output_size, "Error: Failed to open HTTP session");
    return -1;
  }
  
  URL_COMPONENTS urlComp = {0};
  urlComp.dwStructSize = sizeof(urlComp);
  wchar_t wHost[256] = {0};
  wchar_t wPath[512] = {0};
  urlComp.lpszHostName = wHost;
  urlComp.dwHostNameLength = 256;
  urlComp.lpszUrlPath = wPath;
  urlComp.dwUrlPathLength = 512;
  
  if (!WinHttpCrackUrl(wUrl, 0, 0, &urlComp)) {
    snprintf(output, output_size, "Error: Invalid URL format");
    WinHttpCloseHandle(session);
    return -1;
  }
  
  HINTERNET connect = WinHttpConnect(session, wHost, urlComp.nPort, 0);
  if (!connect) {
    snprintf(output, output_size, "Error: Failed to connect");
    WinHttpCloseHandle(session);
    return -1;
  }
  
  HINTERNET request = WinHttpOpenRequest(connect, L"GET", wPath,
                                         NULL, WINHTTP_NO_REFERER,
                                         WINHTTP_DEFAULT_ACCEPT_TYPES,
                                         WINHTTP_FLAG_SECURE);
  if (!request) {
    snprintf(output, output_size, "Error: Failed to open request");
    WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);
    return -1;
  }
  
  wchar_t wUserAgent[] = L"User-Agent: ClaudeCodeC/1.0\r\n";
  WinHttpAddRequestHeaders(request, wUserAgent, (DWORD)-1, WINHTTP_ADDREQ_FLAG_ADD);
  
  if (!WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, NULL, 0, 0, 0)) {
    snprintf(output, output_size, "Error: Failed to send request");
    WinHttpCloseHandle(request);
    WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);
    return -1;
  }
  
  WinHttpReceiveResponse(request, NULL);
  
  DWORD status = 0;
  DWORD statusSize = sizeof(status);
  WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                     WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusSize, 0);
  
  if (status != 200) {
    snprintf(output, output_size, "HTTP Error: %lu", status);
    WinHttpCloseHandle(request);
    WinHttpCloseHandle(connect);
    WinHttpCloseHandle(session);
    return -1;
  }
  
  DWORD bytesRead = 0;
  size_t totalRead = 0;
  char buffer[4096];
  
  while (WinHttpReadData(request, buffer, sizeof(buffer) - 1, &bytesRead) && bytesRead > 0) {
    if (totalRead + bytesRead >= output_size - 1) break;
    memcpy(output + totalRead, buffer, bytesRead);
    totalRead += bytesRead;
  }
  output[totalRead] = '\0';
  
  WinHttpCloseHandle(request);
  WinHttpCloseHandle(connect);
  WinHttpCloseHandle(session);
  
  return 0;
#else
  snprintf(output, output_size, "WebFetch not supported on this platform");
  return -1;
#endif
}

int ccode_tool_system_execute_todowrite(ccode_tool_system_t *system, const char *args,
                                         char *output, size_t output_size) {
  (void)system;
  
  if (args == NULL || output == NULL) return -1;
  
  // Initialize todo system
  ccode_todo_init();
  
  // Parse arguments - for now we'll just add a task
  // Format: "add task description" or "list" or "complete 1" or "clear"
  if (strncmp(args, "add ", 4) == 0) {
    const char *content = args + 4;
    if (ccode_todo_add(content) == 0) {
      snprintf(output, output_size, "Added task: %s", content);
    } else {
      snprintf(output, output_size, "Error: Failed to add task");
    }
  } else if (strcmp(args, "list") == 0) {
    if (ccode_todo_list(output, output_size) == 0) {
      // Success, output already filled
    } else {
      snprintf(output, output_size, "Error: Failed to list tasks");
    }
  } else if (strncmp(args, "complete ", 9) == 0) {
    int index = atoi(args + 9);
    if (index > 0 && ccode_todo_complete(index) == 0) {
      snprintf(output, output_size, "Completed task %d", index);
    } else {
      snprintf(output, output_size, "Error: Failed to complete task %d", index);
    }
  } else if (strcmp(args, "clear") == 0) {
    if (ccode_todo_clear() == 0) {
      snprintf(output, output_size, "Cleared all tasks");
    } else {
      snprintf(output, output_size, "Error: Failed to clear tasks");
    }
  } else {
    // Default: treat as add task
    if (ccode_todo_add(args) == 0) {
      snprintf(output, output_size, "Added task: %s", args);
    } else {
      snprintf(output, output_size, "Error: Failed to add task");
    }
  }
  
  return 0;
}
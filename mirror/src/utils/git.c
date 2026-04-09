#include "git.h"
#include "fs.h"
#include "path.h"
#include "ccode/utils/stddefs.h"

#ifdef _WIN32
#define popen _popen
#define pclose _pclose
#define strdup _strdup
#define strcasecmp _stricmp
#else

#endif

static char *strdup_safe(const char *s) {
    if (!s) return NULL;
    size_t len = strlen(s);
    char *d = (char *)malloc(len + 1);
    if (d) memcpy(d, s, len + 1);
    return d;
}

static char *trim_whitespace(char *s) {
    if (!s) return s;
    while (*s == ' ' || *s == '\t') s++;
    char *end = s + strlen(s) - 1;
    while (end > s && (*end == ' ' || *end == '\t' || *end == '\n' || *end == '\r')) *end-- = '\0';
    return s;
}

static char *run_git_command(const char *git_dir, const char *args) {
    const char *git_exe = ccode_get_git_executable();
    char *cmd;
    
    if (git_dir) {
        size_t cmd_len = strlen(git_exe) + strlen(args) + strlen(git_dir) + 50;
        cmd = (char *)malloc(cmd_len);
        snprintf(cmd, cmd_len, "%s -C \"%s\" %s", git_exe, git_dir, args);
    } else {
        size_t cmd_len = strlen(git_exe) + strlen(args) + 10;
        cmd = (char *)malloc(cmd_len);
        snprintf(cmd, cmd_len, "%s %s", git_exe, args);
    }

    FILE *fp = popen(cmd, "r");
    free(cmd);
    
    if (!fp) return NULL;

    char buffer[4096] = {0};
    size_t total = 0;
    char chunk[256];
    
    while (fgets(chunk, sizeof(chunk), fp)) {
        size_t chunk_len = strlen(chunk);
        size_t new_total = total + chunk_len + 1;
        if (new_total > sizeof(buffer) - 1) break;
        strcat(buffer + total, chunk);
        total += chunk_len;
    }
    
    int status = pclose(fp);
    
    if (status != 0) return NULL;
    
    return strdup_safe(trim_whitespace(buffer));
}

static char *git_executable_cache = NULL;

char *ccode_get_git_executable(void) {
    if (git_executable_cache) return git_executable_cache;

    const char *path = getenv("PATH");
    if (path) {
        char *path_copy = strdup_safe(path);
        char *token = strtok(path_copy, 
#ifdef _WIN32
            ";"
#else
            ":"
#endif
        );
        while (token) {
            char *git_path = ccode_join_paths(token, 
#ifdef _WIN32
                "git.exe"
#else
                "git"
#endif
            );
            if (git_path && ccode_file_exists(git_path)) {
                free(path_copy);
                git_executable_cache = git_path;
                return git_executable_cache;
            }
            free(git_path);
            token = strtok(NULL, 
#ifdef _WIN32
                ";"
#else
                ":"
#endif
            );
        }
        free(path_copy);
    }

    git_executable_cache = strdup_safe("git");
    return git_executable_cache;
}

char *ccode_find_git_root(const char *start_path) {
    if (!start_path) {
        start_path = ccode_get_cwd();
    }
    if (!start_path) return NULL;

    char *resolved = ccode_resolve_path(start_path);
    if (!resolved) return NULL;

    char *current = strdup_safe(resolved);
    free(resolved);
    if (!current) return NULL;

    while (1) {
        char *git_path = ccode_join_paths(current, ".git");
        if (!git_path) {
            free(current);
            return NULL;
        }

        if (ccode_file_exists(git_path)) {
            free(git_path);
            char *result = ccode_get_dirname(current);
            free(current);
            return result;
        }
        free(git_path);

        char *parent = ccode_get_dirname(current);
        free(current);
        if (!parent) return NULL;
        
        if (strcmp(parent, current) == 0) {
            free(parent);
            return NULL;
        }
        current = parent;
    }
}

char *ccode_find_canonical_git_root(const char *start_path) {
    char *git_root = ccode_find_git_root(start_path);
    if (!git_root) return NULL;

    char *git_dir = ccode_join_paths(git_root, ".git");
    if (!git_dir) {
        free(git_root);
        return NULL;
    }

    if (!ccode_is_dir(git_dir)) {
        free(git_dir);
        return git_root;
    }

    FILE *fp = fopen(git_dir, "r");
    if (fp) {
        char buffer[256];
        if (fgets(buffer, sizeof(buffer), fp)) {
            if (strncmp(buffer, "gitdir:", 8) == 0) {
                char *worktree_git_dir = strdup_safe(buffer + 8);
                trim_whitespace(worktree_git_dir);

                char *commondir_path = ccode_join_paths(worktree_git_dir, "commondir");
                if (commondir_path) {
                    char *commondir = ccode_read_file(commondir_path, NULL);
                    free(commondir_path);
                    if (commondir) {
                        trim_whitespace(commondir);
                        char *common_dir = ccode_join_paths(worktree_git_dir, commondir);
                        free(commondir);
                        if (common_dir) {
                            free(git_root);
                            free(worktree_git_dir);
                            return common_dir;
                        }
                    }
                }
                free(worktree_git_dir);
            }
        }
        fclose(fp);
    }

    free(git_dir);
    return git_root;
}

int ccode_is_git_repo(const char *cwd) {
    char *root = ccode_find_git_root(cwd);
    if (root) {
        free(root);
        return 1;
    }
    return 0;
}

char *ccode_get_git_dir(const char *cwd) {
    return ccode_find_git_root(cwd);
}

int ccode_is_at_git_root(const char *cwd) {
    char *git_root = ccode_find_git_root(cwd);
    if (!git_root) return 0;

    char *resolved_cwd = ccode_resolve_path(cwd);
    char *resolved_root = ccode_resolve_path(git_root);

    int result = 0;
    if (resolved_cwd && resolved_root) {
#ifdef _WIN32
        result = (strcasecmp(resolved_cwd, resolved_root) == 0);
#else
        result = (strcmp(resolved_cwd, resolved_root) == 0);
#endif
    }

    free(git_root);
    free(resolved_cwd);
    free(resolved_root);
    return result;
}

char *ccode_git_get_head(const char *git_dir) {
    return run_git_command(git_dir, "rev-parse HEAD");
}

char *ccode_git_get_branch(const char *git_dir) {
    return run_git_command(git_dir, "rev-parse --abbrev-ref HEAD");
}

char *ccode_git_get_default_branch(const char *git_dir) {
    char *result = run_git_command(git_dir, "remote show origin -q 2>/dev/null | grep 'HEAD branch' | sed 's/.*: //'");
    if (!result) {
        result = run_git_command(git_dir, "rev-parse --abbrev-ref origin/main");
    }
    if (!result) {
        result = run_git_command(git_dir, "rev-parse --abbrev-ref origin/master");
    }
    return result;
}

char *ccode_git_get_remote_url(const char *git_dir) {
    return run_git_command(git_dir, "config --get remote.origin.url");
}

char *ccode_normalize_git_remote_url(const char *url) {
    if (!url) return NULL;

    char *trimmed = strdup_safe(url);
    trim_whitespace(trimmed);
    if (!trimmed[0]) {
        free(trimmed);
        return NULL;
    }

    if (strncmp(trimmed, "git@", 4) == 0) {
        char *at = strchr(trimmed + 4, ':');
        if (at) {
            char *host = strdup_safe(trimmed + 4);
            char *colon = strchr(host, ':');
            if (colon) *colon = '\0';
            
            char *path = strdup_safe(at + 1);
            char *dotgit = strstr(path, ".git");
            if (dotgit) *dotgit = '\0';

            size_t result_len = strlen(host) + strlen(path) + 2;
            char *result = (char *)malloc(result_len);
            snprintf(result, result_len, "%s/%s", host, path);
            
            for (char *p = result; *p; p++) *p = tolower(*p);
            
            free(host);
            free(path);
            free(trimmed);
            return result;
        }
    }

    if (strncmp(trimmed, "https://", 8) == 0 || strncmp(trimmed, "http://", 7) == 0 || 
        strncmp(trimmed, "ssh://", 6) == 0) {
        const char *host_start = trimmed;
        if (strncmp(trimmed, "https://", 8) == 0) host_start = trimmed + 8;
        else if (strncmp(trimmed, "http://", 7) == 0) host_start = trimmed + 7;
        else if (strncmp(trimmed, "ssh://", 6) == 0) host_start = trimmed + 6;

        const char *at_sign = strchr(host_start, '@');
        const char *slash = strchr(host_start, '/');
        
        if (slash) {
            char *host = strndup_safe(host_start, slash - host_start);
            char *path = strdup_safe(slash + 1);
            char *dotgit = strstr(path, ".git");
            if (dotgit) *dotgit = '\0';

            size_t result_len = strlen(host) + strlen(path) + 2;
            char *result = (char *)malloc(result_len);
            snprintf(result, result_len, "%s/%s", host, path);
            
            for (char *p = result; *p; p++) *p = tolower(*p);
            
            free(host);
            free(path);
            free(trimmed);
            return result;
        }
    }

    free(trimmed);
    return NULL;
}

char *ccode_get_repo_remote_hash(const char *git_dir) {
    char *remote_url = ccode_git_get_remote_url(git_dir);
    if (!remote_url) return NULL;

    char *normalized = ccode_normalize_git_remote_url(remote_url);
    free(remote_url);
    if (!normalized) return NULL;

    return normalized;
}

int ccode_git_is_head_on_remote(void) {
    char *output = run_git_command(NULL, "rev-parse @{u}");
    if (output) {
        free(output);
        return 1;
    }
    return 0;
}

int ccode_git_has_unpushed_commits(void) {
    char *output = run_git_command(NULL, "rev-list --count @{u}..HEAD");
    if (!output) return 0;
    
    int count = atoi(output);
    free(output);
    return count > 0;
}

int ccode_git_is_clean(int ignore_untracked) {
    char *args = ignore_untracked ? 
        "--no-optional-locks status --porcelain -uno" : 
        "--no-optional-locks status --porcelain";
    char *output = run_git_command(NULL, args);
    if (!output) return 1;
    
    int clean = (output[0] == '\0');
    free(output);
    return clean;
}

char **ccode_git_get_changed_files(int *out_count) {
    char *output = run_git_command(NULL, "--no-optional-locks status --porcelain");
    if (!output) {
        *out_count = 0;
        return NULL;
    }

    char **files = NULL;
    int count = 0;
    int capacity = 32;

    files = (char **)malloc(capacity * sizeof(char *));

    char *line = strtok(output, "\n");
    while (line) {
        trim_whitespace(line);
        if (strlen(line) >= 3) {
            char *filename = strdup_safe(line + 2);
            trim_whitespace(filename);

            if (count >= capacity) {
                capacity *= 2;
                files = (char **)realloc(files, capacity * sizeof(char *));
            }
            files[count++] = filename;
        }
        line = strtok(NULL, "\n");
    }

    free(output);
    *out_count = count;
    return files;
}

CCodeGitFileStatus *ccode_git_get_file_status(void) {
    CCodeGitFileStatus *status = (CCodeGitFileStatus *)calloc(1, sizeof(CCodeGitFileStatus));
    if (!status) return NULL;

    char *output = run_git_command(NULL, "--no-optional-locks status --porcelain");
    if (!output) return status;

    status->tracked = (char **)malloc(64 * sizeof(char *));
    status->untracked = (char **)malloc(64 * sizeof(char *));
    int tracked_capacity = 64;
    int untracked_capacity = 64;

    char *line = strtok(output, "\n");
    while (line) {
        trim_whitespace(line);
        if (strlen(line) >= 3) {
            char *status_str = line;
            char *filename = strdup_safe(line + 2);
            trim_whitespace(filename);

            if (status_str[0] == '?' && status_str[1] == '?') {
                if (status->untracked_count >= untracked_capacity) {
                    untracked_capacity *= 2;
                    status->untracked = (char **)realloc(status->untracked, untracked_capacity * sizeof(char *));
                }
                status->untracked[status->untracked_count++] = filename;
            } else {
                if (status->tracked_count >= tracked_capacity) {
                    tracked_capacity *= 2;
                    status->tracked = (char **)realloc(status->tracked, tracked_capacity * sizeof(char *));
                }
                status->tracked[status->tracked_count++] = filename;
            }
        }
        line = strtok(NULL, "\n");
    }

    free(output);
    return status;
}

int ccode_git_get_worktree_count(const char *git_dir) {
    char *gitdir = ccode_join_paths(git_dir ? git_dir : ".git", "worktrees");
    if (!gitdir) return 1;

    int count = 1;
    if (ccode_dir_exists(gitdir)) {
        int entry_count = 0;
        CCodeDirEntry *entries = ccode_read_dir(gitdir, &entry_count);
        if (entries) {
            count += entry_count;
            ccode_free_dir_entries(entries, entry_count);
        }
    }

    free(gitdir);
    return count;
}

CCodeGitState *ccode_git_get_state(void) {
    CCodeGitState *state = (CCodeGitState *)calloc(1, sizeof(CCodeGitState));
    if (!state) return NULL;

    char *git_dir = ccode_find_git_root(NULL);
    
    state->commit_hash = ccode_git_get_head(git_dir);
    state->branch_name = ccode_git_get_branch(git_dir);
    state->remote_url = ccode_git_get_remote_url(git_dir);
    state->is_head_on_remote = ccode_git_is_head_on_remote();
    state->is_clean = ccode_git_is_clean(0);
    state->worktree_count = ccode_git_get_worktree_count(git_dir);

    free(git_dir);
    return state;
}

void ccode_git_free_state(CCodeGitState *state) {
    if (!state) return;
    free(state->commit_hash);
    free(state->branch_name);
    free(state->remote_url);
    free(state);
}

void ccode_git_free_string_array(char **arr, int count) {
    if (!arr) return;
    for (int i = 0; i < count; i++) {
        free(arr[i]);
    }
    free(arr);
}

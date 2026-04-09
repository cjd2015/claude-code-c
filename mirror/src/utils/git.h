#ifndef CCODE_GIT_H
#define CCODE_GIT_H

#include <stdbool.h>

typedef struct CCodeGitFileStatus {
    char **tracked;
    int tracked_count;
    char **untracked;
    int untracked_count;
} CCodeGitFileStatus;

typedef struct CCodeGitState {
    char *commit_hash;
    char *branch_name;
    char *remote_url;
    int is_head_on_remote;
    int is_clean;
    int worktree_count;
} CCodeGitState;

char *ccode_find_git_root(const char *start_path);
char *ccode_find_canonical_git_root(const char *start_path);
char *ccode_get_git_executable(void);

int ccode_is_git_repo(const char *cwd);
char *ccode_get_git_dir(const char *cwd);
int ccode_is_at_git_root(const char *cwd);

char *ccode_git_get_head(const char *git_dir);
char *ccode_git_get_branch(const char *git_dir);
char *ccode_git_get_default_branch(const char *git_dir);
char *ccode_git_get_remote_url(const char *git_dir);

char *ccode_normalize_git_remote_url(const char *url);
char *ccode_get_repo_remote_hash(const char *git_dir);

int ccode_git_is_head_on_remote(void);
int ccode_git_has_unpushed_commits(void);
int ccode_git_is_clean(int ignore_untracked);

char **ccode_git_get_changed_files(int *out_count);
CCodeGitFileStatus *ccode_git_get_file_status(void);
int ccode_git_get_worktree_count(const char *git_dir);

CCodeGitState *ccode_git_get_state(void);
void ccode_git_free_state(CCodeGitState *state);

void ccode_git_free_string_array(char **arr, int count);

#endif

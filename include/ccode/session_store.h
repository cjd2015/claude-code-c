#ifndef CCODE_SESSION_STORE_H
#define CCODE_SESSION_STORE_H

#include <stddef.h>

struct ccode_app;

#define CCODE_SESSION_STORE_PATH_MAX 1024

int ccode_session_store_ensure_dir(char *path_buffer, size_t path_buffer_size);
int ccode_session_store_save(const struct ccode_app *app);
int ccode_session_store_load(struct ccode_app *app, const char *session_id_or_empty);
void ccode_session_store_list(void);

#endif

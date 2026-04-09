#ifndef SETTINGS_SYNC_H
#define SETTINGS_SYNC_H

#include "settings_sync_types.h"
#include <stdbool.h>

bool settings_sync_is_using_oauth(void);
settings_sync_fetch_result_t *settings_sync_fetch(int max_retries);
settings_sync_upload_result_t *settings_sync_upload(const char **keys, const char **values, int count);

void settings_sync_upload_in_background(void);
bool settings_sync_download(bool force);
bool settings_sync_redownload(void);

void settings_sync_reset_download_promise_for_testing(void);

#endif
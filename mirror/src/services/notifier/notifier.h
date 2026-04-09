#ifndef NOTIFIER_H
#define NOTIFIER_H

#include <stdbool.h>

typedef enum {
    NOTIFIER_SUCCESS,
    NOTIFIER_ERROR_NO_METHOD,
    NOTIFIER_ERROR_EXEC_FAILED,
    NOTIFIER_ERROR_PLATFORM_UNSUPPORTED
} notifier_error_t;

typedef struct {
    char *message;
    char *title;
    char *notification_type;
} notification_options_t;

typedef enum {
    NOTIFICATION_CHANNEL_AUTO,
    NOTIFICATION_CHANNEL_ITERM2,
    NOTIFICATION_CHANNEL_ITERM2_WITH_BELL,
    NOTIFICATION_CHANNEL_KITTY,
    NOTIFICATION_CHANNEL_GHOSTTY,
    NOTIFICATION_CHANNEL_TERMINAL_BELL,
    NOTIFICATION_CHANNEL_NOTIFICATIONS_DISABLED,
    NOTIFICATION_CHANNEL_NONE
} notification_channel_t;

typedef struct notifier notifier_t;

notifier_t *notifier_create(void);
void notifier_destroy(notifier_t *notifier);

int notifier_send(notifier_t *notifier, const notification_options_t *options);

notification_channel_t notifier_get_channel(const char *preferred_channel);
const char *notifier_channel_to_string(notification_channel_t channel);

#endif
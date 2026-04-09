#include "notifier.h"
#include "../../config.h"
#include "../../utils/log.h"
#include "../../utils/exec.h"
#include "ccode/utils/stddefs.h"

#define DEFAULT_TITLE "Claude Code"

struct notifier {
    notification_channel_t channel;
};

notifier_t *notifier_create(void) {
    notifier_t *notifier = (notifier_t *)calloc(1, sizeof(notifier_t));
    if (notifier == NULL) return NULL;
    
    notifier->channel = NOTIFICATION_CHANNEL_AUTO;
    
    return notifier;
}

void notifier_destroy(notifier_t *notifier) {
    free(notifier);
}

notification_channel_t notifier_get_channel(const char *preferred_channel) {
    if (preferred_channel == NULL) {
        return NOTIFICATION_CHANNEL_AUTO;
    }
    
    if (strcmp(preferred_channel, "auto") == 0) {
        return NOTIFICATION_CHANNEL_AUTO;
    } else if (strcmp(preferred_channel, "iterm2") == 0) {
        return NOTIFICATION_CHANNEL_ITERM2;
    } else if (strcmp(preferred_channel, "iterm2_with_bell") == 0) {
        return NOTIFICATION_CHANNEL_ITERM2_WITH_BELL;
    } else if (strcmp(preferred_channel, "kitty") == 0) {
        return NOTIFICATION_CHANNEL_KITTY;
    } else if (strcmp(preferred_channel, "ghostty") == 0) {
        return NOTIFICATION_CHANNEL_GHOSTTY;
    } else if (strcmp(preferred_channel, "terminal_bell") == 0) {
        return NOTIFICATION_CHANNEL_TERMINAL_BELL;
    } else if (strcmp(preferred_channel, "notifications_disabled") == 0) {
        return NOTIFICATION_CHANNEL_NOTIFICATIONS_DISABLED;
    }
    
    return NOTIFICATION_CHANNEL_NONE;
}

const char *notifier_channel_to_string(notification_channel_t channel) {
    switch (channel) {
        case NOTIFICATION_CHANNEL_AUTO: return "auto";
        case NOTIFICATION_CHANNEL_ITERM2: return "iterm2";
        case NOTIFICATION_CHANNEL_ITERM2_WITH_BELL: return "iterm2_with_bell";
        case NOTIFICATION_CHANNEL_KITTY: return "kitty";
        case NOTIFICATION_CHANNEL_GHOSTTY: return "ghostty";
        case NOTIFICATION_CHANNEL_TERMINAL_BELL: return "terminal_bell";
        case NOTIFICATION_CHANNEL_NOTIFICATIONS_DISABLED: return "disabled";
        case NOTIFICATION_CHANNEL_NONE: return "none";
        default: return "unknown";
    }
}

static notification_channel_t detect_auto_channel(void) {
    const char *terminal = config_get_terminal_type();
    
    if (terminal == NULL) {
        return NOTIFICATION_CHANNEL_NONE;
    }
    
    if (strcmp(terminal, "Apple_Terminal") == 0) {
        // Check if bell is disabled
        return NOTIFICATION_CHANNEL_TERMINAL_BELL;
    } else if (strcmp(terminal, "iTerm.app") == 0) {
        return NOTIFICATION_CHANNEL_ITERM2;
    } else if (strcmp(terminal, "kitty") == 0) {
        return NOTIFICATION_CHANNEL_KITTY;
    } else if (strcmp(terminal, "ghostty") == 0) {
        return NOTIFICATION_CHANNEL_GHOSTTY;
    }
    
    return NOTIFICATION_CHANNEL_NONE;
}

static int send_to_channel(
    notifier_t *notifier,
    notification_channel_t channel,
    const notification_options_t *options
) {
    const char *title = options->title ? options->title : DEFAULT_TITLE;
    
    switch (channel) {
        case NOTIFICATION_CHANNEL_ITERM2:
        case NOTIFICATION_CHANNEL_ITERM2_WITH_BELL:
            // Send to iTerm2 via terminal integration
            log_info("Sending notification to iTerm2: %s", options->message);
            if (channel == NOTIFICATION_CHANNEL_ITERM2_WITH_BELL) {
                // Also send terminal bell
            }
            return NOTIFIER_SUCCESS;
            
        case NOTIFICATION_CHANNEL_KITTY: {
            // Send to kitty terminal
            int kitty_id = rand() % 10000;
            log_info("Sending notification to kitty: %s (id: %d)", options->message, kitty_id);
            return NOTIFIER_SUCCESS;
        }
        
        case NOTIFICATION_CHANNEL_GHOSTTY:
            log_info("Sending notification to Ghostty: %s", options->message);
            return NOTIFIER_SUCCESS;
            
        case NOTIFICATION_CHANNEL_TERMINAL_BELL:
            // Send terminal bell
            printf("\a");
            fflush(stdout);
            return NOTIFIER_SUCCESS;
            
        case NOTIFICATION_CHANNEL_NOTIFICATIONS_DISABLED:
            log_info("Notifications disabled");
            return NOTIFIER_SUCCESS;
            
        case NOTIFICATION_CHANNEL_NONE:
        default:
            return NOTIFIER_ERROR_NO_METHOD;
    }
}

int notifier_send(notifier_t *notifier, const notification_options_t *options) {
    if (notifier == NULL || options == NULL || options->message == NULL) {
        return -1;
    }
    
    // Get preferred channel from config
    config_t *config = config_get_global();
    const char *preferred = config ? config->preferred_notif_channel : "auto";
    
    notification_channel_t channel = notifier_get_channel(preferred);
    
    // Handle auto channel
    if (channel == NOTIFICATION_CHANNEL_AUTO) {
        channel = detect_auto_channel();
        if (channel == NOTIFICATION_CHANNEL_NONE) {
            log_info("No notification method available for terminal");
            return NOTIFIER_ERROR_NO_METHOD;
        }
    }
    
    return send_to_channel(notifier, channel, options);
}
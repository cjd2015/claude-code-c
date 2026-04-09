#include "useClipboardImageHint.h"
#include "ccode/utils/stddefs.h"

#ifdef _WIN32
#define popen _popen
#define pclose _pclose

#endif

#define NOTIFICATION_KEY "clipboard-image-hint"
#define FOCUS_CHECK_DEBOUNCE_MS 1000
#define HINT_COOLDOWN_MS 30000

static bool g_last_focused = false;
static int64_t g_last_hint_time = 0;
static int64_t g_last_debounce_time = 0;

static int64_t get_current_time_ms(void) {
#ifdef _WIN32
    FILETIME ft;
    GetSystemTimeAsFileTime(&ft);
    int64_t t = ((int64_t)ft.dwHighDateTime << 32) | ft.dwLowDateTime;
    return t / 10000;
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
#endif
}

static bool check_clipboard_has_image(void) {
#ifdef __APPLE__
    FILE *fp = popen("osascript -e 'the clipboard as PNGf'", "r");
    if (!fp) {
        return false;
    }

    char buffer[256];
    size_t nread = fread(buffer, 1, sizeof(buffer) - 1, fp);
    buffer[nread] = '\0';

    int status = pclose(fp);
    return status == 0;
#else
    return false;
#endif
}

void use_clipboard_image_hint(bool is_focused, bool enabled) {
    (void)is_focused;
    (void)enabled;
}

void use_clipboard_image_hint_reset(void) {
    g_last_focused = false;
    g_last_hint_time = 0;
    g_last_debounce_time = 0;
}

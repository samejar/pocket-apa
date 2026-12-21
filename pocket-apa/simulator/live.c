// Native event loop for the optional, entirely local Space-key demo.
#include <stdlib.h>
#include <string.h>
#include "lvgl.h"
#include "muse_state.h"
#include "muse_wifi.h"
#include "muse_passcode.h"
#include "pocket_provider.h"

typedef struct { uint32_t mode; char caption[193]; } preview_frame_t;
extern preview_frame_t apa_preview_step(uint32_t input);
enum { PRESS = 1, RELEASE, CANCEL, POLL };
static lv_timer_t *timer;
static bool running;

static void display(preview_frame_t frame)
{
    static const muse_mode_t modes[] = {
        [APA_HOME_IDLE] = MUSE_MODE_IDLE, [APA_HOME_LISTENING] = MUSE_MODE_LISTENING,
        [APA_HOME_WAITING] = MUSE_MODE_THINKING, [APA_HOME_REPLY] = MUSE_MODE_SPEAKING,
        [APA_HOME_FAILED] = MUSE_MODE_ERROR
    };
    if (!frame.mode || frame.mode >= sizeof(modes) / sizeof(modes[0])) return;
    muse_state_set_mode(modes[frame.mode]);
    muse_state_set_caption("%s", frame.caption);
    if (frame.mode == APA_HOME_IDLE || frame.mode == APA_HOME_FAILED) running = false;
}

static void poll(lv_timer_t *unused)
{
    (void)unused;
    if (!running) return;
    if (!muse_wifi_connected() || muse_passcode_locked()) {
        display(apa_preview_step(CANCEL));
        return;
    }
    display(apa_preview_step(POLL));
}

void pocket_preview_set_mode(muse_mode_t mode)
{
    const char *live = getenv("POCKET_APA_LIVE_MOCK");
    if (!live || strcmp(live, "1") != 0) {
        muse_state_set_mode(mode);
        return;
    }
    if (mode == MUSE_MODE_LISTENING && muse_wifi_connected() && !muse_passcode_locked()) {
        if (!timer) timer = lv_timer_create(poll, 750, NULL);
        if (!timer) return;
        running = true;
        lv_timer_reset(timer);
        display(apa_preview_step(PRESS));
    } else if (mode == MUSE_MODE_THINKING && running) {
        display(apa_preview_step(RELEASE));
        lv_timer_reset(timer);
    } else {
        if (running) display(apa_preview_step(CANCEL));
        if (mode != MUSE_MODE_LISTENING) muse_state_set_mode(mode);
    }
}

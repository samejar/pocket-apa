// Pocket APA's read-only turn hint, on the existing Muse home tile.
#include "lvgl.h"
#include "muse_ui.h"
#include "muse_board.h"
#include "muse_chat.h"
#include "muse_wifi.h"
#include "muse_voice.h"
#include "muse_state.h"
#include "muse_settings.h"
#include <string.h>
#include "muse_passcode.h"
#include "pocket_provider.h"
#ifdef POCKET_DESKTOP
#include <stdlib.h>
#else
#include "muse_voice_call.h"
#endif

static lv_obj_t *strip, *accent, *hint;
static uint32_t last_hint;
static const char *last_text;
static const struct {
    const char *text;
    uint32_t color;
} hints[] = {
    [APA_HINT_HIDDEN] = { "", 0 },
    [APA_HINT_READY] = { "Hold to talk", 0x92e4c3 },
    [APA_HINT_LISTENING] = { "Listening", 0xfda785 },
    [APA_HINT_WAITING] = { "Waiting for reply", 0xf5cd83 },
    [APA_HINT_REPLY] = { "Reply", 0xa9bcff },
    [APA_HINT_RETRY] = { "Hold to retry", 0xfda785 },
    [APA_HINT_CONNECTION] = { "Swipe for settings", 0xf5cd83 },
};

static void passive(lv_obj_t *obj)
{
    lv_obj_set_clickable(obj, false);
    lv_obj_set_scrollable(obj, false);
}

static void build_strip(lv_obj_t *face)
{
    strip = lv_obj_create(face);
    lv_obj_remove_style_all(strip);
    passive(strip);
    lv_obj_set_size(strip, 398, 30);
    lv_obj_align(strip, LV_ALIGN_BOTTOM_MID, 0, -14);
    // Leave the native page dots, progress bar and transcript untouched.
    lv_obj_t *action = lv_obj_create(strip);
    lv_obj_remove_style_all(action);
    passive(action);
    lv_obj_set_size(action, 178, 30);
    lv_obj_align(action, LV_ALIGN_LEFT_MID, 0, 0);
    lv_obj_set_style_bg_color(action, lv_color_hex(0x111b20), 0);
    lv_obj_set_style_bg_opa(action, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(action, 8, 0);

    accent = lv_obj_create(action);
    lv_obj_remove_style_all(accent);
    passive(accent);
    lv_obj_set_size(accent, 3, 14);
    lv_obj_align(accent, LV_ALIGN_LEFT_MID, 8, 0);
    lv_obj_set_style_radius(accent, 2, 0);
    lv_obj_set_style_bg_opa(accent, LV_OPA_COVER, 0);

    hint = lv_label_create(action);
    passive(hint);
    lv_obj_set_style_text_font(hint, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(hint, lv_color_hex(0xf4f7f5), 0);
    lv_obj_align(hint, LV_ALIGN_LEFT_MID, 18, 0);

    lv_obj_t *provider = lv_label_create(strip);
    passive(provider);
    const char *name = "MUSE";
#ifdef POCKET_DESKTOP
    const char *selected = getenv("POCKET_APA_SIM_PROVIDER");
    if (selected && strcmp(selected, "mock") == 0) name = "MOCK";
#endif
    lv_label_set_text_static(provider, name);
    lv_obj_set_style_text_font(provider, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_letter_space(provider, 1, 0);
    lv_obj_set_style_text_color(provider, lv_color_hex(0xb7c5c6), 0);
    lv_obj_align(provider, LV_ALIGN_RIGHT_MID, -6, 0);
    lv_obj_set_hidden(strip, true);
    last_hint = APA_HINT_HIDDEN;
}

static const char *hint_text(uint32_t next)
{
    if (next == APA_HINT_READY) {
#ifdef POCKET_DESKTOP
        const char *live = getenv("POCKET_APA_LIVE_MOCK");
        if (live && strcmp(live, "1") == 0) return "Hold Space to talk";
        const char *selected = getenv("POCKET_APA_SIM_PROVIDER");
        if (selected && strcmp(selected, "mock") == 0) return hints[next].text;
#endif
        if (muse_settings_talk_mode() == MUSE_TALK_SCREEN) return "Hold screen to talk";
#ifndef POCKET_DESKTOP
        if (!muse_voice_call_ready()) return "Hold AI to talk";
#endif
        return "Tap AI to call";
    }
    return hints[next].text;
}

// Sample on native refreshes, at most four times a second. A sleeping
// display needs neither a product polling timer nor another task.
static void update(lv_event_t *event)
{
    (void)event;
    static uint32_t sampled;
    if (muse_ui_dark() || lv_tick_elaps(sampled) < 250) return;
    sampled = lv_tick_get();
    const muse_mode_t current = muse_state_mode(NULL);
    const bool turn_layout = current == MUSE_MODE_THINKING || current == MUSE_MODE_SPEAKING;
    char page[32];
    muse_ui_page_name(page, sizeof(page));
    const bool eligible = strcmp(page, "face") == 0 && muse_ui_face_active()
                          && !muse_ui_card_shown() && !muse_voice_in_call() && !muse_passcode_locked()
                          && (!turn_layout || muse_settings_speaker_on());
    if (!eligible) {
        if (last_hint != APA_HINT_HIDDEN) lv_obj_set_hidden(strip, true);
        last_hint = APA_HINT_HIDDEN;
        return;
    }
    muse_chat_status_t status;
    muse_chat_status(&status);
    uint32_t mode;
    switch (current) {
    case MUSE_MODE_IDLE: mode = APA_HOME_IDLE; break;
    case MUSE_MODE_LISTENING: mode = APA_HOME_LISTENING; break;
    case MUSE_MODE_THINKING: mode = APA_HOME_WAITING; break;
    case MUSE_MODE_SPEAKING: mode = APA_HOME_REPLY; break;
    case MUSE_MODE_ERROR: mode = APA_HOME_FAILED; break;
    default: mode = APA_HOME_OTHER; break;
    }
    bool paired = status.state != MUSE_CHAT_NOT_SET;
    uint32_t next = apa_home_hint(mode, paired, muse_wifi_connected(), paired);
    if (next >= sizeof(hints) / sizeof(hints[0])) next = APA_HINT_HIDDEN;
    const char *text = hint_text(next);
    if (next == last_hint && text == last_text) return;
    last_text = text;
    last_hint = next;
    lv_obj_set_hidden(strip, next == APA_HINT_HIDDEN);
    if (next != APA_HINT_HIDDEN) {
        lv_label_set_text_static(hint, text);
        lv_obj_set_style_bg_color(accent, lv_color_hex(hints[next].color), 0);
    }
}

// This product targets the Mosaico Wi-Fi face, the first tile in this profile.
// Keep the strip on that tile so it scrolls away with the rest of the face.
esp_err_t pocket_ui_start(void)
{
    esp_err_t result = muse_ui_start();
    if (result != ESP_OK || !muse_board->display_lock(-1)) return result;
    lv_obj_t *tiles = lv_obj_get_child_by_type(lv_screen_active(), 0, &lv_tileview_class);
    lv_obj_t *face = tiles ? lv_obj_get_child_by_type(tiles, 0, &lv_tileview_tile_class) : NULL;
#ifdef POCKET_DESKTOP
    if (getenv("POCKET_APA_SIM_STOCK")) face = NULL;
#endif
    if (face) {
        // The native settings layer gives an explicit text-size choice priority.
        muse_settings_set_text_size_default(MUSE_TEXT_LARGE);
        build_strip(face);
        lv_display_add_event_cb(lv_obj_get_display(face), update, LV_EVENT_REFR_START, NULL);
    }
    muse_board->display_unlock();
    return result;
}

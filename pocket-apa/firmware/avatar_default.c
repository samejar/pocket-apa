// The SDK calls this after loading Muse settings and before starting the UI.
#include "muse_avatar.h"
#include "muse_owner_keys.h"
#include "nvs.h"

void pocket_avatar_start(void)
{
    muse_avatar_start();

    // Preserve either saved source. Only a missing SDK preference opts into
    // My Muse. Its worker handles persistence and waits for a paired session.
    nvs_handle_t settings;
    if (nvs_open(MUSE_SETTINGS_NS, NVS_READONLY, &settings) != ESP_OK) return;
    uint8_t source;
    esp_err_t result = nvs_get_u8(settings, "avatar_src_v1", &source);
    nvs_close(settings);
    if (result == ESP_ERR_NVS_NOT_FOUND) muse_avatar_select(MUSE_AVATAR_PERSONAL);
}

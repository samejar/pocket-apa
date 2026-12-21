#include <assert.h>
#include <string.h>
#include "muse_avatar.h"
#include "nvs.h"

void pocket_avatar_start(void);
static esp_err_t open_result, read_result;
static unsigned starts, closes, selections;
static uint8_t saved_source;

void muse_avatar_start(void) { ++starts; }

esp_err_t nvs_open(const char *name, nvs_open_mode_t mode, nvs_handle_t *out)
{
    assert(starts == 1 && !strcmp(name, "muse") && mode == NVS_READONLY);
    *out = 12;
    return open_result;
}

esp_err_t nvs_get_u8(nvs_handle_t handle, const char *key, uint8_t *out)
{
    assert(open_result == ESP_OK && handle == 12 && !strcmp(key, "avatar_src_v1"));
    if (read_result == ESP_OK) *out = saved_source;
    return read_result;
}

void nvs_close(nvs_handle_t handle) { assert(handle == 12); ++closes; }

void muse_avatar_select(muse_avatar_source_t source)
{
    assert(closes == 1 && source == MUSE_AVATAR_PERSONAL);
    ++selections;
}

static void boot(esp_err_t open, esp_err_t read, uint8_t source, unsigned select)
{
    open_result = open;
    read_result = read;
    saved_source = source;
    starts = closes = selections = 0;
    pocket_avatar_start();
    assert(starts == 1 && closes == (open == ESP_OK) && selections == select);
}

int main(void)
{
    boot(ESP_OK, ESP_ERR_NVS_NOT_FOUND, 0, 1);
    boot(ESP_OK, ESP_OK, MUSE_AVATAR_BUILTIN, 0);
    boot(ESP_OK, ESP_OK, MUSE_AVATAR_PERSONAL, 0);
    boot(ESP_OK, ESP_OK, 255, 0);
    boot(ESP_OK, ESP_FAIL, 0, 0);
    boot(ESP_FAIL, ESP_ERR_NVS_NOT_FOUND, 0, 0);
    return 0;
}

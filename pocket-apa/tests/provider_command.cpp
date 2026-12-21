// Exercise the product extension using real cJSON and the native Rust bridge.
#include <cassert>
#include <cstring>
#include "cJSON.h"
#include "muse_chat.h"
#include "pocket_control.h"

using noise_ctrl_session_generation_t = uint32_t;
static const char *registered;
static cJSON *received;
extern "C" void muse_chat_status(muse_chat_status_t *status) { status->state = MUSE_CHAT_REACHABLE; }
static void add_command(cJSON *, const char *name, const char *, cJSON *, cJSON *) { registered = name; }
static void queue_result(uint32_t generation, const char *request, cJSON *result) {
    assert(generation == 11 && !strcmp(request, "r1"));
    received = result;
}
#include "pocket_control.inc"

int main() {
    PRODUCT_CONTROL_REGISTER_COMMANDS(nullptr);
    assert(registered && !strcmp(registered, "pocket.provider_status"));
    assert(!PRODUCT_CONTROL_INVOKE("device.guide", nullptr, 11, "r1") && !received);
    assert(PRODUCT_CONTROL_INVOKE(registered, nullptr, 11, "r1") && received);
    assert(cJSON_IsTrue(cJSON_GetObjectItem(received, "ok")));
    cJSON *payload = cJSON_GetObjectItem(received, "payload");
    assert(!strcmp(cJSON_GetStringValue(cJSON_GetObjectItem(payload, "provider")), "muse"));
    assert(!strcmp(cJSON_GetStringValue(cJSON_GetObjectItem(payload, "state")), "online"));
    assert(cJSON_GetNumberValue(cJSON_GetObjectItem(payload, "version")) == 1);
    assert(cJSON_IsTrue(cJSON_GetObjectItem(payload, "voice_input")));
    assert(cJSON_IsTrue(cJSON_GetObjectItem(payload, "text_reply")));
    assert(cJSON_IsFalse(cJSON_GetObjectItem(payload, "audio_reply")));
    assert(cJSON_IsTrue(cJSON_GetObjectItem(payload, "live_voice_call")));
    cJSON_Delete(received);
}

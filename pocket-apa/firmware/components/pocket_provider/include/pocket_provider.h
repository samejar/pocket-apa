#pragma once
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum apa_availability {
    APA_UNAVAILABLE, APA_NEEDS_PAIRING, APA_OFFLINE, APA_CONNECTING, APA_ONLINE, APA_READY
};
enum apa_home_mode {
    APA_HOME_OTHER, APA_HOME_IDLE, APA_HOME_LISTENING, APA_HOME_WAITING, APA_HOME_REPLY, APA_HOME_FAILED
};
enum apa_hint {
    APA_HINT_HIDDEN, APA_HINT_READY, APA_HINT_LISTENING, APA_HINT_WAITING, APA_HINT_REPLY, APA_HINT_RETRY,
    APA_HINT_CONNECTION
};
uint32_t apa_home_hint(uint32_t mode, bool visible, bool connected, bool can_talk);
enum apa_capability {
    APA_VOICE_INPUT = 1, APA_TEXT_REPLY = 2, APA_AUDIO_REPLY = 4, APA_LIVE_VOICE_CALL = 8
};
typedef struct {
    uint32_t abi_version;
    uint32_t availability;
    uint32_t capabilities;
} apa_provider_snapshot_t;

/* Calls read_status synchronously on the caller's task. NULL means unavailable. */
apa_provider_snapshot_t apa_muse_snapshot(uint32_t (*read_status)(void));
uint32_t apa_muse_read_status(void);

#ifdef __cplusplus
}
#endif

#include <assert.h>
#include <stddef.h>
#include "pocket_provider.h"
#include "muse_chat.h"

static muse_chat_state_t fake_status;
static unsigned reads;
void muse_chat_status(muse_chat_status_t *out)
{
    ++reads;
    out->state = fake_status;
}

static uint32_t unknown(void) { return UINT32_MAX; }

int main(void)
{
    _Static_assert(sizeof(apa_provider_snapshot_t) == 12, "v1 status layout");
    _Static_assert(offsetof(apa_provider_snapshot_t, capabilities) == 8, "v1 capabilities offset");
    static const struct {
        muse_chat_state_t sdk;
        enum apa_availability expected;
    } cases[] = {
        { MUSE_CHAT_NOT_SET, APA_NEEDS_PAIRING }, { MUSE_CHAT_OFFLINE, APA_OFFLINE },
        { MUSE_CHAT_UNTESTED, APA_READY }, { MUSE_CHAT_TESTING, APA_CONNECTING },
        { MUSE_CHAT_REACHABLE, APA_ONLINE }, { MUSE_CHAT_UNREACHABLE, APA_UNAVAILABLE }
    };
    for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        fake_status = cases[i].sdk;
        apa_provider_snapshot_t snapshot = apa_muse_snapshot(apa_muse_read_status);
        assert(snapshot.abi_version == 1);
        assert(snapshot.availability == (uint32_t)cases[i].expected);
        assert(snapshot.capabilities == (APA_VOICE_INPUT | APA_TEXT_REPLY | APA_LIVE_VOICE_CALL));
        assert(reads == i + 1);
    }
    assert(apa_muse_snapshot(NULL).availability == APA_UNAVAILABLE);
    assert(apa_muse_snapshot(unknown).availability == APA_UNAVAILABLE);
    assert(apa_home_hint(APA_HOME_IDLE, true, true, true) == APA_HINT_READY);
    assert(apa_home_hint(APA_HOME_IDLE, true, true, false) == APA_HINT_HIDDEN);
    assert(apa_home_hint(APA_HOME_LISTENING, true, true, true) == APA_HINT_LISTENING);
    assert(apa_home_hint(APA_HOME_WAITING, true, true, true) == APA_HINT_WAITING);
    assert(apa_home_hint(APA_HOME_REPLY, true, true, true) == APA_HINT_REPLY);
    assert(apa_home_hint(APA_HOME_FAILED, true, true, true) == APA_HINT_RETRY);
    for (uint32_t mode = APA_HOME_IDLE; mode <= APA_HOME_FAILED; ++mode) {
        assert(apa_home_hint(mode, false, true, true) == APA_HINT_HIDDEN);
        assert(apa_home_hint(mode, true, false, false) == APA_HINT_CONNECTION);
    }
    assert(apa_home_hint(UINT32_MAX, true, false, false) == APA_HINT_HIDDEN);
    return 0;
}

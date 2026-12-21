#include "pocket_provider.h"
#include "muse_chat.h"

uint32_t apa_muse_read_status(void)
{
    muse_chat_status_t status = {0};
    muse_chat_status(&status);
    switch (status.state) {
    case MUSE_CHAT_NOT_SET: return APA_NEEDS_PAIRING;
    case MUSE_CHAT_OFFLINE: return APA_OFFLINE;
    case MUSE_CHAT_UNTESTED: return APA_READY;
    case MUSE_CHAT_TESTING: return APA_CONNECTING;
    case MUSE_CHAT_REACHABLE: return APA_ONLINE;
    default: return APA_UNAVAILABLE;
    }
}

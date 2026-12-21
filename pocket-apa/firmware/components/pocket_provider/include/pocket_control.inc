static void pocket_register_commands(cJSON *commands)
{
    add_command(commands, "pocket.provider_status",
                "Report the active voice provider, connection state and capabilities.", nullptr, nullptr);
}

static bool pocket_invoke(const char *command, cJSON *, noise_ctrl_session_generation_t generation,
                          const char *request_id)
{
    if (strcmp(command, "pocket.provider_status") != 0) return false;
    const auto info = apa_muse_snapshot(apa_muse_read_status);
    static const char *const states[] = {"unavailable", "needs_pairing", "offline", "connecting", "online", "ready"};
    cJSON *result = cJSON_CreateObject();
    cJSON *payload = cJSON_AddObjectToObject(result, "payload");
    if (!payload || !cJSON_AddBoolToObject(result, "ok", true)
        || !cJSON_AddStringToObject(payload, "provider", "muse")
        || !cJSON_AddNumberToObject(payload, "version", info.abi_version)
        || !cJSON_AddStringToObject(payload, "state", info.availability <= APA_READY ? states[info.availability] : states[0])
        || !cJSON_AddBoolToObject(payload, "voice_input", info.capabilities & APA_VOICE_INPUT)
        || !cJSON_AddBoolToObject(payload, "text_reply", info.capabilities & APA_TEXT_REPLY)
        || !cJSON_AddBoolToObject(payload, "audio_reply", info.capabilities & APA_AUDIO_REPLY)
        || !cJSON_AddBoolToObject(payload, "live_voice_call", info.capabilities & APA_LIVE_VOICE_CALL)) {
        cJSON_Delete(result);
        result = cJSON_Parse(R"({"ok":false,"error":{"code":"out_of_memory","message":"provider status unavailable"}})");
    }
    if (result) queue_result(generation, request_id, result);
    return true;
}
#define PRODUCT_CONTROL_INVOKE pocket_invoke

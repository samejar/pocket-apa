# Use Muse live calls for spoken conversations

## Context

The paired Muse service offers streamed speech during live calls. A voice note returns text. Pocket APA already uses the Mosaico voice task, microphone, speaker, settings and Wi-Fi connection.

## Decision

Enable the SDK’s experimental live-call option for the product. On Mosaico the physical AI button taps to call and holds to send a note. Keep the native speaker controls and SDK timeouts. Use the existing Muse pairing for the audio and expose call support as a separate capability so clients can still identify caption-only voice notes.

## Verification

The host call suite exercises audio capture, streamed playback, captions, disconnects and hang-up using synthetic audio. The simulator checks the product’s call hint and the native call screen. A paired Mosaico must verify service admission, audible playback and microphone gating during a real conversation. [SDK voice call interface](../../../esp32/components/muse/muse_voice_call.h)

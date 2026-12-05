# Phase 2 Bluetooth Source test

Phase 1 is merged as PR #1. The Phase 2 firmware is development code; pairing,
audible playback, persistent reconnect and iPhone multipoint need physical tests.
Compilation, upload and silent-idle smoke checks passed; see
[Phase 2 results](phase2-results.md). The original diagnostics are preserved in `firmware/diagnostics`.

## Build

Run `scripts/bootstrap-a2dp.sh` once to clone the pinned ESP32-A2DP revision into
ignored project-local storage. This does not change Arduino's global libraries or
installed core. Run `scripts/test.sh` and `scripts/compile.sh`. Both application
and diagnostics use Arduino ESP32 core 4.0.0. Use the application build directory
for Phase 2 upload; no full flash or NVS erase is needed.

## Pairing and tone

1. Open serial at 115200. New configurations boot idle with no discovery or audio.
2. Set `target <exact Bluetooth advertised name>` in serial. The name stays in
   device NVS, never in repository configuration. Close any other serial monitor
   before scripted serial access. Do not publish the command or private logs.
3. When prompted by the developer, put the headphones into pairing mode. Keep
   headphone volume low and initially keep them off your ears.
4. Send `start`. The library tries its saved peer up to three times, then scans;
   discovery accepts only an exact configured name. Device names are selection
   hints, not a cryptographic identity. Secure Simple Pairing is enabled.
5. Confirm connection state 2 (connected) and audio state. Output is silent by
   default. Send `tone` for two seconds of stereo 440 Hz PCM at 44.1 kHz. Samples
   are capped at 128/32768 (about -48.16 dBFS), faded at both ends, with additional
   library volume attenuation. `mute` requests silence on the next audio callback.
   Digital attenuation cannot guarantee acoustic loudness across headphone models.
6. Confirm audible tone and absence of artifacts before testing normal wear.
7. Reset the board and confirm reconnect without pairing. Test headphone power
   cycle and unexpected disconnect. Confirm the iPhone remains paired and usable
   simultaneously; record observations rather than assuming multipoint behavior.

A configured device automatically starts/reconnects after reboot, always silent.
Changing target requires a board restart before the source has started. No erase
or forget-bonds command is implemented. If NVS initialization fails, the firmware
stops instead of invoking the library's erase-and-retry recovery.

## Implemented versus verified

Source/discovery/callback/reconnect APIs were inspected in the pinned upstream
headers and implementation. The legacy PCM source path uses the stack's SBC
encoder; this test targets its documented 44.1 kHz stereo 16-bit input. Actual
codec behavior, pairing persistence and headphone compatibility require hardware
observation. No Wi-Fi or hotspot is enabled by this phase. Future Wi-Fi work must
use Station Mode with the existing router.

Host tests check initial silence, sample peak, 440 Hz frequency, bounded duration,
automatic silence after the tone and mute cancellation. They do not test the radio,
SBC output, Bluetooth pairing, acoustic volume, or multipoint behavior.

### Instrumented quiet-playback investigation

`tone1` requests one two-second 440 Hz tone capped at 327/32768 (0.998%) PCM.
`status` reports generator and post-volume peaks/nonzero sample counts, audio state,
library volume and codec-event data. A unity PCM volume controller avoids the
library's exponential software attenuation; headphone volume remains separate.
The earlier instructions describing additional software attenuation apply to the
first test image only. Do not increase above 1% without the user's confirmation.
A codec value of -1 means no negotiated-format event was observed, not a known format.

### Authorized 5% test

The user reported no audible tone at 1% and authorized one 5% replay. `tone5` caps
PCM at 1638/32768 (4.9988%) for two seconds, including 100 ms fade-in/fade-out,
then produces silence automatically. The command rejects playback unless connected
and the library reports volume 32/127. No higher amplitude command is provided.
The user explicitly approved the necessary firmware update/reconnection. If this
is inaudible, investigate SBC delivery, AVRCP synchronization and potential wear
detection before proposing any further amplitude increase. Await user confirmation.

### Idle media and reconnect recovery

Application silence now releases A2DP media with SUSPEND while preserving the
Bluetooth connection. A tone request resumes media and waits for STARTED before
generating samples, then suspends again after the bounded tone and drain margin.
`mute` also requests media suspension. Therefore audio_state=0 with connected=yes
is normal idle operation, not a pairing failure. New tone scripts must check
connection and peer-acknowledged volume, and allow media to resume asynchronously.

For a saved peer, the application overrides the library's unconnected-state handler
to keep paging that peer at most once per 30 seconds instead of exhausting retries
and requiring inquiry discovery. This uses protected virtual APIs inspected in the
pinned library; no global dependency modification or bond erasure is performed.

The application also prevents failed readiness ACKs from falsely moving the
library's internal connecting state to connected. It does not automatically start
media on Bluetooth reconnection; a genuine connected idle link may have no PCM
callback activity until a tone is explicitly requested. Media readiness polling
alone does not claim the receiver's audio slot.

# Phase 2 results — 2026-12-05

## Final acceptance — passed on 2026-12-05

| Criterion | Actual evidence |
| --- | --- |
| Headphone power-cycle recovery | User closed the case and removed earbuds without pairing mode; serial observed disconnect then automatic saved-peer reconnect. |
| Automatic reconnection | Reconnect and peer volume32 acknowledged without start/pair commands; repeated resets and a physical USB power cycle preserved pairing. |
| Simultaneous iPhone and ESP32 | User confirmed phone Connected and audible iPhone music; ESP32 stayed connected with idle media for a 50-second observation. |
| Audio switching without re-pairing | User paused iPhone, heard the authorized 5% ESP32 tone, then resumed and heard iPhone music again. |
| ESP32 power-cycle while iPhone remains connected | User unplugged/replugged USB while iPhone music continued; ESP32 silently reconnected and stayed connected through uptime75s. |

Final tone telemetry: one two-second 440 Hz request with 100 ms fades; peer volume
32/127; generator/post-volume peaks1637; both nonzero interleaved sample counts
176,270. Media resumed to STARTED then automatically suspended. After iPhone music
resumed, ESP32 remained connected from uptime182.217–231.551 s, media suspended,
PCM counter fixed at112,000, heap134,660 bytes and minimum125,504 bytes.
No pairing, amplitude increase, hotspot or Wi-Fi change was needed for these checks.
Earlier failed attempts and fixes are retained below as the engineering record.


## Compilation and host tests

- Arduino ESP32 core 4.0.0 / IDF 6.1.1; ESP32-A2DP pinned at
  83ea80a3c8ea35d3da5707774ed9dc9fa5497482 (1.8.12).
- Application: 1,094,477 bytes program / 42,672 bytes static RAM.
- Preserved diagnostics: 1,068,233 bytes program / 41,888 bytes static RAM.
- Host tests pass: default silence, peak <=128, approximately 440 Hz, exactly
  88,200 generated frames, silence afterward and mute cancellation.

## Actual board smoke test

Normal application upload completed; written hashes verified. No full flash erase
or NVS erase performed. Serial capture after reset verified:

- ESP32-D0WD-V3, 2 cores, flash 4,194,304 bytes, SDK v6.1.1-dirty.
- No target configured: source idle, connected=no, pcm_frames=0.
- Heap 232,440 bytes; minimum heap 225,220 bytes, equal readings at uptime
  2,813 and 10,004 ms.
- `tone` rejected with "headphones not connected".
- `start` rejected with "Set target first".
- Serial port closed after smoke test. No discovery, pairing or sound initiated.

## Pending user-assisted tests

Exact advertised headphone name and pairing-mode confirmation requested.
Discovery/pairing, actual PCM delivery, audible quiet tone, reset/reconnect,
headphone power-cycle recovery and simultaneous iPhone connection remain unverified.
PR #2 stays draft until relevant physical acceptance criteria pass.

## Silent-playback investigation

Headphones connected and the legacy audio callback advanced, but the user could
not hear either initial quiet test. Those observations do not verify audible playback.
Source inspection found an additional software-volume factor of 129/4096 at
volume 32/127, reducing the original 128-sample peak to approximately 4 before SBC.
The callback frame counter alone did not establish that nonzero samples survived.

The development update adds pre/post-volume nonzero sample counts and peaks,
audio state, library volume and observed codec event bytes. The `tone1` command
uses a peak cap of 327/32768 (0.998%), with no additional PCM software gain.
The remote Bluetooth volume is not raised to maximum. The older `tone` command
remains available at 128/32768, now without the earlier double attenuation.
Host tests verify the new peak cap and finite duration. A firmware upload is
necessary because the previous image has no runtime amplitude or telemetry controls;
it interrupts the live session but preserves NVS and saved pairing. Runtime results
for this update are pending; no further amplitude increase is authorized.

### Instrumented 1% test — actual hardware

- Updated image compiled: 1,095,449 bytes program / 42,728 bytes static RAM.
- Normal upload hash verification passed; saved pairing retained, no full erase.
  Firmware replacement necessarily interrupted the connection. It reconnected
  without a new target command or manual pairing procedure.
- Sent exactly one `tone1` command, then mute after the bounded tone completed.
- Generator peak: 326; post-volume peak: 326 (0.9949% of 32768, cap 327).
- Generator and post-volume nonzero counts both 175,978 interleaved samples.
  This establishes actual nonzero PCM reaching the stack callback after gain.
- Audio state: 1 = STARTED. Library/AVRCP volume: 32/127; PCM gain unity.
- Observed codec type 0 = SBC; CIE bytes 21 15 02 2e. Using installed SDK bit
  definitions: 44.1 kHz, joint stereo, 16 blocks, 8 subbands, loudness allocation,
  bitpool range 2–46. Callback input is stereo signed 16-bit PCM.
- No software mute prevented those nonzero samples. Earbud-internal acoustic mute
  cannot be inferred from these counters or the nonzero AVRCP volume alone.
- User confirmation of audibility is pending. No further amplitude increase or
  playback test performed after this single requested tone.

### Authorized 5% faded test — actual hardware

The user reported no audible 1% tone, then approved a necessary firmware update
and saved-pairing reconnect for one 5% test. The updated image compiled at
1,095,777 bytes program / 42,728 bytes static RAM. Host tests passed for peak cap,
100 ms fade envelopes and silence after the two-second tone. Normal upload hashes
verified; no full erase or NVS erase performed.

After reconnection, exactly one `tone5` command was sent. Runtime telemetry:
reported volume 32/127, audio state STARTED, SBC 44.1 kHz joint stereo, generator
and post-volume peaks both 1637/32768 (4.9957%), and both nonzero interleaved sample
counts 176,270. Tone generation terminates automatically; explicit mute also
acknowledged. Serial closed and no further tone or volume change performed.

Audibility awaits user confirmation. If still inaudible, next investigation is
actual SBC delivery, AVRCP volume synchronization and possible earbud wear
detection, rather than further amplitude increases. PCM callback evidence alone
does not establish successful SBC reception or audible headphone output.

### Controlled post-fix playback — user confirmed audible

After automatic saved-pairing reconnection (no new start/pair command), status
confirmed connected=yes, STARTED media, peer-acknowledged volume 32/127 and SBC
44.1 kHz joint stereo. One two-second 440 Hz tone with 100 ms fades at the existing
5% cap produced matching pre/post peaks of 1637 and 176,270 nonzero interleaved
samples. Mute acknowledged. The user confirmed hearing the tone.

This is the first confirmed audible AirBridge media playback. No higher amplitude
or additional audible test was used. The remaining physical gates are headphone
power-cycle recovery and simultaneous iPhone multipoint behavior.

### Remaining acceptance tests — first run

- User closed the case with both earbuds; media suspended, the ESP32 disconnected,
  and its PCM counter stopped.
- User removed earbuds without entering pairing mode, with both Mac and iPhone
  Bluetooth disabled. ESP32 reconnected automatically, obtained peer volume 32,
  reached STARTED and resumed PCM callbacks.
- User enabled iPhone Bluetooth and reported Connected while ESP32 status also
  showed connected=yes. User then confirmed hearing iPhone music.
- Sustained multipoint did not pass: ESP32 disconnected during this step and did
  not recover after iPhone audio was paused. No new pairing was requested.

Source review identified two limitations to address before continuing: the library
exhausts saved-peer retries and falls back to inquiry (paired earbuds may not be
inquiry-discoverable), and application mute left a continuously STARTED silent
A2DP stream. The update keeps a rate-limited saved-peer retry path and suspends
idle media without disconnecting the Bluetooth link. Tone requests resume media,
wait for STARTED, then generate the existing bounded tone and re-suspend afterward.
Compilation/runtime validation of this update is tracked below; multipoint remains
open until repeated physical acceptance passes.

### Multipoint recovery corrections

The pinned library's connecting-state handler also promoted its internal state to
CONNECTED on any media-control ACK, even a failed readiness check. The application
now ignores that inference until its actual A2DP connection state is CONNECTED,
allowing connecting timeouts and saved-peer retries to continue.

The application owns media startup instead of inheriting automatic continuous
SBC silence after connection: readiness ACKs can start media only for an explicit
pending tone. Idle Bluetooth connections can therefore coexist without automatically
claiming the media channel on boot. A tone remains bounded and is followed by media
suspension; pending requests time out rather than being replayed on reconnection.

### Recovery/idle update — actual silent runtime

Updated application compiled at 1,097,477 bytes program / 42,752 bytes static RAM;
host tone-bound tests pass. Normal upload completed with verified hashes, preserving
NVS and pairing. With iPhone Bluetooth left enabled and playback paused, the ESP32
reconnected automatically without pairing or a start command, received peer volume
32, and remained connected from uptime 21.836 to 71.089 seconds. Media remained
suspended (state 0), PCM frames and pre/post sample counters remained zero, and heap
was 135,132 bytes (minimum 127,676). No audible playback was requested.

The next physical check is whether the iPhone still reports Connected after this
recovery. Sustained simultaneous connectivity and audio switching are still pending;
ESP32-only telemetry cannot establish the phone's connection state.

# Silent playback investigation

User observation: connection notification is audible; application tones at 0.39%,
1% and 5% were not. No further audible playback or amplitude increase is authorized.

## Evidence boundaries

Previous tests measured nonzero PCM before/after application gain and STARTED
state. These are not proof of encoded SBC delivery or earbud playback. The original
software attenuation was real, but removing it did not establish audible playback.
Volume 32/127 was initially a library-local value, not a confirmed peer response:
`set_volume()` sends an AVRCP command only when already connected.

## Version-matched source review

- ESP32-A2DP commit 83ea80a3c8ea35d3da5707774ed9dc9fa5497482, Arduino core 4.0.0,
  installed SDK reports v6.1.1-dirty. Upstream tag sources are a reference; the
  installed prebuilt archive remains the runtime authority.
- [Official minimal example](https://github.com/pschatzmann/ESP32-A2DP/blob/83ea80a3c8ea35d3da5707774ed9dc9fa5497482/examples/bt_music_sender/bt_music_sender.ino)
  uses interleaved signed 16-bit stereo Frame callbacks at 44.1 kHz, returns frame
  count, and sets volume before start. Its loud generator is not run here.
- The library converts frame count to bytes (4 per frame), applies volume, and
  returns bytes to IDF. Our application uses that same format and count contract.
- [IDF source](https://github.com/espressif/esp-idf/blob/v6.1.1/components/bt/host/bluedroid/btc/profile/std/a2dp/btc_a2dp_source.c)
  feeds PCM into SBC_Encoder, queues encoded buffers, and uses AVDTP for delivery.
- [AVDTP source](https://github.com/espressif/esp-idf/blob/v6.1.1/components/bt/host/bluedroid/stack/avdt/avdt_api.c)
  owns submitted BT_HDR buffers. Diagnostic wrappers must not modify or free them.

## Silence-only isolation firmware

`firmware/pipeline_diagnostics` replaces custom tone/gain code with memset-zero
Frame callbacks on the official source path. It cannot generate a tone. It preserves
saved pairing and NVS. It logs callback counts, frame sizes, execution/gap timing,
media ACK/state events, codec events, AVRCP capabilities and actual peer volume
responses. It explicitly requests absolute volume 32 once after connection while
PCM stays silent, distinguishing local state from peer acknowledgment.

`PacketHooks.h` uses linker wrappers, version-checked against IDF 6.1.1 source and
installed symbols, to count SBC_Encoder calls, AVDT_WriteReqOpt submissions/results,
outgoing HCI ACL/RTP/SBC media packets and controller completed-packet events.
Wrappers delegate unchanged to original functions. Controller completions include
other ACL traffic and do not prove the peer decoded audio. Packet classification
covers unfragmented basic RTP/SBC packets; fragmented packets are not classified.
A short encoded-silence sample is printed for independent decoder validation.

Build with `scripts/compile-pipeline-diagnostics.sh`. No global library/core changes
are required. Runtime results and final root-cause assessment are pending.

## First silent hardware trace

At uptime 46.046 s: 8,329 callbacks/encoder invocations, each requesting 128 stereo
frames (512 PCM bytes); 1,612 AVDTP packets, zero submission errors, 1,612 classified
outgoing HCI/RTP/SBC packets, zero sequence gaps. Controller completed-packet count
1,658 includes signaling. In the steady interval 24.024–46.046 s the callback rate
is approximately 44.1 kframes/s. Maximum callback execution 46 us; maximum gap
27.053 ms, consistent with batched feeding rather than one evenly spaced callback
per SBC frame. Heap remained about 134.5 KB after startup (short allocation dips).

Media readiness first returned failure before a later ready/start success, followed
by STARTED with no observed suspend. This is a startup transition, not a sustained
media failure. Negotiated codec: SBC 44.1 kHz joint stereo, 16 blocks, 8 subbands,
bitpool 46. Two captured 105-byte SBC frames independently decoded with installed
FFmpeg to 512 signed 16-bit samples, all zero: valid encoded silence.

AVRCP capabilities included volume-change notifications (0x2000), but no volume
notification was observed. Before explicit synchronization peer volume was unknown
(-1). The explicit post-connection command received PEER_VOLUME_RESPONSE=32.
Thus local volume alone was an insufficient earlier check. This is a plausible
playback-control fault, not proof that the earlier earbud volume was zero.

Next self-test: encode a bounded nonzero 440 Hz PCM sequence before Bluetooth
initialization, send encoded bytes only over serial, and independently decode them.
This tests the installed encoder without transmitting nonzero audio. Diagnostic-only
encoder ABI is mirrored from the exact upstream header, with compile-time layout
checks. No core downgrade or native ESP-IDF migration has been justified so far.

## Offline nonzero encoder result

The installed SBC encoder encoded 128 frames from a 327-peak 440 Hz stereo PCM
sequence before Bluetooth started. The bytes were captured only over serial.
`analyze-sbc-capture.py` recovered all 128 unique 105-byte frames and decoded them
with FFmpeg: 16,384 stereo PCM frames, 44.1 kHz, frequency 440.015754 Hz, peak 328,
RMS 230.1424, maximum channel difference 2. Minor reconstruction overshoot is a
lossy-codec effect; this signal was never transmitted. Encoded Bluetooth silence
again decoded to all-zero PCM. This verifies the installed encoder ABI/format and
rules out an encoder that simply converts all input to silence.

The minimal firmware removes QuietTone, custom gain and application command parsing
from the live Bluetooth path. Its packet flow is healthy. Earlier application PCM
observations and host tone tests agree with the official callback contract. There
is no evidence requiring a core downgrade, new audio framework or hardware change.
A short silent trace does not establish long-run coexistence performance.

## Playback control changes

The application now explicitly sends AVRCP absolute volume 32 after connection,
records peer responses separately from its local volume, and rejects tone commands
until peer volume 32 and STARTED media are observed. This fixes a definite control
and diagnostic gap; the old earbud-side volume is unknown, so it is not yet proven
to be the sole cause of inaudibility.

The library initializes its AVRCP target only when a passthrough callback is set.
Earlier target-event silence therefore could not rule out receiver media commands.
A passive callback is now enabled in both diagnostic and application firmware.
No audible playback is initiated by this change.

## Wear detection and remaining limits

The [manufacturer product specifications](https://www.baseus.com/products/bass-bp1-pro-in-ear-tws-earbuds)
confirm SBC support; no positive confirmation of in-ear detection was found in the
primary material reviewed. Do not infer that wear detection is either present or
absent. Internal earbud gating, fit/acoustic audibility and peer decoder behavior
cannot be determined from ESP32 PCM counters or controller packet completions.
The user has so far described desk/near-ear tests, not a fitted, known-good playback
comparison. That receiver-side comparison is the next useful physical test after
volume synchronization, rather than another amplitude increase.

## Reproduce without playing sound

- Build: `scripts/compile-pipeline-diagnostics.sh` (installed core 4.0.0 / IDF 6.1.1).
- Flash the pipeline diagnostic using normal upload, preserving NVS.
- Capture serial privately from reset for at least 48 seconds; keep all raw logs ignored.
- Run `python3 scripts/analyze-sbc-capture.py <local-capture>` for the offline signal.
- Add `--kind silence` for the radio-bound silent sample. FFmpeg must already be available.
- Neither analysis command plays audio. Keep SBC/PCM artifacts in ignored `.local`.

## Corrected application runtime verification

Normal upload verified; no full/NVS erase. On reset, saved pairing reconnected.
At uptime 20.019 s local volume was 32 and confirmed peer volume 32, after an
explicit command returned ESP_OK and a peer acknowledgment arrived. Media became
STARTED; at 30.020 and 40.021 s callback frame counts were 361,088 and 801,536.
Pre/post-volume peaks and nonzero counts remained zero: no audible test command
was sent. Heap was 134,512 bytes, minimum 125,496 bytes. Both application and
standalone diagnostics compile; host tests and independent SBC analyses pass.

## Current assessment and physical gate

A definite AVRCP synchronization/observability gap is fixed. It is the strongest
actionable playback-control candidate, but absence of an earlier peer-volume
measurement prevents proving it caused all earlier silence. Software-visible
encoder/format/packet flow is healthy in the tests performed. Remaining receiver
questions (internal rendering, wear/fit gating, actual audible level, and peer
SBC decode behavior) require a physical baseline; they cannot be settled from
controller-completion events alone.

Requested next: temporarily unplug ESP32 so its silent active A2DP stream cannot
compete through multipoint, properly wear both earbuds, and play known audio on
an iPhone at low volume. Report audibility and any actual Baseus-app wear-detection
setting. No additional ESP32 tone or amplitude increase is requested or initiated.
PR #2 remains draft and audible playback acceptance remains open.

## User-provided receiver baseline

The user reports normal familiar-audio playback from the iPhone: one volume bar
is almost muted, two bars are audible, matching previous behavior. The user also
believes this model has no in-ear sensor; manufacturer confirmation is still absent.
This lowers the likelihood of a generally faulty/muted earbud output path or wear
sensor being the principal cause. It does not exercise the ESP32's SBC decoder path
because the iPhone's negotiated codec was not measured.

With the available tools, no on-board non-audible method can establish the earbud's
actual decoded/acoustic output. An over-the-air Bluetooth analyzer or receiver-side
telemetry is not available, and neither is required or added to the project. The
verified source-side boundary is valid SBC at AVDTP, outgoing HCI media and controller
completion. AVRCP synchronization is fixed and peer-confirmed; whether that fixes
audibility remains untested. The remaining next step is a controlled receiver-side
comparison after synchronization, not another automatic 440 Hz/amplitude escalation.
Do not mark audible playback accepted or merge PR #2 on the present evidence.

## Controlled post-fix audible result

The user authorized one post-fix replay and reconnected the ESP32 with iPhone
Bluetooth disabled. Without resetting, flashing, issuing start, or re-pairing,
serial status showed connected=yes, STARTED media, and separately confirmed peer
volume 32/127. Exactly one two-second 440 Hz tone at the existing 5% cap with
100 ms fades was requested, followed by acknowledged mute.

Measured generator/post-volume peaks were both 1637/32768; nonzero interleaved
sample counts were both 176,270. Codec remained SBC 44.1 kHz joint stereo.
The user explicitly confirmed: "Yes, I heard it".

This resolves the observed silent-playback failure in the post-fix configuration.
The evidence supports the AVRCP playback-control/synchronization fault as the
likely cause; it does not isolate every receiver state change as a strict A/B
experiment. No core downgrade, amplitude above 5%, or custom encoder was needed.
No further audible test was initiated. Headphone power-cycle recovery and iPhone
multipoint acceptance remain separate, pending physical tests.

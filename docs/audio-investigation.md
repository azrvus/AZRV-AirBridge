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

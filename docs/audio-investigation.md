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

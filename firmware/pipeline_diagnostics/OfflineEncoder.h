#pragma once
#include <Arduino.h>
#include <cmath>
// Diagnostic-only mirror of SBC_ENC_PARAMS from ESP-IDF v6.1.1
// external/sbc/encoder/include/sbc_encoder.h, with default SDK configuration:
// joint stereo included, one frame, inline PCM buffer. No radio API is called.
struct OfflineSbcParams {
  int16_t frequency, mode, subbands, channels, blocks, allocation, bitpool;
  uint16_t bitrate;
  uint8_t sbcMode, packets;
  int16_t join[8], maxBitNeed, scale[16];
  int16_t *nextPcm;
  int16_t pcm[256], scratch[16];
  int32_t subbandBuffer[256];
  int16_t bits[16];
  uint8_t *packet, *nextPacket;
  uint16_t header, packetLength;
};
static_assert(sizeof(void*)==4 && sizeof(OfflineSbcParams)==1684, "Offline encoder ABI differs");
static_assert(offsetof(OfflineSbcParams,pcm)==72 && offsetof(OfflineSbcParams,packet)==1672, "Offline field offsets differ");
extern "C" void SBC_Encoder_Init(void*);
extern "C" void SBC_Encoder(void*);
static void offlineEncoderTest() {
  static OfflineSbcParams context{};
  static uint8_t output[512];
  context.frequency=2; context.mode=3; context.subbands=8; context.channels=2;
  context.blocks=16; context.allocation=0; context.bitrate=290; context.sbcMode=0;
  SBC_Encoder_Init(&context);
  Serial.println("OFFLINE_BEGIN nonzero PCM encoded only to serial; Bluetooth not started");
  for (unsigned block=0;block<128;++block) {
    for (unsigned frame=0;frame<128;++frame) {
      const int16_t sample=327.0f*std::sin(6.28318530718f*440.0f*(block*128+frame)/44100.0f);
      context.pcm[2*frame]=sample;context.pcm[2*frame+1]=sample;
    }
    context.packet=output; SBC_Encoder(&context);
    if (context.packetLength>sizeof(output)) { Serial.println("OFFLINE_ABI_ERROR"); return; }
    Serial.printf("OFFLINE_SBC index=%u bytes=%u hex=",block,context.packetLength);
    for (unsigned i=0;i<context.packetLength;++i) Serial.printf("%02x",output[i]);
    Serial.println();
  }
  Serial.println("OFFLINE_END; all radio-bound PCM remains zero");
}

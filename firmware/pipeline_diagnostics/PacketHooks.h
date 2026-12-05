#pragma once
#include <Arduino.h>
#include <atomic>
#include <esp_bt.h>
// Private diagnostic ABI, verified against ESP-IDF v6.1.1. Never used by release builds.
struct TraceBtHeader { uint16_t event, len, offset, layer; };
static_assert(sizeof(TraceBtHeader) == 8, "Unexpected buffer ABI");
std::atomic<uint32_t> encodedCalls{0}, avdtCalls{0}, avdtErrors{0}, avdtBytes{0};
std::atomic<uint32_t> hciMedia{0}, hciBytes{0}, completedPackets{0}, sequenceGaps{0};
std::atomic<uint32_t> lastRtpTimestamp{0};
uint8_t firstSbc[256];
std::atomic<uint16_t> firstSbcLen{0};
extern "C" void __real_SBC_Encoder(void *);
extern "C" void __wrap_SBC_Encoder(void *context) {
  __real_SBC_Encoder(context); encodedCalls.fetch_add(1);
}
extern "C" uint16_t __real_AVDT_WriteReqOpt(uint8_t, TraceBtHeader *, uint32_t, uint8_t, uint8_t);
extern "C" uint16_t __wrap_AVDT_WriteReqOpt(uint8_t h, TraceBtHeader *b, uint32_t ts, uint8_t pt, uint8_t opt) {
  avdtCalls.fetch_add(1);
  if (b) {
    avdtBytes.fetch_add(b->len);
    const uint8_t *p = reinterpret_cast<const uint8_t *>(b + 1) + b->offset;
    // SBC media payload header followed by first complete encoded frame(s).
    if (!firstSbcLen.load() && b->len > 5 && p[1] == 0x9c) {
      uint16_t size = b->len - 1;
      if (size > sizeof(firstSbc)) size = sizeof(firstSbc);
      memcpy(firstSbc, p + 1, size); firstSbcLen.store(size);
    }
  }
  const uint16_t result = __real_AVDT_WriteReqOpt(h,b,ts,pt,opt);
  if (result) avdtErrors.fetch_add(1);
  return result;
}
extern "C" void __real_esp_vhci_host_send_packet(uint8_t *, uint16_t);
extern "C" void __wrap_esp_vhci_host_send_packet(uint8_t *p, uint16_t len) {
  if (len > 26 && p[0] == 2 && (p[9] & 0xc0) == 0x80 && p[22] == 0x9c) {
    static bool first = true; static uint16_t previous = 0;
    const uint16_t seq = (p[11] << 8) | p[12];
    if (!first && static_cast<uint16_t>(previous + 1) != seq) sequenceGaps.fetch_add(1);
    first = false; previous = seq;
    lastRtpTimestamp.store((uint32_t(p[13])<<24)|(uint32_t(p[14])<<16)|(uint32_t(p[15])<<8)|p[16]);
    hciMedia.fetch_add(1); hciBytes.fetch_add(len);
  }
  __real_esp_vhci_host_send_packet(p,len);
}
static esp_vhci_host_callback_t hostCallbacks;
static void sendAvailable() { if (hostCallbacks.notify_host_send_available) hostCallbacks.notify_host_send_available(); }
static int receivePacket(uint8_t *p, uint16_t len) {
  if (len >= 4 && p[0] == 4 && p[1] == 0x13) {
    for (unsigned i = 0; i < p[3] && 8 + 4*i <= len; ++i)
      completedPackets.fetch_add(p[6+4*i] | (uint16_t(p[7+4*i])<<8));
  }
  return hostCallbacks.notify_host_recv ? hostCallbacks.notify_host_recv(p,len) : 0;
}
extern "C" esp_err_t __real_esp_vhci_host_register_callback(const esp_vhci_host_callback_t *);
extern "C" esp_err_t __wrap_esp_vhci_host_register_callback(const esp_vhci_host_callback_t *c) {
  hostCallbacks = *c;
  static esp_vhci_host_callback_t instrumented{sendAvailable,receivePacket};
  return __real_esp_vhci_host_register_callback(&instrumented);
}

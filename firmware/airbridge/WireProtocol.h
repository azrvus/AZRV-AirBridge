#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
namespace airbridge {
constexpr size_t kHeader = 24, kTag = 16, kFrames = 240, kPcmBytes = 960;
constexpr size_t kMaxPacket = kHeader + kPcmBytes + kTag;
constexpr uint16_t kPort = 31990;
enum Kind : uint8_t { Hello=1, Challenge=2, Audio=3, End=4, Busy=5, Ack=6 };
inline uint16_t get16(const uint8_t *p) { return (uint16_t(p[0])<<8)|p[1]; }
inline uint32_t get32(const uint8_t *p) { return (uint32_t(get16(p))<<16)|get16(p+2); }
inline uint64_t get64(const uint8_t *p) { return (uint64_t(get32(p))<<32)|get32(p+4); }
inline void put16(uint8_t *p,uint16_t n) { p[0]=n>>8;p[1]=n; }
inline void put32(uint8_t *p,uint32_t n) { put16(p,n>>16);put16(p+2,n); }
inline void put64(uint8_t *p,uint64_t n) { put32(p,n>>32);put32(p+4,n); }
struct PacketView { uint8_t kind; uint64_t session; uint32_t sequence; uint16_t frames; const uint8_t *payload; size_t payloadSize; };
inline bool decode(const uint8_t *p,size_t n,PacketView &v) {
  if (!p || n<kHeader+kTag || n>kMaxPacket || memcmp(p,"AZAB",4) || p[4]!=1 || get16(p+6) || get16(p+22)) return false;
  v={p[5],get64(p+8),get32(p+16),get16(p+20),p+kHeader,n-kHeader-kTag};
  switch(v.kind) {
    case Hello: return !v.session&&!v.sequence&&!v.frames&&v.payloadSize==16;
    case Challenge: return v.session&&!v.sequence&&!v.frames&&v.payloadSize==32;
    case Audio: return v.session&&v.frames==kFrames&&v.payloadSize==kPcmBytes;
    case End: return v.session&&!v.frames&&!v.payloadSize;
    case Busy: return !v.session&&!v.sequence&&!v.frames&&v.payloadSize==16;
    case Ack: return v.session&&!v.frames&&v.payloadSize==16;
    default: return false;
  }
}
inline void header(uint8_t *p,uint8_t kind,uint64_t session,uint32_t sequence,uint16_t frames) {
  memcpy(p,"AZAB",4);p[4]=1;p[5]=kind;put16(p+6,0);put64(p+8,session);put32(p+16,sequence);put16(p+20,frames);put16(p+22,0);
}
// Single-session strict monotonic acceptance: duplicate/reordered packets rejected.
// A fresh random session/key permits sequence zero after reconnect or reboot.
struct Sequence {
  uint32_t next=0;
  bool exhausted=false;
  bool accept(uint32_t n,uint32_t &missing) {
    if (exhausted || n<next) return false;
    missing=n-next;
    if (n==UINT32_MAX) exhausted=true;
    else next=n+1;
    return true;
  }
};
}

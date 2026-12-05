#include "../firmware/airbridge/WireProtocol.h"
#include <array>
#include <cassert>
#include <random>
int main() {
  std::array<uint8_t,airbridge::kMaxPacket> packet{};
  airbridge::header(packet.data(),airbridge::Audio,0x0102030405060708ULL,0x11223344,240);
  const uint8_t golden[24]={0x41,0x5a,0x41,0x42,1,3,0,0,1,2,3,4,5,6,7,8,0x11,0x22,0x33,0x44,0,0xf0,0,0};
  assert(memcmp(packet.data(),golden,sizeof(golden))==0);
  airbridge::PacketView view{};
  assert(airbridge::decode(packet.data(),packet.size(),view));
  assert(view.session==0x0102030405060708ULL && view.sequence==0x11223344 && view.payloadSize==960);
  for(size_t n=0;n<packet.size();++n) assert(!airbridge::decode(packet.data(),n,view));
  airbridge::Sequence sequence; uint32_t missing=0;
  assert(sequence.accept(0,missing)&&!missing);
  assert(!sequence.accept(0,missing));
  assert(sequence.accept(3,missing)&&missing==2);
  assert(!sequence.accept(2,missing));
  assert(sequence.accept(UINT32_MAX,missing));
  assert(!sequence.accept(UINT32_MAX,missing));
  std::mt19937 random(42);
  std::array<uint8_t,1100> fuzz{};
  for(int i=0;i<10000;++i) { for(auto &b:fuzz)b=random(); airbridge::decode(fuzz.data(),random()%fuzz.size(),view); }
}

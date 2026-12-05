#pragma once
#include <atomic>
#include <cmath>
#include <cstdint>

// Single audio-callback consumer; loop/connection callbacks only post commands.
// Peak 128/32768 (-48.16 dBFS), 440 Hz, two seconds at the legacy PCM rate.
class QuietTone {
 public:
  static constexpr uint32_t kRate = 44100;
  static constexpr uint32_t kFrames = 2 * kRate;
  void trigger() { command_.store(1); }
  void triggerOnePercent() { command_.store(3); }
  void mute() { command_.store(2); }
  int16_t next() {
    const int command = command_.exchange(0);
    if (command == 2) position_ = kFrames;
    if (command == 1 || command == 3) {
      amplitude_ = command == 3 ? 327 : 128;
      position_ = 0;
    }
    if (position_ >= kFrames) return 0;
    constexpr uint32_t ramp = 441;  // 10 ms fades avoid abrupt tone edges.
    const float fadeIn = static_cast<float>(position_) / ramp;
    const float fadeOut = static_cast<float>(kFrames - 1 - position_) / ramp;
    float envelope = fadeIn < 1.0f ? fadeIn : 1.0f;
    if (fadeOut < envelope) envelope = fadeOut;
    const float phase = 6.28318530718f * 440.0f *
                        static_cast<float>(position_ % kRate) / kRate;
    ++position_;
    return static_cast<int16_t>(static_cast<float>(amplitude_) * envelope * std::sin(phase));
  }
 private:
  std::atomic<int> command_{0};
  uint32_t position_ = kFrames;
  int16_t amplitude_ = 128;
};

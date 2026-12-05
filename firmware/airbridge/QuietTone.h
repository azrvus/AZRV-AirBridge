#pragma once
#include <atomic>
#include <cmath>
#include <cstdint>

// Single audio-callback consumer; loop/connection callbacks only post commands.
// Explicit 0.39%, 1%, and 5%-capped 440 Hz tests; two seconds at legacy PCM rate.
class QuietTone {
 public:
  static constexpr uint32_t kRate = 44100;
  static constexpr uint32_t kFrames = 2 * kRate;
  void trigger() { command_.store(1); }
  void triggerOnePercent() { command_.store(3); }
  void triggerFivePercent() { command_.store(4); }
  void mute() { command_.store(2); }
  int16_t next() {
    const int command = command_.exchange(0);
    if (command == 2) position_ = kFrames;
    if (command == 1 || command == 3 || command == 4) {
      amplitude_ = command == 4 ? 1638 : (command == 3 ? 327 : 128);
      ramp_ = command == 4 ? 4410 : 441;
      position_ = 0;
    }
    if (position_ >= kFrames) return 0;
    const uint32_t ramp = ramp_; // 100 ms fades for 5%; 10 ms for earlier tests.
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
  uint32_t ramp_ = 441;
};

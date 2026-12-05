#include "../firmware/airbridge/QuietTone.h"
#include <cassert>
#include <cstdlib>
#include <iostream>
int main() {
  QuietTone tone;
  for (int i = 0; i < 1000; ++i) assert(tone.next() == 0);
  tone.trigger();
  int peak = 0, crossings = 0;
  int16_t previous = 0;
  for (uint32_t i = 0; i < QuietTone::kFrames; ++i) {
    const auto sample = tone.next();
    assert(std::abs(static_cast<int>(sample)) <= 128);
    if (sample > 0 && previous <= 0) ++crossings;
    if (std::abs(static_cast<int>(sample)) > peak) peak = std::abs(static_cast<int>(sample));
    previous = sample;
  }
  assert(peak >= 126 && crossings >= 878 && crossings <= 882);
  for (int i = 0; i < 1000; ++i) assert(tone.next() == 0);
  tone.trigger();
  for (int i = 0; i < 1000; ++i) tone.next();
  tone.mute();
  for (int i = 0; i < 1000; ++i) assert(tone.next() == 0);
  // A later mute cancels a pending trigger before the callback consumes it.
  tone.trigger(); tone.mute(); assert(tone.next() == 0);
  tone.triggerOnePercent();
  peak = 0;
  for (uint32_t i = 0; i < QuietTone::kFrames; ++i) {
    const int sample = std::abs(static_cast<int>(tone.next()));
    assert(sample <= 327);
    if (sample > peak) peak = sample;
  }
  assert(peak >= 325 && tone.next() == 0);
  tone.triggerFivePercent();
  peak = 0;
  for (uint32_t i = 0; i < QuietTone::kFrames; ++i) {
    const int sample = std::abs(static_cast<int>(tone.next()));
    assert(sample <= 1638);
    if (i < 441 || i >= QuietTone::kFrames - 441) assert(sample <= 164);
    if (sample > peak) peak = sample;
  }
  assert(peak >= 1636 && tone.next() == 0);
  for (int i = 0; i < 1000; ++i) assert(tone.next() == 0);
  std::cout << "Quiet tone: silence, peak bound, frequency, duration and mute passed\n";
}

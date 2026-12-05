# Phase 2 results — 2026-12-05

## Compilation and host tests

- Arduino ESP32 core 4.0.0 / IDF 6.1.1; ESP32-A2DP pinned at
  83ea80a3c8ea35d3da5707774ed9dc9fa5497482 (1.8.12).
- Application: 1,094,477 bytes program / 42,672 bytes static RAM.
- Preserved diagnostics: 1,068,233 bytes program / 41,888 bytes static RAM.
- Host tests pass: default silence, peak <=128, approximately 440 Hz, exactly
  88,200 generated frames, silence afterward and mute cancellation.

## Actual board smoke test

Normal application upload completed; written hashes verified. No full flash erase
or NVS erase performed. Serial capture after reset verified:

- ESP32-D0WD-V3, 2 cores, flash 4,194,304 bytes, SDK v6.1.1-dirty.
- No target configured: source idle, connected=no, pcm_frames=0.
- Heap 232,440 bytes; minimum heap 225,220 bytes, equal readings at uptime
  2,813 and 10,004 ms.
- `tone` rejected with "headphones not connected".
- `start` rejected with "Set target first".
- Serial port closed after smoke test. No discovery, pairing or sound initiated.

## Pending user-assisted tests

Exact advertised headphone name and pairing-mode confirmation requested.
Discovery/pairing, actual PCM delivery, audible quiet tone, reset/reconnect,
headphone power-cycle recovery and simultaneous iPhone connection remain unverified.
PR #2 stays draft until relevant physical acceptance criteria pass.

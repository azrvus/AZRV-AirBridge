# Phase 1 hardware results — 2026-12-05

Board: connected ESP32 DEVKIT V1, USB serial. Personal device addresses omitted.

## Actual hardware test

- ESP32-D0WD-V3 revision 3.1, 2 cores; 4,194,304-byte flash.
- Arduino core 4.0.0, SDK reports `v6.1.1-dirty` (installed package version string).
- Normal Arduino upload completed and data hashes verified. Only upload sectors
  were erased; no full erase, NVS erase, or credential reset was requested.
- Initial diagnostics failed controller init with ESP_ERR_INVALID_STATE. Core 4
  releases Classic memory unless usage is declared before Arduino initialization.
- Fixed by including the core's Classic allocation marker and using
  `btStartMode(BT_MODE_CLASSIC_BT)` to match controller init/enable modes.
- Corrected image: 1,068,233 bytes program, 41,888 bytes static RAM.
- Runtime initial heap: 233,712 bytes.
- Controller enabled: yes. Bluedroid init/enable: ESP_OK.
- A2DP callback registration and Source initialization request: ESP_OK.
- Asynchronous profile event: 1, equal to ESP_A2D_INIT_SUCCESS in installed headers.
- Post-init heap: 152,524 bytes; minimum heap: 150,564 bytes. Identical readings
  at uptime 6,771 / 11,771 / 16,771 ms in the reset capture.

## Observations and limits

Boot reports an invalid existing core-dump checksum. It was present before the
fix, does not prevent initialization, and has not been erased. Serial reset capture
also contained corrupt/repeated boot bytes; only complete diagnostic lines are
reported above. Native Arduino monitor independently reported the same heap
values at uptime 61,771 and 66,771 ms, but also showed repeated fragments.
Serial capture quality needs further investigation; long-run stability is not
claimed. Raw captures remain ignored and are not committed.

This verifies chip compatibility and runtime A2DP Source initialization only.
Discovery, headphone pairing, audio, persistence, multipoint, Wi-Fi coexistence,
long-run stability and latency remain Phase 2+ tests.

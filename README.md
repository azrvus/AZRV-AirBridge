# AZRV AirBridge

**Pair once. Switch freely.** — by AZRV

An open-source Wi-Fi-to-Bluetooth audio bridge for the original ESP32 DEVKIT V1.
Keep headphones paired to an iPhone and the ESP32 while macOS and Asahi Linux
send desktop audio through the existing home router.

## Planned architecture

macOS virtual audio output / Linux PipeWire → authenticated local UDP PCM →
ESP32 station-mode Wi-Fi and jitter buffer → Bluetooth Classic A2DP Source → headphones.

No cloud service, browser streaming, or dedicated hotspot is planned.
Stereo 16-bit PCM to SBC playback and iPhone multipoint are verified on the
available hardware. Wi-Fi/Bluetooth coexistence and actual latency remain to be measured.

## Development status

Phase 1 hardware and runtime A2DP Source initialization are verified.
Phase 2 now has user-confirmed audible SBC playback, persistent reconnect and
bidirectional iPhone/ESP32 multipoint switching. The five physical acceptance checks passed; build/test status is tracked in
[PR #2](https://github.com/azrvus/AZRV-AirBridge/pull/2). Wi-Fi streaming and desktop system-audio clients are not
yet implemented.

See [progress](PROGRESS.md), [Bluetooth setup](docs/bluetooth.md),
[hardware results](docs/phase2-results.md) and [pipeline investigation](docs/audio-investigation.md).

## License

MIT © 2026 AZRV

Build instructions: [hardware setup](docs/hardware.md).
Dependency findings: [architecture](docs/architecture.md).

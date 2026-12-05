# AZRV AirBridge

**Pair once. Switch freely.** — by AZRV

An open-source Wi-Fi-to-Bluetooth audio bridge for the original ESP32 DEVKIT V1.
Keep headphones paired to an iPhone and the ESP32 while macOS and Asahi Linux
send desktop audio through the existing home router.

## Planned architecture

macOS virtual audio output / Linux PipeWire → authenticated local UDP PCM →
ESP32 station-mode Wi-Fi and jitter buffer → Bluetooth Classic A2DP Source → headphones.

No cloud service, browser streaming, or dedicated hotspot is planned.
Stereo 16-bit PCM and SBC are initial targets. Radio coexistence, latency, and
multipoint behavior require physical testing; no playback capability is claimed yet.

## Development status

Phase 1: chip identity and runtime A2DP Source initialization verified.
Phase 2: Bluetooth Source discovery, reconnect and quiet-tone code in development;
headphone test-tone playback is confirmed audible after the AVRCP synchronization
fix. Headphone power-cycle recovery and iPhone multipoint tests remain pending.
See [pipeline findings](docs/audio-investigation.md). See [Bluetooth testing](docs/bluetooth.md). See [hardware results](docs/phase1-results.md). See [PROGRESS.md](PROGRESS.md).

## License

MIT © 2026 AZRV

Build instructions: [hardware setup](docs/hardware.md).
Dependency findings: [architecture](docs/architecture.md).

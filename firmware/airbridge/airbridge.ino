// AZRV AirBridge — Phase 2. Bluetooth Source only; networking comes later.
#include <Arduino.h>
#include <BluetoothA2DPSource.h>
#include <Preferences.h>
#include <nvs_flash.h>
#include <esp_log.h>
#include <atomic>
#include "QuietTone.h"

#if !defined(CONFIG_IDF_TARGET_ESP32)
#error "AirBridge requires the verified original ESP32"
#endif

// Upstream's default init_nvs may erase NVS after certain errors. Never do that
// automatically on the user's board; fail closed and preserve existing storage.
std::atomic<uint32_t> postNonzero{0};
std::atomic<int> postPeak{0};
std::atomic<uint32_t> preNonzero{0};
std::atomic<int> prePeak{0};
std::atomic<int> confirmedPeerVolume{-1};
std::atomic<bool> avrcConnected{false};
std::atomic<uint32_t> connectedSince{0};
std::atomic<int> codecType{-1};
std::atomic<uint32_t> codecBytes{0};
A2DPNoVolumeControl unityPcm;
class AirBridgeSource : public BluetoothA2DPSource {
 public:
  void diagnostics() {
    Serial.printf("volume=%d/127 peer_volume=%d software_gain=unity audio_state=%d codec=%d sbc_cie=%08x pre_peak=%d pre_nonzero=%u post_peak=%d post_nonzero=%u\n",
                  get_volume(), confirmedPeerVolume.load(), get_audio_state(), codecType.load(), codecBytes.load(),
                  prePeak.load(), preNonzero.load(), postPeak.load(), postNonzero.load());
  }
 protected:
  void app_rc_ct_callback(esp_avrc_ct_cb_event_t event, esp_avrc_ct_cb_param_t *param) override {
    if (event == ESP_AVRC_CT_CONNECTION_STATE_EVT) avrcConnected.store(param->conn_stat.connected);
    if (event == ESP_AVRC_CT_SET_ABSOLUTE_VOLUME_RSP_EVT) {
      confirmedPeerVolume.store(param->set_volume_rsp.volume);
      Serial.printf("Peer acknowledged volume: %u/127\n",param->set_volume_rsp.volume);
    }
    if (event == ESP_AVRC_CT_CHANGE_NOTIFY_EVT && param->change_ntf.event_id == ESP_AVRC_RN_VOLUME_CHANGE) {
      confirmedPeerVolume.store(param->change_ntf.event_parameter.volume);
      Serial.printf("Peer volume notification: %u/127\n",param->change_ntf.event_parameter.volume);
    }
    BluetoothA2DPSource::app_rc_ct_callback(event,param);
  }
  int32_t get_audio_data_volume(uint8_t *data, int32_t len) override {
    const int32_t result = BluetoothA2DPSource::get_audio_data_volume(data, len);
    int peak = 0; uint32_t nonzero = 0;
    for (int32_t i = 0; i + 1 < result; i += 2) {
      int16_t sample; memcpy(&sample, data + i, sizeof(sample));
      const int magnitude = sample < 0 ? -static_cast<int>(sample) : sample;
      if (magnitude > peak) peak = magnitude;
      if (sample) ++nonzero;
    }
    if (peak > postPeak.load()) postPeak.store(peak);
    postNonzero.fetch_add(nonzero);
    return result;
  }
  void app_a2d_callback(esp_a2d_cb_event_t event, esp_a2d_cb_param_t *param) override {
    if (event == ESP_A2D_AUDIO_CFG_EVT) {
      codecType.store(param->audio_cfg.mcc.type);
      uint32_t bytes = 0;
      memcpy(&bytes, &param->audio_cfg.mcc.cie, sizeof(bytes));
      codecBytes.store(bytes);
    }
    BluetoothA2DPSource::app_a2d_callback(event, param);
  }
  void init_nvs() override { ESP_ERROR_CHECK(nvs_flash_init()); }
};
AirBridgeSource source;
Preferences preferences;
QuietTone testTone;
std::atomic<bool> connected{false};
std::atomic<uint32_t> pcmFrames{0};
String target;
bool started = false;
bool storageReady = false;

int32_t audioFrames(Frame *frames, int32_t count) {
  if (!frames || count <= 0) return 0;
  int peak = 0; uint32_t nonzero = 0;
  for (int32_t i = 0; i < count; ++i) {
    const int16_t value = testTone.next();
    const int magnitude = value < 0 ? -static_cast<int>(value) : value;
    if (magnitude > peak) peak = magnitude;
    if (value) nonzero += 2;
    frames[i].channel1 = value;
    frames[i].channel2 = value;
  }
  if (peak > prePeak.load()) prePeak.store(peak);
  preNonzero.fetch_add(nonzero);
  pcmFrames.fetch_add(static_cast<uint32_t>(count));
  return count;
}
bool selectDevice(const char *name, esp_bd_addr_t, int) {
  // Exact name only; never select an arbitrary nearby device or log addresses.
  const bool match = name && target == name;
  Serial.println(match ? "Discovery: configured target found" : "Discovery: other audio device ignored");
  return match;
}
void connectionChanged(esp_a2d_connection_state_t state, void *) {
  connected.store(state == ESP_A2D_CONNECTION_STATE_CONNECTED);
  connectedSince.store(connected.load() ? millis() : 0);
  confirmedPeerVolume.store(-1);
  testTone.mute();  // Reconnects never resume a previous audible test.
  Serial.printf("Connection state: %d (connected=%s)\n", state, connected.load() ? "yes" : "no");
}
void audioChanged(esp_a2d_audio_state_t state, void *) {
  Serial.printf("Audio state: %d\n", state);
}
void remoteControl(uint8_t key, bool released) {
  Serial.printf("Peer media control: key=%u released=%d\n",key,released);
}
void discoveryChanged(esp_bt_gap_discovery_state_t state) {
  Serial.printf("Discovery state: %d\n", state);
}
void startSource() {
  if (started) { Serial.println("Source already started"); return; }
  if (!storageReady || target.isEmpty()) {
    Serial.println("Set target first: target <exact Bluetooth name>"); return;
  }
  source.set_local_name("AZRV AirBridge");
  source.set_ssp_enabled(true);
  source.set_auto_reconnect(true, 3);
  source.set_ssid_callback(selectDevice);
  source.set_on_connection_state_changed(connectionChanged);
  source.set_avrc_passthru_command_callback(remoteControl);
  source.set_on_audio_state_changed(audioChanged);
  source.set_discovery_mode_callback(discoveryChanged);
  source.set_data_callback_in_frames(audioFrames);
  source.set_volume_control(&unityPcm);
  source.set_volume(32);  // Initial remote volume; PCM amplitude is independently capped.
  started = true;
  Serial.println("Starting Source: saved-peer reconnect, then exact-name discovery. Output is silent.");
  source.start();
}
void status() {
  if (started) source.diagnostics();
  Serial.printf("source=%s connected=%s heap=%u minimum_heap=%u pcm_frames=%u uptime_ms=%lu\n",
                started ? "requested" : "idle", connected.load() ? "yes" : "no",
                ESP.getFreeHeap(), ESP.getMinFreeHeap(), pcmFrames.load(), millis());
}
void command(String line) {
  line.trim();
  if ((line == "tone" || line == "tone1" || line == "tone5") &&
      (confirmedPeerVolume.load() != 32 || source.get_audio_state() != ESP_A2D_AUDIO_STATE_STARTED)) {
    Serial.println("Tone rejected: require peer-acknowledged volume 32/127 and started media"); return;
  }
  if (line.startsWith("target ")) {
    if (started) { Serial.println("Restart board before changing target"); return; }
    String candidate = line.substring(7); candidate.trim();
    if (!storageReady || candidate.isEmpty() || candidate.length() > 64) {
      Serial.println("Target must be 1–64 bytes and storage must be ready"); return;
    }
    if (preferences.putString("target", candidate) == 0) {
      Serial.println("Target storage failed"); return;
    }
    target = candidate;
    Serial.println("Target saved locally; use start when headphones are ready");
  } else if (line == "start") {
    startSource();
  } else if (line == "tone5") {
    if (!connected.load()) { Serial.println("Tone rejected: headphones not connected"); return; }
    if (source.get_volume() != 32) { Serial.println("Tone rejected: reported volume must be 32/127"); return; }
    prePeak.store(0); postPeak.store(0); preNonzero.store(0); postNonzero.store(0);
    testTone.triggerFivePercent();
    Serial.println("Requested ONE 2-second 440 Hz tone, PCM cap 1638/32768 (4.999%), 100 ms fades");
  } else if (line == "tone1") {
    if (!connected.load()) { Serial.println("Tone rejected: headphones not connected"); return; }
    prePeak.store(0); postPeak.store(0); preNonzero.store(0); postNonzero.store(0);
    testTone.triggerOnePercent();
    Serial.println("Requested ONE 2-second 440 Hz tone, PCM peak capped at 327/32768 (0.998%)");
  } else if (line == "tone") {
    if (!connected.load()) { Serial.println("Tone rejected: headphones not connected"); return; }
    testTone.trigger();
    Serial.println("Requested 2-second 440 Hz tone, PCM peak -48.16 dBFS; mute stops it");
  } else if (line == "mute") {
    testTone.mute(); Serial.println("Muted");
  } else if (line == "status") {
    status();
  } else {
    Serial.println("Commands: target <exact name> | start | status | tone | tone1 | tone5 | mute");
  }
}
void setup() {
  Serial.begin(115200);
  delay(1200);
  // Library logs may contain private device names/addresses. Use only redacted
  // application diagnostics; do not commit raw serial captures.
  esp_log_level_set("*", ESP_LOG_NONE);
  Serial.println("AZRV AirBridge | Phase 2 A2DP Source | silent until tone command");
  Serial.printf("Model=%s cores=%u flash=%u SDK=%s\n", ESP.getChipModel(), ESP.getChipCores(), ESP.getFlashChipSize(), ESP.getSdkVersion());
  const esp_err_t result = nvs_flash_init();
  if (result != ESP_OK) {
    Serial.printf("NVS unavailable: %s; no erase performed\n", esp_err_to_name(result)); return;
  }
  storageReady = preferences.begin("airbridge", false);
  if (!storageReady) { Serial.println("Configuration storage unavailable"); return; }
  target = preferences.getString("target", "");
  if (target.isEmpty()) command("help");
  else startSource();
}
void loop() {
  static bool volumeSyncSent = false;
  if (!connected.load()) volumeSyncSent = false;
  if (!volumeSyncSent && connected.load() && avrcConnected.load() &&
      millis()-connectedSince.load() >= 3000) {
    const esp_err_t result=esp_avrc_ct_send_set_absolute_volume_cmd(3,32);
    Serial.printf("Post-connect volume synchronization: %s\n",esp_err_to_name(result));
    volumeSyncSent = true;
  }
  static char line[96];
  static size_t used = 0;
  static bool overflow = false;
  while (Serial.available()) {
    const char ch = Serial.read();
    if (ch == '\r' || ch == '\n') {
      if (overflow) Serial.println("Command too long; discarded");
      else if (used) { line[used] = 0; command(String(line)); }
      used = 0; overflow = false;
    } else if (used < sizeof(line) - 1 && !overflow) line[used++] = ch;
    else overflow = true;
  }
  static uint32_t lastStatus = 0;
  if (millis() - lastStatus >= 10000) { lastStatus = millis(); status(); }
  delay(10);
}

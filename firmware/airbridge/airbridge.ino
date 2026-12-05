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
std::atomic<int> pendingTone{0};
std::atomic<uint32_t> pendingToneSince{0}, suspendDeadline{0};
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
  bool mediaStartRequested_ = false;
  void bt_app_av_media_proc(uint16_t event, void *param) override {
    // The upstream default auto-starts a continuous stream after connection.
    // Own media requests here so idle/reboot never takes the phone's audio slot.
    if (event != ESP_A2D_MEDIA_CTRL_ACK_EVT || !param) return;
    const auto *ack = static_cast<esp_a2d_cb_param_t*>(param);
    if (ack->media_ctrl_stat.cmd == ESP_A2D_MEDIA_CTRL_START) mediaStartRequested_ = false;
    if (ack->media_ctrl_stat.cmd == ESP_A2D_MEDIA_CTRL_CHECK_SRC_RDY &&
        ack->media_ctrl_stat.status == ESP_A2D_MEDIA_CTRL_ACK_SUCCESS &&
        pendingTone.load() && !mediaStartRequested_) {
      mediaStartRequested_ = true;
      const esp_err_t result = esp_a2d_media_ctrl(ESP_A2D_MEDIA_CTRL_START);
      if (result != ESP_OK) mediaStartRequested_ = false;
      Serial.printf("Requested media start: %s\n",esp_err_to_name(result));
    }
  }
  uint32_t lastSavedPeerRetry_ = 0;
  void bt_app_av_state_unconnected_hdlr(uint16_t event, void *param) override {
    mediaStartRequested_ = false;
    if (is_autoreconnect_allowed && has_last_connection()) {
      // A bonded peer need not advertise inquiry/discovery after a power cycle.
      // Keep paging the saved peer, at most once per 30 s, without clearing NVS.
      const uint32_t now = millis();
      if (now - lastSavedPeerRetry_ >= 30000) {
        lastSavedPeerRetry_ = now;
        const bool accepted = connect_to(last_connection);
        Serial.printf("Saved-peer retry: %s\n",accepted ? "requested" : "not accepted");
      }
      return;
    }
    BluetoothA2DPSource::bt_app_av_state_unconnected_hdlr(event,param);
  }
  void bt_app_av_state_connecting_hdlr(uint16_t event, void *param) override {
    // Upstream treats any media ACK while connecting as evidence of connection,
    // including CHECK_SRC_RDY failure. Keep retries alive until a real link exists.
    if ((event == ESP_A2D_MEDIA_CTRL_ACK_EVT || event == ESP_A2D_AUDIO_STATE_EVT ||
         event == ESP_A2D_AUDIO_CFG_EVT) &&
        get_connection_state() != ESP_A2D_CONNECTION_STATE_CONNECTED) return;
    BluetoothA2DPSource::bt_app_av_state_connecting_hdlr(event,param);
  }
  void app_gap_callback(esp_bt_gap_cb_event_t event, esp_bt_gap_cb_param_t *param) override {
    if (event == ESP_BT_GAP_ACL_DISCONN_CMPL_STAT_EVT)
      Serial.printf("ACL disconnect status: %d\n",param->acl_disconn_cmpl_stat.reason);
    BluetoothA2DPSource::app_gap_callback(event,param);
  }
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
    if (event == ESP_A2D_CONNECTION_STATE_EVT && param->conn_stat.state == ESP_A2D_CONNECTION_STATE_DISCONNECTED)
      Serial.printf("A2DP disconnect reason: %d\n",param->conn_stat.disc_rsn);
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
  pendingTone.store(0); suspendDeadline.store(0);
  Serial.printf("Connection state: %d (connected=%s)\n", state, connected.load() ? "yes" : "no");
}
void audioChanged(esp_a2d_audio_state_t state, void *) {
  suspendDeadline.store(state == ESP_A2D_AUDIO_STATE_STARTED ? millis()+1500 : 0);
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
  } else if (line == "tone" || line == "tone1" || line == "tone5") {
    if (!connected.load() || confirmedPeerVolume.load() != 32) {
      Serial.println("Tone rejected: require connection and peer-acknowledged volume 32/127"); return;
    }
    if (pendingTone.load()) { Serial.println("Tone request already pending"); return; }
    pendingTone.store(line == "tone5" ? 5 : (line == "tone1" ? 1 : 39));
    pendingToneSince.store(millis()); suspendDeadline.store(0);
    if (source.get_audio_state() != ESP_A2D_AUDIO_STATE_STARTED) {
      const esp_err_t result = esp_a2d_media_ctrl(ESP_A2D_MEDIA_CTRL_CHECK_SRC_RDY);
      Serial.printf("Check media readiness for requested tone: %s\n",esp_err_to_name(result));
      if (result != ESP_OK) pendingTone.store(0);
    }
  } else if (line == "mute") {
    pendingTone.store(0); testTone.mute(); suspendDeadline.store(0);
    if (connected.load() && source.get_audio_state() == ESP_A2D_AUDIO_STATE_STARTED)
      Serial.printf("Idle media suspend: %s\n",esp_err_to_name(esp_a2d_media_ctrl(ESP_A2D_MEDIA_CTRL_SUSPEND)));
    Serial.println("Muted");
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
  if (pendingTone.load() && connected.load() && confirmedPeerVolume.load() == 32 &&
      source.get_audio_state() == ESP_A2D_AUDIO_STATE_STARTED) {
    const int level = pendingTone.exchange(0);
    prePeak.store(0); postPeak.store(0); preNonzero.store(0); postNonzero.store(0);
    if (level == 5) testTone.triggerFivePercent();
    else if (level == 1) testTone.triggerOnePercent();
    else testTone.trigger();
    suspendDeadline.store(millis()+2500);
    Serial.printf("Tone started: level=%d two-second 440 Hz bounded PCM; automatic media suspend follows\n",level);
  }
  if (pendingTone.load() && millis()-pendingToneSince.load() > 30000) {
    pendingTone.store(0); testTone.mute();
    Serial.println("Tone cancelled: media resume timeout");
  }
  const uint32_t deadline = suspendDeadline.load();
  if (!pendingTone.load() && deadline && static_cast<int32_t>(millis()-deadline) >= 0) {
    suspendDeadline.store(0);
    if (connected.load() && source.get_audio_state() == ESP_A2D_AUDIO_STATE_STARTED)
      Serial.printf("Idle media suspend: %s\n",esp_err_to_name(esp_a2d_media_ctrl(ESP_A2D_MEDIA_CTRL_SUSPEND)));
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

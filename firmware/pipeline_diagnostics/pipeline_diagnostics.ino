// Silence-only isolation of the official ESP32-A2DP Source callback path.
// No tone generator, application volume controller, network or audible test command.
#include <Arduino.h>
#include <BluetoothA2DPSource.h>
#include <Preferences.h>
#include <nvs_flash.h>
#include <esp_timer.h>
#include "PacketHooks.h"
#include "OfflineEncoder.h"

std::atomic<uint32_t> callbacks{0}, callbackFrames{0}, maxCallbackUs{0}, maxGapUs{0};
std::atomic<uint32_t> minFrames{UINT32_MAX}, maxFrames{0};
std::atomic<bool> connected{false};
std::atomic<int> peerVolume{-1};
std::atomic<int> volumeResponses{0}, notifications{0}, mediaAcks{0}, suspends{0};
String target;
class SilentSource : public BluetoothA2DPSource {
 protected:
  void init_nvs() override { ESP_ERROR_CHECK(nvs_flash_init()); }
  void app_a2d_callback(esp_a2d_cb_event_t e, esp_a2d_cb_param_t *p) override {
    if (e == ESP_A2D_MEDIA_CTRL_ACK_EVT) {
      ++mediaAcks; Serial.printf("MEDIA_ACK cmd=%d status=%d\n",p->media_ctrl_stat.cmd,p->media_ctrl_stat.status);
    }
    if (e == ESP_A2D_AUDIO_STATE_EVT) {
      if (p->audio_stat.state == ESP_A2D_AUDIO_STATE_SUSPEND) ++suspends;
      Serial.printf("MEDIA_STATE=%d\n",p->audio_stat.state);
    }
    if (e == ESP_A2D_AUDIO_CFG_EVT) {
      uint32_t codec = 0; memcpy(&codec,&p->audio_cfg.mcc.cie,4);
      Serial.printf("CODEC type=%d cie=%08x\n",p->audio_cfg.mcc.type,codec);
    }
    BluetoothA2DPSource::app_a2d_callback(e,p);
  }
  void app_rc_ct_callback(esp_avrc_ct_cb_event_t e, esp_avrc_ct_cb_param_t *p) override {
    if (e == ESP_AVRC_CT_CONNECTION_STATE_EVT) Serial.printf("AVRCP_CONNECTED=%d\n",p->conn_stat.connected);
    if (e == ESP_AVRC_CT_SET_ABSOLUTE_VOLUME_RSP_EVT) {
      peerVolume.store(p->set_volume_rsp.volume); ++volumeResponses;
      Serial.printf("PEER_VOLUME_RESPONSE=%u\n",p->set_volume_rsp.volume);
    }
    if (e == ESP_AVRC_CT_CHANGE_NOTIFY_EVT) {
      ++notifications;
      Serial.printf("AVRCP_NOTIFY event=%u volume_field=%u\n",p->change_ntf.event_id,p->change_ntf.event_parameter.volume);
      if (p->change_ntf.event_id == ESP_AVRC_RN_VOLUME_CHANGE) peerVolume.store(p->change_ntf.event_parameter.volume);
    }
    if (e == ESP_AVRC_CT_GET_RN_CAPABILITIES_RSP_EVT) Serial.printf("AVRCP_CAPS=%x\n",p->get_rn_caps_rsp.evt_set.bits);
    BluetoothA2DPSource::app_rc_ct_callback(e,p);
  }
  void app_rc_tg_callback(esp_avrc_tg_cb_event_t e, esp_avrc_tg_cb_param_t *p) override {
    // Record event types only; do not publish private device addresses.
    Serial.printf("AVRCP_TARGET_EVENT=%d\n",e);
    BluetoothA2DPSource::app_rc_tg_callback(e,p);
  }
};
SilentSource source;
int32_t silence(Frame *frames, int32_t count) {
  static int64_t previous=0;
  const int64_t begin=esp_timer_get_time();
  if (previous && uint32_t(begin-previous)>maxGapUs.load()) maxGapUs.store(begin-previous);
  previous=begin;
  if (count<=0 || !frames) return 0;
  memset(frames,0,count*sizeof(Frame));
  callbacks.fetch_add(1); callbackFrames.fetch_add(count);
  if (uint32_t(count)<minFrames.load()) minFrames.store(count);
  if (uint32_t(count)>maxFrames.load()) maxFrames.store(count);
  const uint32_t duration=esp_timer_get_time()-begin;
  if (duration>maxCallbackUs.load()) maxCallbackUs.store(duration);
  return count;
}
bool selectTarget(const char *name, esp_bd_addr_t, int) { return name && target==name; }
void connection(esp_a2d_connection_state_t state,void*) {
  connected.store(state==ESP_A2D_CONNECTION_STATE_CONNECTED);
  Serial.printf("CONNECTION=%d\n",state);
}
void setup() {
  Serial.begin(115200); delay(1200); esp_log_level_set("*",ESP_LOG_NONE);
  Serial.println("SILENT_PIPELINE_DIAGNOSTIC no audible PCM path");
  if (nvs_flash_init()!=ESP_OK) { Serial.println("NVS_ERROR no erase"); return; }
  Preferences config; if (!config.begin("airbridge",true)) return;
  target=config.getString("target",""); config.end();
  if (target.isEmpty()) { Serial.println("NO_SAVED_TARGET"); return; }
  offlineEncoderTest();
  encodedCalls.store(0);
  source.set_auto_reconnect(true,3); source.set_ssp_enabled(true);
  source.set_local_name("AZRV AirBridge"); source.set_ssid_callback(selectTarget);
  source.set_on_connection_state_changed(connection);
  source.set_avrc_passthru_command_callback([](uint8_t key,bool released) { Serial.printf("PEER_MEDIA_KEY=%u released=%d\n",key,released); });
  source.set_data_callback_in_frames(silence); source.set_volume(32);
  source.start();
}
void loop() {
  static uint32_t last=0, connectedAt=0; static bool synced=false, dumped=false;
  if (connected.load() && !connectedAt) connectedAt=millis();
  if (connectedAt && !synced && millis()-connectedAt>4000) {
    const esp_err_t result=esp_avrc_ct_send_set_absolute_volume_cmd(3,32);
    Serial.printf("EXPLICIT_VOLUME32_REQUEST=%s\n",esp_err_to_name(result)); synced=true;
  }
  if (millis()-last>2000) {
    last=millis();
    Serial.printf("PIPE ms=%lu cb=%u frames=%u min_frames=%u max_frames=%u max_cb_us=%u max_gap_us=%u encode=%u avdt=%u avdt_errors=%u avdt_bytes=%u hci_media=%u hci_bytes=%u completed=%u seq_gaps=%u rtp_ts=%u peer_volume=%d responses=%d notifications=%d suspends=%d heap=%u\n",
      millis(),callbacks.load(),callbackFrames.load(),minFrames.load(),maxFrames.load(),maxCallbackUs.load(),maxGapUs.load(),encodedCalls.load(),avdtCalls.load(),avdtErrors.load(),avdtBytes.load(),hciMedia.load(),hciBytes.load(),completedPackets.load(),sequenceGaps.load(),lastRtpTimestamp.load(),peerVolume.load(),volumeResponses.load(),notifications.load(),suspends.load(),ESP.getFreeHeap());
  }
  if (!dumped && firstSbcLen.load()) {
    Serial.print("SBC_SILENCE_HEX=");
    for (unsigned i=0;i<firstSbcLen.load();++i) Serial.printf("%02x",firstSbc[i]);
    Serial.println(); dumped=true;
  }
  delay(10);
}

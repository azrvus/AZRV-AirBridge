// AZRV AirBridge — Phase 1 diagnostics. No pairing, network, or audio yet.
#include <Arduino.h>
#include <esp_chip_info.h>
#include <esp_system.h>
#include <esp_bt.h>
#include <esp32-hal-alloc-bt-classic-mem.h>
#include <esp32-hal-bt.h>
#include <esp_bt_main.h>
#include <esp_a2dp_api.h>
#include <sdkconfig.h>

#if !defined(CONFIG_IDF_TARGET_ESP32) || !defined(CONFIG_BT_CLASSIC_ENABLED) || !defined(CONFIG_BT_A2DP_ENABLE)
#error "AirBridge requires original ESP32 with Classic Bluetooth and A2DP enabled"
#endif

static bool ready = false;
static void a2dpEvent(esp_a2d_cb_event_t event, esp_a2d_cb_param_t *param) {
  if (event == ESP_A2D_PROF_STATE_EVT) {
    Serial.printf("A2DP profile event: %d\n", param->a2d_prof_stat.init_state);
  }
}
static bool check(const char *step, esp_err_t result) {
  Serial.printf("%s: %s\n", step, esp_err_to_name(result));
  return result == ESP_OK;
}
void setup() {
  Serial.begin(115200);
  delay(1200);
  esp_chip_info_t chip;
  esp_chip_info(&chip);
  Serial.println("AZRV AirBridge | Phase 1 diagnostics");
  Serial.printf("Model: %s | revision: %u | cores: %u\n", ESP.getChipModel(), chip.revision, chip.cores);
  Serial.printf("SDK: %s | flash bytes: %u | heap bytes: %u\n", ESP.getSdkVersion(), ESP.getFlashChipSize(), ESP.getFreeHeap());
  if (!(chip.features & CHIP_FEATURE_BT)) {
    Serial.println("FAIL: Classic Bluetooth unavailable");
    return;
  }
  // Core 4 retains Classic memory via the marker above; its HAL configures
  // matching init/enable modes and releases only the unused BLE memory.
  if (!btStartMode(BT_MODE_CLASSIC_BT)) {
    Serial.println("FAIL: Classic controller start");
    return;
  }
  Serial.printf("controller enabled: %s\n", btStarted() ? "yes" : "no");
  if (!check("Bluedroid init", esp_bluedroid_init())) return;
  if (!check("Bluedroid enable", esp_bluedroid_enable())) return;
  if (!check("A2DP callback", esp_a2d_register_callback(a2dpEvent))) return;
  ready = check("A2DP source init request", esp_a2d_source_init());
  Serial.println("No discovery or audio started. Await profile event for initialization result.");
}
void loop() {
  delay(5000);
  Serial.printf("status=%s heap=%u minimum_heap=%u uptime_ms=%lu\n", ready ? "source-requested" : "failed", ESP.getFreeHeap(), ESP.getMinFreeHeap(), millis());
}

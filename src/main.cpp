#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <LittleFS.h>
#include <time.h>
#include "Config.h"
#include "Scanner.h"
#include "History.h"
#include "WifiManager.h"
#include "MqttService.h"
#include "WebUi.h"

static int lastScanYday = -1;   // day-of-year of last scheduled scan
static bool timeConfigured = false;

static void setupTime() {
  configTime(cfg.timezone.c_str(), cfg.ntpServer.c_str());
  timeConfigured = true;
}

static void applyConfig() {
  scannerBegin();      // re-create strip on pin / count change
  setupTime();
  wifiReconnectSoon();
}

static void checkSchedule() {
  time_t now = time(nullptr);
  if (now < 1700000000) return;  // not synced yet
  struct tm t;
  localtime_r(&now, &t);
  if (t.tm_hour == 3 && t.tm_min == 0 && t.tm_yday != lastScanYday &&
      scannerState() != ScanState::Running) {
    lastScanYday = t.tm_yday;
    scannerStart();
  }
}

void setup() {
  Serial.begin(115200);
  Serial.println();
  if (!LittleFS.begin()) {
    Serial.println("LittleFS mount failed, formatting");
    LittleFS.format();
    LittleFS.begin();
  }
  configLoad();
  scannerBegin();
  wifiBegin();
  setupTime();
  mqttBegin();
  webBegin();
  Serial.printf("Ready: http://%s/\n", wifiIp().c_str());
}

void loop() {
  wifiLoop();
  webLoop();
  scannerLoop();
  mqttLoop();

  if (webTakeConfigChanged()) applyConfig();
  if (webTakeScanRequest() || mqttTakeScanRequest()) scannerStart();

  if (scannerTakeFinished()) {
    const Measurement &m = scannerResult();
    if (m.valid) {
      historyAdd(m);
      mqttPublish(m);
    }
  }

  static uint32_t lastChk = 0;
  if (millis() - lastChk > 10000) {
    lastChk = millis();
    checkSchedule();
  }
}

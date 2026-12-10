#include "WebUi.h"
#include "Config.h"
#include "Scanner.h"
#include "History.h"
#include "WifiManager.h"
#include "MqttService.h"
#include <ESP8266WebServer.h>
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <time.h>

static ESP8266WebServer server(80);
static bool cfgChanged = false;
static bool scanReq = false;

static void sendJson(const String &s, int code = 200) {
  server.sendHeader("Cache-Control", "no-store");
  server.send(code, "application/json", s);
}

static void handleStatus() {
  StaticJsonDocument<768> d;
  ScanState st = scannerState();
  d["state"] = st == ScanState::Idle ? "idle" : st == ScanState::Running ? "running"
             : st == ScanState::Done ? "done" : "no_transition";
  d["progress"] = scannerProgress();
  d["ledCount"] = cfg.ledCount;
  const Measurement &m = scannerResult();
  d["valid"] = m.valid;
  d["height_cm"] = m.heightCm;
  d["single_tank_liters"] = m.singleLiters;
  d["total_liters"] = m.totalLiters;
  d["fill_percentage"] = m.fillPct;
  d["ambient_ldr"] = m.ambient;
  d["threshold_ldr"] = m.threshold;
  d["led_index"] = m.ledIndex;
  d["timestamp"] = m.timestamp;
  d["now"] = (uint32_t)time(nullptr);
  d["wifi"] = wifiConnected();
  d["ap"] = wifiApActive();
  d["ip"] = wifiIp();
  d["mqtt"] = mqttConnected();
  d["heap"] = ESP.getFreeHeap();
  String s;
  serializeJson(d, s);
  sendJson(s);
}

static void handleReadings() {
  const auto &r = scannerReadings();
  String s = "{\"ambient\":" + String(scannerResult().ambient) +
             ",\"threshold\":" + String(cfg.threshold) +
             ",\"index\":" + String(scannerResult().ledIndex) +
             ",\"progress\":" + String(scannerProgress()) + ",\"data\":[";
  for (size_t i = 0; i < r.size(); i++) {
    if (i) s += ',';
    s += r[i];
  }
  s += "]}";
  sendJson(s);
}

static void handleScan() {
  if (scannerState() == ScanState::Running) {
    sendJson("{\"ok\":false,\"error\":\"busy\"}", 409);
    return;
  }
  scanReq = true;
  sendJson("{\"ok\":true}");
}

static void handleHistory() {
  sendJson(historyJson(server.hasArg("range") ? server.arg("range") : "1W"));
}

static void handleClearHistory() {
  historyClear();
  sendJson("{\"ok\":true}");
}

// Config handlers live in WebConfigApi.cpp
void webConfigGet(ESP8266WebServer &s, bool &changed);
void webConfigPost(ESP8266WebServer &s, bool &changed);

void webBegin() {
  server.on("/api/status", HTTP_GET, handleStatus);
  server.on("/api/readings", HTTP_GET, handleReadings);
  server.on("/api/scan", HTTP_POST, handleScan);
  server.on("/api/history", HTTP_GET, handleHistory);
  server.on("/api/history", HTTP_DELETE, handleClearHistory);
  server.on("/api/config", HTTP_GET, []() { webConfigGet(server, cfgChanged); });
  server.on("/api/config", HTTP_POST, []() { webConfigPost(server, cfgChanged); });
  server.on("/", HTTP_GET, []() {
    File f = LittleFS.open("/index.html", "r");
    if (!f) {
      server.send(404, "text/plain", "index.html missing: run 'pio run -t uploadfs'");
      return;
    }
    server.streamFile(f, "text/html");
    f.close();
  });
  server.serveStatic("/", LittleFS, "/", "max-age=300");
  server.onNotFound([]() { server.send(404, "text/plain", "Not found"); });
  server.begin();
}

void webLoop() { server.handleClient(); }

bool webTakeConfigChanged() { bool r = cfgChanged; cfgChanged = false; return r; }
bool webTakeScanRequest() { bool r = scanReq; scanReq = false; return r; }

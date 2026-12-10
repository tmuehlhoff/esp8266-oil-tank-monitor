#include "Config.h"
#include <ESP8266WebServer.h>
#include <ArduinoJson.h>

static void sendJson(ESP8266WebServer &s, const String &b, int code = 200) {
  s.sendHeader("Cache-Control", "no-store");
  s.send(code, "application/json", b);
}

void webConfigGet(ESP8266WebServer &srv, bool &) {
  StaticJsonDocument<1536> d;
  d["ssid1"] = cfg.ssid1;
  d["ssid2"] = cfg.ssid2;
  d["pass1Set"] = cfg.pass1.length() > 0;  // passwords are never sent back
  d["pass2Set"] = cfg.pass2.length() > 0;
  d["hostname"] = cfg.hostname;
  d["ledPin"] = cfg.ledPin;
  d["ledCount"] = cfg.ledCount;
  char col[8];
  snprintf(col, sizeof(col), "#%02x%02x%02x", cfg.ledR, cfg.ledG, cfg.ledB);
  d["ledColor"] = col;
  d["ledBrightness"] = cfg.ledBrightness;
  d["settleMs"] = cfg.settleMs;
  d["threshold"] = cfg.threshold;
  d["tankCount"] = cfg.tankCount;
  d["maxLiters"] = cfg.maxLitersPerTank;
  d["maxHeight"] = cfg.maxHeightCm;
  d["coefA"] = cfg.coefA;
  d["coefB"] = cfg.coefB;
  d["coefC"] = cfg.coefC;
  d["ntpServer"] = cfg.ntpServer;
  d["timezone"] = cfg.timezone;
  d["mqttDiscovery"] = cfg.mqttDiscovery;
  d["mqttHost"] = cfg.mqttHost;
  d["mqttPort"] = cfg.mqttPort;
  d["mqttUser"] = cfg.mqttUser;
  d["mqttPassSet"] = cfg.mqttPass.length() > 0;
  d["mqttTopic"] = cfg.mqttTopic;
  d["pinReserved"] = configPinReserved(cfg.ledPin);
  String out;
  serializeJson(d, out);
  sendJson(srv, out);
}

template <typename T>
static void setIf(JsonDocument &d, const char *k, T &dst) {
  if (d.containsKey(k)) dst = d[k].as<T>();
}
static void setStr(JsonDocument &d, const char *k, String &dst) {
  if (d.containsKey(k)) dst = d[k].as<String>();
}
// Password fields: empty string = keep existing
static void setPw(JsonDocument &d, const char *k, String &dst) {
  if (d.containsKey(k)) {
    String v = d[k].as<String>();
    if (v.length()) dst = v;
  }
}

void webConfigPost(ESP8266WebServer &srv, bool &changed) {
  DynamicJsonDocument d(2048);
  if (deserializeJson(d, srv.arg("plain"))) {
    sendJson(srv, "{\"ok\":false,\"error\":\"bad json\"}", 400);
    return;
  }
  uint8_t pin = d["ledPin"] | cfg.ledPin;
  if (configPinInvalid(pin)) {
    sendJson(srv, "{\"ok\":false,\"error\":\"GPIO not usable for the LED strip\"}", 400);
    return;
  }
  setStr(d, "ssid1", cfg.ssid1);
  setPw(d, "pass1", cfg.pass1);
  setStr(d, "ssid2", cfg.ssid2);
  setPw(d, "pass2", cfg.pass2);
  setStr(d, "hostname", cfg.hostname);
  cfg.ledPin = pin;
  setIf(d, "ledCount", cfg.ledCount);
  if (cfg.ledCount < 1 || cfg.ledCount > 600) cfg.ledCount = 216;
  if (d.containsKey("ledColor")) {
    const char *hex = d["ledColor"] | "#ffffff";
    long c = strtol(hex + (hex[0] == '#' ? 1 : 0), nullptr, 16);
    cfg.ledR = (c >> 16) & 255;
    cfg.ledG = (c >> 8) & 255;
    cfg.ledB = c & 255;
  }
  setIf(d, "ledBrightness", cfg.ledBrightness);
  setIf(d, "settleMs", cfg.settleMs);
  setIf(d, "threshold", cfg.threshold);
  setIf(d, "tankCount", cfg.tankCount);
  if (cfg.tankCount < 1) cfg.tankCount = 1;
  setIf(d, "maxLiters", cfg.maxLitersPerTank);
  setIf(d, "maxHeight", cfg.maxHeightCm);
  setIf(d, "coefA", cfg.coefA);
  setIf(d, "coefB", cfg.coefB);
  setIf(d, "coefC", cfg.coefC);
  setStr(d, "ntpServer", cfg.ntpServer);
  setStr(d, "timezone", cfg.timezone);
  setIf(d, "mqttDiscovery", cfg.mqttDiscovery);
  setStr(d, "mqttHost", cfg.mqttHost);
  setIf(d, "mqttPort", cfg.mqttPort);
  setStr(d, "mqttUser", cfg.mqttUser);
  setPw(d, "mqttPass", cfg.mqttPass);
  setStr(d, "mqttTopic", cfg.mqttTopic);
  bool ok = configSave();
  changed = true;
  sendJson(srv, ok ? "{\"ok\":true}" : "{\"ok\":false,\"error\":\"save failed\"}",
           ok ? 200 : 500);
}

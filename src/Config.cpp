#include "Config.h"
#include <ArduinoJson.h>
#include <LittleFS.h>

Config cfg;
static const char *CFG_PATH = "/config.json";

// Witty Cloud onboard hardware: RGB LED (12/13/15), button (4)
bool configPinReserved(uint8_t pin) {
  return pin == 12 || pin == 13 || pin == 15 || pin == 4;
}

// Pins that cannot work at all (flash pins 6-11, UART 1/3, out of range)
bool configPinInvalid(uint8_t pin) {
  return pin == 1 || pin == 3 || (pin >= 6 && pin <= 11) || pin > 16;
}

bool configLoad() {
  File f = LittleFS.open(CFG_PATH, "r");
  if (!f) return false;
  DynamicJsonDocument d(2048);
  DeserializationError e = deserializeJson(d, f);
  f.close();
  if (e) return false;
  cfg.ssid1 = d["ssid1"] | "";
  cfg.pass1 = d["pass1"] | "";
  cfg.ssid2 = d["ssid2"] | "";
  cfg.pass2 = d["pass2"] | "";
  cfg.hostname = d["hostname"] | "oiltank";
  cfg.ledPin = d["ledPin"] | 5;
  cfg.ledCount = d["ledCount"] | 216;
  cfg.ledR = d["ledR"] | 255;
  cfg.ledG = d["ledG"] | 255;
  cfg.ledB = d["ledB"] | 255;
  cfg.ledBrightness = d["ledBrightness"] | 80;
  cfg.settleMs = d["settleMs"] | 80;
  cfg.threshold = d["threshold"] | 150;
  cfg.tankCount = d["tankCount"] | 3;
  cfg.maxLitersPerTank = d["maxLiters"] | 2000.0f;
  cfg.maxHeightCm = d["maxHeight"] | 150.0f;
  cfg.coefA = d["coefA"] | -0.04f;
  cfg.coefB = d["coefB"] | 47.8f;
  cfg.coefC = d["coefC"] | -170.0f;
  cfg.ntpServer = d["ntpServer"] | "pool.ntp.org";
  cfg.timezone = d["timezone"] | "CET-1CEST,M3.5.0,M10.5.0/3";
  cfg.mqttDiscovery = d["mqttDiscovery"] | false;
  cfg.mqttHost = d["mqttHost"] | "";
  cfg.mqttPort = d["mqttPort"] | 1883;
  cfg.mqttUser = d["mqttUser"] | "";
  cfg.mqttPass = d["mqttPass"] | "";
  cfg.mqttTopic = d["mqttTopic"] | "heating/oil_tank/status";
  if (cfg.ledCount < 1 || cfg.ledCount > 600) cfg.ledCount = 216;
  if (cfg.tankCount < 1) cfg.tankCount = 1;
  return true;
}

bool configSave() {
  DynamicJsonDocument d(2048);
  d["ssid1"] = cfg.ssid1;  d["pass1"] = cfg.pass1;
  d["ssid2"] = cfg.ssid2;  d["pass2"] = cfg.pass2;
  d["hostname"] = cfg.hostname;
  d["ledPin"] = cfg.ledPin;  d["ledCount"] = cfg.ledCount;
  d["ledR"] = cfg.ledR; d["ledG"] = cfg.ledG; d["ledB"] = cfg.ledB;
  d["ledBrightness"] = cfg.ledBrightness;
  d["settleMs"] = cfg.settleMs;
  d["threshold"] = cfg.threshold;
  d["tankCount"] = cfg.tankCount;
  d["maxLiters"] = cfg.maxLitersPerTank;
  d["maxHeight"] = cfg.maxHeightCm;
  d["coefA"] = cfg.coefA; d["coefB"] = cfg.coefB; d["coefC"] = cfg.coefC;
  d["ntpServer"] = cfg.ntpServer;
  d["timezone"] = cfg.timezone;
  d["mqttDiscovery"] = cfg.mqttDiscovery;
  d["mqttHost"] = cfg.mqttHost;
  d["mqttPort"] = cfg.mqttPort;
  d["mqttUser"] = cfg.mqttUser;
  d["mqttPass"] = cfg.mqttPass;
  d["mqttTopic"] = cfg.mqttTopic;
  File f = LittleFS.open(CFG_PATH, "w");
  if (!f) return false;
  serializeJson(d, f);
  f.close();
  return true;
}

#include "WifiManager.h"
#include "Config.h"
#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>

static const uint32_t CONNECT_TIMEOUT_MS = 15000;
static const uint32_t RETRY_STA_MS = 5UL * 60 * 1000;

static bool apOn = false;
static uint32_t lastTry = 0;
static bool reconnectFlag = false;

static void startAp() {
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(AP_SSID);
  apOn = true;
  Serial.printf("AP '%s' on %s\n", AP_SSID, WiFi.softAPIP().toString().c_str());
}

static bool tryConnect(const String &ssid, const String &pass) {
  if (!ssid.length()) return false;
  Serial.printf("Connecting to '%s'...\n", ssid.c_str());
  WiFi.begin(ssid.c_str(), pass.c_str());
  uint32_t t0 = millis();
  while (millis() - t0 < CONNECT_TIMEOUT_MS) {
    if (WiFi.status() == WL_CONNECTED) return true;
    delay(250);
    yield();
  }
  WiFi.disconnect();
  return false;
}

static bool connectSta() {
  WiFi.mode(WIFI_STA);
  WiFi.hostname(cfg.hostname);
  if (tryConnect(cfg.ssid1, cfg.pass1) || tryConnect(cfg.ssid2, cfg.pass2)) {
    apOn = false;
    Serial.printf("Connected, IP %s\n", WiFi.localIP().toString().c_str());
    if (MDNS.begin(cfg.hostname)) MDNS.addService("http", "tcp", 80);
    return true;
  }
  return false;
}

void wifiBegin() {
  lastTry = millis();
  if (!cfg.hasWifi()) { startAp(); return; }
  if (!connectSta()) startAp();  // never locked out
}

void wifiReconnectSoon() { reconnectFlag = true; }

void wifiLoop() {
  if (apOn || WiFi.status() == WL_CONNECTED) MDNS.update();
  if (reconnectFlag) {
    reconnectFlag = false;
    WiFi.softAPdisconnect(true);
    apOn = false;
    wifiBegin();
    return;
  }
  if (WiFi.status() == WL_CONNECTED) {
    if (apOn) { WiFi.softAPdisconnect(true); WiFi.mode(WIFI_STA); apOn = false; }
    return;
  }
  // Not connected: retry STA periodically (keeps AP up meanwhile)
  if (cfg.hasWifi() && millis() - lastTry > RETRY_STA_MS) {
    lastTry = millis();
    if (!connectSta()) startAp();
  }
}

bool wifiConnected() { return WiFi.status() == WL_CONNECTED; }
bool wifiApActive() { return apOn; }
String wifiIp() {
  return wifiConnected() ? WiFi.localIP().toString()
                         : WiFi.softAPIP().toString();
}

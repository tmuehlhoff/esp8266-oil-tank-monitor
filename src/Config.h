#pragma once
#include <Arduino.h>

struct Config {
  // Wi-Fi
  String ssid1, pass1, ssid2, pass2;
  String hostname = "oiltank";
  // Hardware
  uint8_t ledPin = 5;          // GPIO5 = D1
  uint16_t ledCount = 216;
  uint8_t ledR = 255, ledG = 255, ledB = 255;
  uint8_t ledBrightness = 80;  // 0..255
  uint16_t settleMs = 80;
  uint16_t threshold = 150;    // LDR counts above ambient = "air"
  // Tank
  uint8_t tankCount = 3;
  float maxLitersPerTank = 2000.0f;
  float maxHeightCm = 150.0f;
  float coefA = -0.04f, coefB = 47.8f, coefC = -170.0f;
  // Time
  String ntpServer = "pool.ntp.org";
  String timezone = "CET-1CEST,M3.5.0,M10.5.0/3";
  // MQTT
  bool mqttDiscovery = false;
  String mqttHost;
  uint16_t mqttPort = 1883;
  String mqttUser, mqttPass;
  String mqttTopic = "heating/oil_tank/status";

  bool hasWifi() const { return ssid1.length() || ssid2.length(); }
};

extern Config cfg;

bool configLoad();
bool configSave();
// Witty Cloud onboard pins (RGB LED / button): allowed, but UI shows a warning
bool configPinReserved(uint8_t pin);
// Pins that can never drive the strip (flash, UART, out of range)
bool configPinInvalid(uint8_t pin);

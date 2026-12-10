#pragma once
#include <Arduino.h>

#define AP_SSID "OilTankMonitor-Setup"

void wifiBegin();        // choose AP or STA based on cfg
void wifiLoop();         // reconnect / fallback handling
bool wifiConnected();
bool wifiApActive();
String wifiIp();
void wifiReconnectSoon();  // call after config save

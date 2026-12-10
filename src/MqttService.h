#pragma once
#include <Arduino.h>
#include "Scanner.h"

void mqttBegin();
void mqttLoop();
bool mqttConnected();
// Publishes retained JSON status; returns true on success
bool mqttPublish(const Measurement &m);
// True if a manual-scan command was received via MQTT (cleared on read)
bool mqttTakeScanRequest();

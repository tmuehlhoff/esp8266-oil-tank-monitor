#pragma once
#include <Arduino.h>

void webBegin();
void webLoop();
// Set by the web UI when config changed (main applies side effects)
bool webTakeConfigChanged();
bool webTakeScanRequest();

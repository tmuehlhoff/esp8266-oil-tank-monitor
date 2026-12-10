#pragma once
#include <Arduino.h>
#include "Scanner.h"

#define HISTORY_DAILY_MAX 7
#define HISTORY_WEEKLY_MAX 104

// Records a valid measurement: always into daily (last 7),
// and into weekly archive if >= 7 days since the last weekly entry.
void historyAdd(const Measurement &m);
// Returns JSON array of {t,h,s,l,p}. range: "1W","1M","6M","1Y","2Y"
String historyJson(const String &range);
void historyClear();

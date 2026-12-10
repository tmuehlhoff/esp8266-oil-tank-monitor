#pragma once
#include <Arduino.h>
#include <vector>

struct Measurement {
  bool valid = false;
  int ledIndex = -1;
  float heightCm = 0;
  float singleLiters = 0;
  float totalLiters = 0;
  float fillPct = 0;
  uint16_t ambient = 0;
  uint16_t threshold = 0;
  uint32_t timestamp = 0;  // epoch seconds (0 if time not synced)
};

enum class ScanState : uint8_t { Idle, Running, Done, NoTransition };

// Pure helpers (unit-testable)
float volumeSingleTank(float hCm);
int detectTransition(const std::vector<uint16_t> &r, uint16_t ambient,
                     uint16_t threshold, uint8_t sustain = 3);

void scannerBegin();          // (re)create the NeoPixel driver from cfg
void scannerStart();          // request a scan
void scannerLoop();           // call from loop()
ScanState scannerState();
int scannerProgress();        // current LED index
const std::vector<uint16_t> &scannerReadings();
const Measurement &scannerResult();
// Set true once a new finished scan has not yet been consumed
bool scannerTakeFinished();

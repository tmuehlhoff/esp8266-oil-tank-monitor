#include "Scanner.h"
#include "Config.h"
#include <Adafruit_NeoPixel.h>
#include <time.h>

static Adafruit_NeoPixel *strip = nullptr;
static uint8_t stripPin = 255;
static uint16_t stripCount = 0;

static ScanState state = ScanState::Idle;
static std::vector<uint16_t> readings;
static Measurement result;
static uint16_t ambient = 0;
static int cur = 0;
static uint32_t stepAt = 0;
static bool lit = false;
static bool finished = false;

float volumeSingleTank(float h) {
  float l = cfg.coefA * h * h + cfg.coefB * h + cfg.coefC;
  if (l < 0) l = 0;
  if (l > cfg.maxLitersPerTank) l = cfg.maxLitersPerTank;
  return l;
}

int detectTransition(const std::vector<uint16_t> &r, uint16_t amb,
                     uint16_t thr, uint8_t sustain) {
  if (r.size() < sustain) return -1;
  for (size_t i = 0; i + sustain <= r.size(); i++) {
    bool ok = true;
    for (uint8_t k = 0; k < sustain; k++) {
      if ((int)r[i + k] - (int)amb <= (int)thr) { ok = false; break; }
    }
    if (ok) return (int)i;
  }
  return -1;
}

static void stripOff() {
  if (!strip) return;
  strip->clear();
  strip->show();
}

void scannerBegin() {
  if (strip && (stripPin != cfg.ledPin || stripCount != cfg.ledCount)) {
    stripOff();
    delete strip;
    strip = nullptr;
  }
  if (!strip) {
    if (configPinInvalid(cfg.ledPin)) {
      Serial.printf("Scanner: GPIO%u is invalid, strip disabled\n", cfg.ledPin);
      return;
    }
    strip = new Adafruit_NeoPixel(cfg.ledCount, cfg.ledPin, NEO_GRB + NEO_KHZ800);
    strip->begin();
    stripPin = cfg.ledPin;
    stripCount = cfg.ledCount;
  }
  strip->setBrightness(cfg.ledBrightness);
  stripOff();
}

void scannerStart() {
  if (state == ScanState::Running) return;
  scannerBegin();
  if (!strip) return;
  readings.assign(cfg.ledCount, 0);
  stripOff();
  delay(20);
  // Ambient baseline: average of 8 reads with all LEDs off
  uint32_t sum = 0;
  for (int i = 0; i < 8; i++) { sum += analogRead(A0); delay(5); }
  ambient = sum / 8;
  cur = 0;
  lit = false;
  stepAt = millis();
  state = ScanState::Running;
}

static void finish() {
  stripOff();
  int idx = detectTransition(readings, ambient, cfg.threshold);
  Measurement m;
  m.ambient = ambient;
  m.threshold = cfg.threshold;
  time_t now = time(nullptr);
  m.timestamp = now > 1700000000 ? (uint32_t)now : 0;
  if (idx < 0) {
    m.valid = false;
    state = ScanState::NoTransition;
  } else {
    m.valid = true;
    m.ledIndex = idx;
    m.heightCm = (idx / 144.0f) * 100.0f;
    m.singleLiters = volumeSingleTank(m.heightCm);
    m.totalLiters = m.singleLiters * cfg.tankCount;
    float cap = cfg.maxLitersPerTank * cfg.tankCount;
    m.fillPct = cap > 0 ? m.totalLiters * 100.0f / cap : 0;
    state = ScanState::Done;
  }
  result = m;
  finished = true;
}

void scannerLoop() {
  if (state != ScanState::Running || !strip) return;
  if ((int32_t)(millis() - stepAt) < 0) return;
  if (!lit) {
    // Exactly one LED on at a time (power budget)
    strip->clear();
    strip->setPixelColor(cur, strip->Color(cfg.ledR, cfg.ledG, cfg.ledB));
    strip->show();
    lit = true;
    stepAt = millis() + cfg.settleMs;
  } else {
    readings[cur] = analogRead(A0);
    lit = false;
    cur++;
    stepAt = millis();
    if (cur >= (int)cfg.ledCount) finish();
  }
}

ScanState scannerState() { return state; }
int scannerProgress() { return cur; }
const std::vector<uint16_t> &scannerReadings() { return readings; }
const Measurement &scannerResult() { return result; }
bool scannerTakeFinished() {
  bool f = finished;
  finished = false;
  return f;
}

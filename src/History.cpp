#include "History.h"
#include <LittleFS.h>
#include <vector>

// CSV line: epoch,height_cm,single_l,total_l,fill_pct
static const char *DAILY = "/daily.csv";
static const char *WEEKLY = "/weekly.csv";
static const uint32_t WEEK_S = 7UL * 24 * 3600;

static String toLine(const Measurement &m) {
  char b[96];
  snprintf(b, sizeof(b), "%lu,%.1f,%.1f,%.1f,%.1f", (unsigned long)m.timestamp,
           m.heightCm, m.singleLiters, m.totalLiters, m.fillPct);
  return String(b);
}

static std::vector<String> readLines(const char *path) {
  std::vector<String> v;
  File f = LittleFS.open(path, "r");
  if (!f) return v;
  while (f.available()) {
    String l = f.readStringUntil('\n');
    l.trim();
    if (l.length()) v.push_back(l);
  }
  f.close();
  return v;
}

static void writeLines(const char *path, const std::vector<String> &v) {
  File f = LittleFS.open(path, "w");
  if (!f) return;
  for (auto &l : v) f.println(l);
  f.close();
}

static uint32_t lineTs(const String &l) {
  return (uint32_t)strtoul(l.c_str(), nullptr, 10);
}

void historyAdd(const Measurement &m) {
  if (!m.valid || m.timestamp == 0) return;
  String line = toLine(m);

  // Daily: keep the last 7 (rewrite; small file, once a day)
  auto d = readLines(DAILY);
  d.push_back(line);
  while (d.size() > HISTORY_DAILY_MAX) d.erase(d.begin());
  writeLines(DAILY, d);

  // Weekly: one persistent entry per week
  auto w = readLines(WEEKLY);
  if (w.empty() || m.timestamp >= lineTs(w.back()) + WEEK_S - 3600) {
    if (w.size() >= HISTORY_WEEKLY_MAX) {
      w.push_back(line);
      while (w.size() > HISTORY_WEEKLY_MAX) w.erase(w.begin());
      writeLines(WEEKLY, w);
    } else {
      File f = LittleFS.open(WEEKLY, "a");  // append only: minimal flash wear
      if (f) { f.println(line); f.close(); }
    }
  }
}

String historyJson(const String &range) {
  uint32_t spanDays = 7;
  if (range == "1M") spanDays = 31;
  else if (range == "6M") spanDays = 183;
  else if (range == "1Y") spanDays = 366;
  else if (range == "2Y") spanDays = 732;

  std::vector<String> src =
      readLines(range == "1W" ? DAILY : WEEKLY);
  uint32_t newest = src.empty() ? 0 : lineTs(src.back());
  uint32_t minTs = newest > spanDays * 86400UL ? newest - spanDays * 86400UL : 0;

  String out = "[";
  bool first = true;
  for (auto &l : src) {
    if (lineTs(l) < minTs) continue;
    // split
    String p[5];
    int n = 0, s = 0;
    for (int i = 0; i <= (int)l.length() && n < 5; i++) {
      if (i == (int)l.length() || l[i] == ',') {
        p[n++] = l.substring(s, i);
        s = i + 1;
      }
    }
    if (n < 5) continue;
    if (!first) out += ',';
    first = false;
    out += "{\"t\":" + p[0] + ",\"h\":" + p[1] + ",\"s\":" + p[2] +
           ",\"l\":" + p[3] + ",\"p\":" + p[4] + "}";
  }
  out += "]";
  return out;
}

void historyClear() {
  LittleFS.remove(DAILY);
  LittleFS.remove(WEEKLY);
}

#include "MqttService.h"
#include "Config.h"
#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

static WiFiClient net;
static PubSubClient mqtt(net);
static bool scanReq = false;
static uint32_t lastAttempt = 0;
static String pendingPayload;  // retried when connection returns

static String cmdTopic() { return cfg.mqttTopic + "/cmd"; }

static void onMsg(char *topic, byte *payload, unsigned int len) {
  String p;
  for (unsigned i = 0; i < len; i++) p += (char)payload[i];
  p.trim();
  p.toLowerCase();
  if (p == "scan" || p == "measure" || p == "1") scanReq = true;
}

static bool resolveBroker(String &host, uint16_t &port) {
  if (cfg.mqttDiscovery) {
    int n = MDNS.queryService("mqtt", "tcp");
    if (n > 0) {
      host = MDNS.IP(0).toString();
      port = MDNS.port(0);
      return true;
    }
    return false;
  }
  if (!cfg.mqttHost.length()) return false;
  host = cfg.mqttHost;
  port = cfg.mqttPort;
  return true;
}

void mqttBegin() {
  mqtt.setCallback(onMsg);
  mqtt.setBufferSize(512);
}

static bool ensureConnected() {
  if (mqtt.connected()) return true;
  if (WiFi.status() != WL_CONNECTED) return false;
  if (millis() - lastAttempt < 10000 && lastAttempt != 0) return false;
  lastAttempt = millis();
  String host;
  uint16_t port;
  if (!resolveBroker(host, port)) return false;
  mqtt.setServer(host.c_str(), port);
  String id = "oiltank-" + String(ESP.getChipId(), HEX);
  bool ok = cfg.mqttUser.length()
                ? mqtt.connect(id.c_str(), cfg.mqttUser.c_str(), cfg.mqttPass.c_str())
                : mqtt.connect(id.c_str());
  if (ok) {
    mqtt.subscribe(cmdTopic().c_str());
    Serial.printf("MQTT connected to %s:%u\n", host.c_str(), port);
  }
  return ok;
}

void mqttLoop() {
  if (ensureConnected()) {
    mqtt.loop();
    if (pendingPayload.length()) {
      if (mqtt.publish(cfg.mqttTopic.c_str(), pendingPayload.c_str(), true))
        pendingPayload = "";
    }
  }
}

bool mqttConnected() { return mqtt.connected(); }

bool mqttPublish(const Measurement &m) {
  if (!m.valid) return false;
  StaticJsonDocument<384> d;
  d["height_cm"] = serialized(String(m.heightCm, 1));
  d["single_tank_liters"] = serialized(String(m.singleLiters, 1));
  d["total_liters"] = serialized(String(m.totalLiters, 1));
  d["fill_percentage"] = serialized(String(m.fillPct, 1));
  d["ambient_ldr"] = m.ambient;
  d["threshold_ldr"] = m.threshold;
  d["led_index"] = m.ledIndex;
  d["timestamp"] = m.timestamp;
  String s;
  serializeJson(d, s);
  if (ensureConnected() && mqtt.publish(cfg.mqttTopic.c_str(), s.c_str(), true))
    return true;
  pendingPayload = s;  // retry later
  return false;
}

bool mqttTakeScanRequest() {
  bool r = scanReq;
  scanReq = false;
  return r;
}

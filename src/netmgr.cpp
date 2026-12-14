#include "netmgr.h"
#include "model.h"
#include "timeutil.h"
#include "bell.h"
#include "webapi.h"
#include "version.h"
#include "web_page.h"
#include "ip_logic.h"
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <ArduinoJson.h>

static WebServer server(80);
static bool serverUp = false;
static bool mdnsUp = false;
static bool wasConnected = false;
static bool connecting = false;
static uint32_t connectStart = 0;
static uint32_t lastRetry = 0;
static String mdnsName;

// ------------------------------------------------------------------ web


static bool auth() {
  if (cfg.remotePass.isEmpty()) return false;
  if (server.authenticate("admin", cfg.remotePass.c_str())) return true;
  server.requestAuthentication(BASIC_AUTH, "EduBell");
  return false;
}

static void web_setup() {
  static bool registered = false;
  if (registered) return;
  registered = true;
  static const char *hdrs[] = {"X-EduBell"};
  server.collectHeaders(hdrs, 1);
  server.on("/", HTTP_GET, []() {
    if (!auth()) return;
    server.sendHeader("Cache-Control", "no-store");
    server.send_P(200, "text/html; charset=utf-8", PAGE);
  });
  server.on("/api/state", HTTP_GET, []() {
    if (!auth()) return;
    JsonDocument d;
    d["center"] = cfg.centerName;
    d["lang"] = cfg.lang == 1 ? "en" : "es";
    d["version"] = EDUBELL_VERSION;
    struct tm t;
    if (time_now(t)) {
      char b[24];
      snprintf(b, sizeof b, "%02d/%02d/%04d %02d:%02d", t.tm_mday, t.tm_mon + 1, t.tm_year + 1900, t.tm_hour, t.tm_min);
      d["time"] = b;
    }
    AlarmType *a = find_alarm(bell_alarm_active());
    if (a) d["active"] = a->name;
    JsonArray arr = d["alarms"].to<JsonArray>();
    for (auto &x : cfg.alarms) {
      JsonObject o = arr.add<JsonObject>();
      o["id"] = x.id; o["name"] = x.name;
    }
    String out; serializeJson(d, out);
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", out);
  });
  server.on("/api/alarm", HTTP_POST, []() {
    if (!auth()) return;
    if (!server.hasHeader("X-EduBell")) { server.send(403, "text/plain", "forbidden"); return; }
    uint8_t id = server.arg("id").toInt();
    if (!find_alarm(id)) { server.send(404, "text/plain", "no existe"); return; }
    bell_alarm_start(id);
    server.send(200, "text/plain", "ok");
  });
  server.on("/api/alarm/stop", HTTP_POST, []() {
    if (!auth()) return;
    if (!server.hasHeader("X-EduBell")) { server.send(403, "text/plain", "forbidden"); return; }
    bell_alarm_stop();
    server.send(200, "text/plain", "ok");
  });
  webapi_setup(server, auth);
  server.onNotFound([]() { server.send(404, "text/plain", "404"); });
}

static String sanitize_host(const String &h) {
  String o;
  for (char c : h) {
    c = tolower(c);
    if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-') o += c;
  }
  if (o.isEmpty()) o = "edubell";
  return o;
}

void net_remote_apply() {
  bool want = cfg.remoteEnabled && !cfg.remotePass.isEmpty() && WiFi.status() == WL_CONNECTED;
  if (!want) {
    if (serverUp) { server.stop(); serverUp = false; }
    if (mdnsUp) { MDNS.end(); mdnsUp = false; }
    return;
  }
  String host = sanitize_host(cfg.remoteHost);
  if (mdnsUp && host != mdnsName) { MDNS.end(); mdnsUp = false; }
  if (!mdnsUp) {
    mdnsName = host;
    if (MDNS.begin(host.c_str())) { MDNS.addService("http", "tcp", 80); mdnsUp = true; }
  }
  if (!serverUp) { web_setup(); server.begin(); serverUp = true; }
}

// ------------------------------------------------------------------ wifi
// IP manual si está activada y es válida; si no, DHCP. Hay que llamarla antes de WiFi.begin().
static void ip_config() {
  if (cfg.ipManual && ip_check(cfg.ipAddr.c_str(), cfg.ipMask.c_str(), cfg.ipGateway.c_str(), cfg.ipDns.c_str()) == IpError::OK) {
    IPAddress ip, mask, gw, dns;
    ip.fromString(cfg.ipAddr); mask.fromString(cfg.ipMask);
    gw.fromString(cfg.ipGateway); dns.fromString(cfg.ipDns);
    if (!WiFi.config(ip, gw, mask, dns)) Serial.println("[net] no se pudo aplicar la IP manual");
  } else {
    const IPAddress none(0, 0, 0, 0);
    WiFi.config(none, none, none);  // DHCP
  }
}

static void reconnect() {
  WiFi.disconnect();
  ip_config();
  WiFi.begin(cfg.wifiSsid.c_str(), cfg.wifiPass.c_str());
  connecting = true;
  connectStart = millis();
}

void net_init() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.persistent(false);
  if (!cfg.wifiSsid.isEmpty()) {
    if (cfg.ipManual) ip_config();
    WiFi.begin(cfg.wifiSsid.c_str(), cfg.wifiPass.c_str());
    connecting = true;
    connectStart = millis();
  }
}

void net_connect(const String &ssid, const String &pass) {
  // La IP manual es de la red anterior: en otra red se vuelve a DHCP.
  if (!cfg.wifiSsid.isEmpty() && cfg.wifiSsid != ssid) cfg.ipManual = false;
  cfg.wifiSsid = ssid;
  cfg.wifiPass = pass;
  cfg_save();
  reconnect();
}

void net_ip_apply() {
  if (!cfg.wifiSsid.isEmpty()) reconnect();
}

void net_forget() {
  cfg.wifiSsid = "";
  cfg.wifiPass = "";
  cfg.ipManual = false;
  cfg_save();
  connecting = false;
  WiFi.disconnect();
  net_remote_apply();
}

void net_loop() {
  bool c = WiFi.status() == WL_CONNECTED;
  if (c && !wasConnected) {
    connecting = false;
    time_apply();
    net_remote_apply();
  } else if (!c && wasConnected) {
    net_remote_apply();
  }
  wasConnected = c;
  if (connecting && !c && millis() - connectStart > 20000) connecting = false;
  // Reintento periódico si hay red guardada y no estamos conectados.
  if (!c && !connecting && !cfg.wifiSsid.isEmpty() && millis() - lastRetry > 30000 && net_scan_state() != -1) {
    lastRetry = millis();
    WiFi.begin(cfg.wifiSsid.c_str(), cfg.wifiPass.c_str());
    connecting = true;
    connectStart = millis();
  }
  if (serverUp) server.handleClient();
}

bool net_connected() { return WiFi.status() == WL_CONNECTED; }
bool net_connecting() { return connecting && !net_connected(); }

void net_scan_start() {
  WiFi.scanDelete();
  WiFi.scanNetworks(true);
}
int net_scan_state() {
  int n = WiFi.scanComplete();
  if (n == WIFI_SCAN_RUNNING) return -1;
  if (n < 0) return -2;
  return n;
}

String net_mac() { return WiFi.macAddress(); }
String net_ip() { return WiFi.localIP().toString(); }
String net_mask() { return WiFi.subnetMask().toString(); }
String net_gateway() { return WiFi.gatewayIP().toString(); }
String net_dns() { return WiFi.dnsIP().toString(); }
String net_ssid() { return WiFi.SSID(); }
int net_rssi() { return WiFi.RSSI(); }
String net_remote_url() {
  return "http://" + sanitize_host(cfg.remoteHost) + ".local";
}

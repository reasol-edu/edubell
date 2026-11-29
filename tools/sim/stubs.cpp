// Sustitutos del hardware para el simulador: hora fija, red falsa y relé sin efecto.
#include "Arduino.h"
#include "WiFi.h"
#include "model.h"
#include "bell.h"
#include "timeutil.h"
#include "netmgr.h"
#include "sim_state.h"

FakeWiFi WiFi;
SimState sim;

// ---- persistencia: no hace nada
bool cfg_save() { cfg_rev++; return true; }
bool cfg_load() { return true; }

// ---- relé
void bell_init() {}
void bell_ring(uint32_t) {}
void bell_hold(bool) {}
void bell_alarm_start(uint8_t id) { sim.alarmId = id; }
void bell_alarm_stop() { sim.alarmId = 0; }
uint8_t bell_alarm_active() { return sim.alarmId; }
bool bell_relay_on() { return sim.alarmId != 0; }

// ---- hora (fija; el harness la cambia con sim.now)
const TzInfo TZ_TABLE[] = {
  {"Europa/Madrid", "CET-1CEST,M3.5.0,M10.5.0/3"}, {"Atlántico/Canarias", "WET0WEST,M3.5.0/1,M10.5.0"},
  {"Europa/Lisboa", "WET0WEST,M3.5.0/1,M10.5.0"}, {"Europa/Londres", "GMT0BST,M3.5.0/1,M10.5.0"},
  {"UTC", "UTC0"}};
const int TZ_COUNT = 5;
void time_init() {}
void time_apply() {}
bool time_valid() { return sim.timeValid; }
void time_set_manual(int, int, int, int, int, int) { sim.timeValid = true; }
bool time_now(struct tm &t) {
  if (!sim.timeValid) return false;
  t = sim.now;
  return true;
}
int time_dow_mon0(const struct tm &t) { return (t.tm_wday + 6) % 7; }

// ---- red
void net_init() {}
void net_loop() {}
bool net_connected() { return sim.wifi; }
bool net_connecting() { return false; }
void net_connect(const String &s, const String &p) { cfg.wifiSsid = s; cfg.wifiPass = p; sim.wifi = true; }
void net_forget() { cfg.wifiSsid = ""; sim.wifi = false; }
void net_remote_apply() {}
void net_scan_start() { sim.scanPolls = 0; }
int net_scan_state() { return ++sim.scanPolls < 2 ? -1 : 4; }
String net_mac() { return "A0:B7:65:4C:12:DE"; }
String net_ip() { return "192.168.1.57"; }
String net_mask() { return "255.255.255.0"; }
String net_gateway() { return "192.168.1.1"; }
String net_dns() { return "192.168.1.1"; }
String net_ssid() { return cfg.wifiSsid; }
int net_rssi() { return -58; }
String net_remote_url() { return "http://" + cfg.remoteHost + ".local"; }

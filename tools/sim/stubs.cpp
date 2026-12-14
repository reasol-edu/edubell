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
bool bell_test_pattern(const std::vector<uint32_t> &) { return !sim.alarmId && (sim.testing = true); }
void bell_test_stop() { sim.testing = false; }
bool bell_test_active() { return sim.testing; }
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
void net_ip_apply() {}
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

// ---- actualización remota (estado simulado)
#include "fw_update.h"
const char *fw_state_name(FwState s) { (void)s; return ""; }
int fw_data_model() { return 1; }
bool fw_update_check_async() { sim.fwState = 3; return true; }
bool fw_update_install_async(const char *) { sim.fwState = 4; return true; }
void fw_update_service() {}
void fw_update_status(FwStatus &o) {
  memset(&o, 0, sizeof o);
  o.state = (FwState)sim.fwState;
  strcpy(o.env, "esp32-8048S070C");
  strcpy(o.current, EDUBELL_VERSION);
  o.data_model = 1;
  if (sim.fwState >= 2) { strcpy(o.latest, "v1.1.0"); o.size = 2150288; o.has_digest = true; o.n_releases = 3; strcpy(o.target, "v1.1.0"); }
  o.done = sim.fwDone;
  if (sim.fwState == 6) { o.n_releases = 0; strcpy(o.error, "Sin conexión WiFi"); }
}
int fw_update_releases(FwReleaseInfo *out, int max) {
  static const struct { const char *tag; int cmp; } R[] = {{"v1.1.0", 1}, {"v1.0.0", 0}, {"v0.9.0", -1}};
  int n = 0;
  for (; n < 3 && n < max; n++) {
    memset(&out[n], 0, sizeof out[n]);
    strcpy(out[n].tag, R[n].tag);
    out[n].cmp = R[n].cmp;
    out[n].installed = R[n].cmp == 0;
    out[n].size = 2150288;
    out[n].has_digest = true;
  }
  return n;
}

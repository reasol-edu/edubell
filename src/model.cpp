#include "model.h"
#include <ArduinoJson.h>
#include <LittleFS.h>
#include <algorithm>

Config cfg;
uint32_t cfg_rev = 0;
static const char *CFG_PATH = "/config.json";

void cfg_defaults() {
  cfg = Config();
  cfg.bells.push_back({1, "Timbre corto", 1500});
  cfg.bells.push_back({2, "Timbre largo", 4000});
  cfg.alarms.push_back({1, "Confinamiento", {2000, 3500, 4000, 3500}});
  cfg.alarms.push_back({2, "Evacuación", {10000, 2000}});
  Program p;
  p.id = 1;
  p.name = "Horario ordinario";
  cfg.programs.push_back(p);
  cfg.activeProgram = 1;
}

template <typename T> static T *find_by_id(std::vector<T> &v, uint8_t id) {
  for (auto &e : v) if (e.id == id) return &e;
  return nullptr;
}
BellType *find_bell(uint8_t id) { return find_by_id(cfg.bells, id); }
Program *find_program(uint8_t id) { return find_by_id(cfg.programs, id); }
AlarmType *find_alarm(uint8_t id) { return find_by_id(cfg.alarms, id); }
Program *active_program() { return find_program(cfg.activeProgram); }

template <typename T> static uint8_t next_id(std::vector<T> &v) {
  uint8_t m = 0;
  for (auto &e : v) m = max(m, e.id);
  return m + 1;
}
uint8_t next_id_bell() { return next_id(cfg.bells); }
uint8_t next_id_program() { return next_id(cfg.programs); }
uint8_t next_id_alarm() { return next_id(cfg.alarms); }

bool bell_in_use(uint8_t id) {
  for (auto &p : cfg.programs)
    for (auto &d : p.day)
      for (auto &r : d)
        if (r.type == id) return true;
  return false;
}

void sort_rings(Program &p) {
  for (auto &d : p.day)
    std::stable_sort(d.begin(), d.end(), [](const Ring &a, const Ring &b) { return a.minute < b.minute; });
}
void sort_nonschool() {
  std::sort(cfg.nonSchool.begin(), cfg.nonSchool.end());
  cfg.nonSchool.erase(std::unique(cfg.nonSchool.begin(), cfg.nonSchool.end()), cfg.nonSchool.end());
}

bool cfg_save() {
  cfg_rev++;
  JsonDocument d;
  d["center"] = cfg.centerName;
  d["ts"] = JsonArray();
  d["ts"][0] = cfg.termStartD; d["ts"][1] = cfg.termStartM;
  d["te"][0] = cfg.termEndD;   d["te"][1] = cfg.termEndM;
  JsonArray ns = d["nonSchool"].to<JsonArray>();
  for (auto v : cfg.nonSchool) ns.add(v);
  d["tz"] = cfg.tz;
  d["ntp"] = cfg.ntp;
  d["ssid"] = cfg.wifiSsid;
  d["wpass"] = cfg.wifiPass;
  d["remote"] = cfg.remoteEnabled;
  d["host"] = cfg.remoteHost;
  d["rpass"] = cfg.remotePass;
  d["lang"] = cfg.lang;
  d["active"] = cfg.activeProgram;
  JsonArray bells = d["bells"].to<JsonArray>();
  for (auto &b : cfg.bells) {
    JsonObject o = bells.add<JsonObject>();
    o["id"] = b.id; o["n"] = b.name; o["ms"] = b.durMs;
  }
  JsonArray al = d["alarms"].to<JsonArray>();
  for (auto &a : cfg.alarms) {
    JsonObject o = al.add<JsonObject>();
    o["id"] = a.id; o["n"] = a.name;
    JsonArray s = o["s"].to<JsonArray>();
    for (auto v : a.steps) s.add(v);
  }
  JsonArray pr = d["programs"].to<JsonArray>();
  for (auto &p : cfg.programs) {
    JsonObject o = pr.add<JsonObject>();
    o["id"] = p.id; o["n"] = p.name;
    JsonArray days = o["d"].to<JsonArray>();
    for (auto &day : p.day) {
      JsonArray da = days.add<JsonArray>();
      for (auto &r : day) { da.add(r.minute); da.add(r.type); }
    }
  }
  // Escritura atómica: fichero temporal + renombrado.
  File f = LittleFS.open("/config.tmp", "w");
  if (!f) return false;
  serializeJson(d, f);
  f.close();
  if (LittleFS.rename("/config.tmp", CFG_PATH)) return true;
  LittleFS.remove(CFG_PATH);  // por si el sistema de ficheros no sobrescribe en rename
  return LittleFS.rename("/config.tmp", CFG_PATH);
}

bool cfg_load() {
  cfg_defaults();
  File f = LittleFS.open(CFG_PATH, "r");
  if (!f) f = LittleFS.open("/config.tmp", "r");  // corte de luz durante un guardado
  if (!f) return false;
  JsonDocument d;
  if (deserializeJson(d, f)) { f.close(); cfg_defaults(); return false; }
  f.close();
  cfg = Config();
  cfg.centerName = d["center"] | "Centro educativo";
  cfg.termStartD = d["ts"][0] | 8; cfg.termStartM = d["ts"][1] | 9;
  cfg.termEndD = d["te"][0] | 22;  cfg.termEndM = d["te"][1] | 6;
  for (JsonVariant v : d["nonSchool"].as<JsonArray>()) cfg.nonSchool.push_back(v.as<uint16_t>());
  cfg.tz = d["tz"] | 0;
  cfg.ntp = d["ntp"] | true;
  cfg.wifiSsid = d["ssid"] | "";
  cfg.wifiPass = d["wpass"] | "";
  cfg.remoteEnabled = d["remote"] | false;
  cfg.remoteHost = d["host"] | "edubell";
  cfg.remotePass = d["rpass"] | "";
  cfg.lang = d["lang"] | 0;
  cfg.activeProgram = d["active"] | 0;
  for (JsonObject o : d["bells"].as<JsonArray>())
    cfg.bells.push_back({o["id"].as<uint8_t>(), o["n"] | "", o["ms"] | 1500u});
  for (JsonObject o : d["alarms"].as<JsonArray>()) {
    AlarmType a{o["id"].as<uint8_t>(), o["n"] | "", {}};
    for (JsonVariant v : o["s"].as<JsonArray>()) a.steps.push_back(v.as<uint32_t>());
    cfg.alarms.push_back(a);
  }
  for (JsonObject o : d["programs"].as<JsonArray>()) {
    Program p;
    p.id = o["id"]; p.name = o["n"] | "";
    int i = 0;
    for (JsonArray da : o["d"].as<JsonArray>()) {
      if (i >= 7) break;
      for (size_t k = 0; k + 1 < da.size(); k += 2)
        p.day[i].push_back({da[k].as<uint16_t>(), da[k + 1].as<uint8_t>()});
      i++;
    }
    sort_rings(p);
    cfg.programs.push_back(p);
  }
  sort_nonschool();
  return true;
}

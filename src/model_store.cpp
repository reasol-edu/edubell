// Persistencia de la configuración (JSON en LittleFS). Separado de model.cpp para
// poder compilar el modelo en el simulador del PC (tools/sim) sin LittleFS.
#include "model.h"
#include <ArduinoJson.h>
#include <LittleFS.h>
#include "display.h"

static const char *CFG_PATH = "/config.json";

static String lastSaved;  // contenido de la última versión guardada: si no cambia, no se toca la flash

static String build_json() {
  JsonDocument d;
  d["center"] = cfg.centerName;
  d["ts"][0] = cfg.termStartD; d["ts"][1] = cfg.termStartM;
  d["te"][0] = cfg.termEndD;   d["te"][1] = cfg.termEndM;
  JsonArray ns = d["nonSchool"].to<JsonArray>();
  for (auto v : cfg.nonSchool) ns.add(v);
  d["tz"] = cfg.tz;
  d["ntp"] = cfg.ntp;
  d["ssid"] = cfg.wifiSsid;
  d["wpass"] = cfg.wifiPass;
  d["ipman"] = cfg.ipManual;
  d["ip"] = cfg.ipAddr;
  d["mask"] = cfg.ipMask;
  d["gw"] = cfg.ipGateway;
  d["dns"] = cfg.ipDns;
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
  // Serializar en RAM y escribir de una vez: menos operaciones de flash = menos tiempo con la
  // caché desactivada, que es cuando el panel RGB pierde el sincronismo.
  String out;
  serializeJson(d, out);
  return out;
}

bool cfg_save() {
  String out = build_json();
  if (out == lastSaved) return true;  // sin cambios: ni escritura en flash ni parpadeo de pantalla
  // Escribir en flash desactiva la caché y desincroniza el panel RGB: se apaga y recrea alrededor.
  bool susp = display_suspend();
  File f = LittleFS.open("/config.tmp", "w");
  if (!f) { display_resume(susp); return false; }
  size_t n = f.write((const uint8_t *)out.c_str(), out.length());
  f.close();
  if (n != out.length()) { LittleFS.remove("/config.tmp"); display_resume(susp); return false; }
  bool ok = LittleFS.rename("/config.tmp", CFG_PATH);
  if (!ok) {
    LittleFS.remove(CFG_PATH);  // por si el sistema de ficheros no sobrescribe en rename
    ok = LittleFS.rename("/config.tmp", CFG_PATH);
  }
  display_resume(susp);
  if (ok) { lastSaved = out; cfg_rev++; }
  return ok;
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
  cfg.ipManual = d["ipman"] | false;
  cfg.ipAddr = d["ip"] | "";
  cfg.ipMask = d["mask"] | "";
  cfg.ipGateway = d["gw"] | "";
  cfg.ipDns = d["dns"] | "";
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
  lastSaved = build_json();  // referencia para no reescribir lo que ya está guardado
  return true;
}

#include "webapi.h"
#include <ArduinoJson.h>
#include "model.h"
#include "bell.h"
#include "timeutil.h"
#include "i18n.h"
#include "ui.h"
#include "fw_update.h"

static WebServer *S;
static bool (*AUTH)();

static constexpr size_t MAX_BELLS = 32, MAX_ALARMS = 16, MAX_PROGRAMS = 16;
static constexpr uint32_t MIN_MS = 100, MAX_MS = 60000;

// ------------------------------------------------------------------ utilidades
static void send_json(JsonDocument &d, int code = 200) {
  String o;
  serializeJson(d, o);
  S->sendHeader("Cache-Control", "no-store");
  S->send(code, "application/json", o);
}
static void fail(int code, const char *msg) {
  JsonDocument d;
  d["error"] = msg;
  send_json(d, code);
}
static bool read_body(JsonDocument &d) {
  if (!S->hasArg("plain") || deserializeJson(d, S->arg("plain"))) { fail(400, "JSON no válido"); return false; }
  return true;
}
// GET: sólo autenticación. POST: autenticación + cabecera anti-CSRF.
static bool guard(bool post) {
  if (!AUTH()) return false;
  if (post && !S->hasHeader("X-EduBell")) { fail(403, "Falta la cabecera X-EduBell"); return false; }
  return true;
}
static bool changed(bool restartUi = false) {
  bool ok = cfg_save();
  if (restartUi) ui::main_invalidate();
  return ok;
}
static bool valid_dm(int d, int m) {
  static const int dim[] = {31, 29, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  return m >= 1 && m <= 12 && d >= 1 && d <= dim[m - 1];
}
static String clean_name(JsonVariant v, size_t maxLen) {
  String s = v.as<const char *>() ? v.as<const char *>() : "";
  s.trim();
  if (s.length() > maxLen) {
    size_t n = maxLen;
    while (n > 0 && ((uint8_t)s[n] & 0xC0) == 0x80) n--;  // no cortar un carácter UTF-8 a medias
    s = s.substring(0, n);
  }
  return s;
}

// ------------------------------------------------------------------ centro
static void center_get() {
  if (!guard(false)) return;
  JsonDocument d;
  d["name"] = cfg.centerName;
  d["ts"][0] = cfg.termStartD; d["ts"][1] = cfg.termStartM;
  d["te"][0] = cfg.termEndD;   d["te"][1] = cfg.termEndM;
  JsonArray ns = d["nonSchool"].to<JsonArray>();
  for (auto v : cfg.nonSchool) ns.add(v);
  d["lang"] = cfg.lang;
  JsonArray l = d["langs"].to<JsonArray>();
  for (int i = 0; i < LANG_COUNT; i++) l.add(lang_name(i));
  send_json(d);
}

static void center_set() {
  if (!guard(true)) return;
  JsonDocument d;
  if (!read_body(d)) return;
  String name = clean_name(d["name"], 60);
  if (name.isEmpty()) { fail(400, "El nombre del centro no puede estar vacío"); return; }
  int sd = d["ts"][0] | 0, sm = d["ts"][1] | 0, ed = d["te"][0] | 0, em = d["te"][1] | 0;
  if (!valid_dm(sd, sm) || !valid_dm(ed, em)) { fail(400, "Fecha de período lectivo no válida"); return; }
  std::vector<uint16_t> ns;
  for (JsonVariant v : d["nonSchool"].as<JsonArray>()) {
    int x = v.as<int>();
    if (!valid_dm(x % 100, x / 100)) { fail(400, "Día no lectivo no válido"); return; }
    ns.push_back(x);
    if (ns.size() > 400) { fail(400, "Demasiados días no lectivos"); return; }
  }
  int lang = d["lang"] | (int)cfg.lang;
  if (lang < 0 || lang >= LANG_COUNT) { fail(400, "Idioma no válido"); return; }
  cfg.centerName = name;
  cfg.termStartD = sd; cfg.termStartM = sm; cfg.termEndD = ed; cfg.termEndM = em;
  cfg.nonSchool = ns;
  sort_nonschool();
  cfg.lang = lang;
  if (!changed(true)) { fail(500, "No se pudo guardar la configuración"); return; }
  center_get();
}

// ------------------------------------------------------------------ fecha y hora
static void datetime_get() {
  if (!guard(false)) return;
  JsonDocument d;
  d["tz"] = cfg.tz;
  JsonArray z = d["tzs"].to<JsonArray>();
  for (int i = 0; i < TZ_COUNT; i++) z.add(TZ_TABLE[i].name);
  d["ntp"] = cfg.ntp;
  d["valid"] = time_valid();
  struct tm t;
  if (time_now(t)) {
    d["now"]["y"] = t.tm_year + 1900; d["now"]["mo"] = t.tm_mon + 1; d["now"]["d"] = t.tm_mday;
    d["now"]["h"] = t.tm_hour; d["now"]["mi"] = t.tm_min; d["now"]["s"] = t.tm_sec;
    char z5[8];
    strftime(z5, sizeof z5, "%z", &t);
    d["offset"] = z5;
    d["dst"] = t.tm_isdst > 0;
  }
  send_json(d);
}

static bool leap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

static void datetime_set() {
  if (!guard(true)) return;
  JsonDocument d;
  if (!read_body(d)) return;
  // 1) validar todo antes de tocar nada
  int tz = cfg.tz;
  bool ntp = cfg.ntp;
  if (!d["tz"].isNull()) {
    tz = d["tz"] | -1;
    if (tz < 0 || tz >= TZ_COUNT) { fail(400, "Zona horaria no válida"); return; }
  }
  if (!d["ntp"].isNull()) ntp = d["ntp"].as<bool>();
  bool setTime = !d["set"].isNull();
  int y = 0, mo = 0, dd = 0, h = 0, mi = 0;
  if (setTime) {
    if (ntp) { fail(409, "Desactiva la sincronización automática para fijar la hora a mano"); return; }
    y = d["set"]["y"] | 0; mo = d["set"]["mo"] | 0; dd = d["set"]["d"] | 0;
    h = d["set"]["h"] | -1; mi = d["set"]["mi"] | -1;
    if (y < 2024 || y > 2050 || !valid_dm(dd, mo) || (mo == 2 && dd == 29 && !leap(y)) || h < 0 || h > 23 || mi < 0 || mi > 59) {
      fail(400, "Fecha u hora no válida");
      return;
    }
  }
  // 2) aplicar
  cfg.tz = tz;
  cfg.ntp = ntp;
  time_apply();
  if (setTime) time_set_manual(y, mo, dd, h, mi, 0);
  if (!changed(false)) { fail(500, "No se pudo guardar la configuración"); return; }
  datetime_get();
}

// ------------------------------------------------------------------ timbres
static void bells_get() {
  if (!guard(false)) return;
  JsonDocument d;
  JsonArray a = d["bells"].to<JsonArray>();
  for (auto &b : cfg.bells) {
    JsonObject o = a.add<JsonObject>();
    o["id"] = b.id; o["name"] = b.name; o["ms"] = b.durMs; o["used"] = bell_in_use(b.id);
  }
  send_json(d);
}

static void bell_save() {
  if (!guard(true)) return;
  JsonDocument d;
  if (!read_body(d)) return;
  String name = clean_name(d["name"], 40);
  uint32_t ms = d["ms"] | 0;
  if (name.isEmpty()) { fail(400, "El nombre no puede estar vacío"); return; }
  if (ms < MIN_MS || ms > MAX_MS) { fail(400, "La duración debe estar entre 0,1 y 60 s"); return; }
  int id = d["id"] | 0;
  if (id) {
    BellType *b = find_bell(id);
    if (!b) { fail(404, "Tipo de timbre inexistente"); return; }
    b->name = name; b->durMs = ms;
  } else {
    if (cfg.bells.size() >= MAX_BELLS) { fail(409, "Demasiados tipos de timbre"); return; }
    cfg.bells.push_back({next_id_bell(), name, ms});
  }
  if (!changed(true)) { fail(500, "No se pudo guardar la configuración"); return; }
  bells_get();
}

// Prueba con los valores recibidos, aunque aún no se hayan guardado.
static void bell_test() {
  if (!guard(true)) return;
  JsonDocument d;
  if (!read_body(d)) return;
  uint32_t ms = d["ms"] | 0;
  if (ms < MIN_MS || ms > MAX_MS) { fail(400, "La duración debe estar entre 0,1 y 60 s"); return; }
  if (bell_alarm_active()) { fail(409, "Hay una alarma activa: no se puede probar ahora"); return; }
  bell_ring(ms);
  JsonDocument r;
  r["ms"] = ms;
  send_json(r);
}

static void bell_delete() {
  if (!guard(true)) return;
  int id = S->arg("id").toInt();
  for (size_t i = 0; i < cfg.bells.size(); i++)
    if (cfg.bells[i].id == id) {
      if (bell_in_use(id)) { fail(409, "No se puede eliminar: se usa en algún programa"); return; }
      cfg.bells.erase(cfg.bells.begin() + i);
      if (!changed(true)) { fail(500, "No se pudo guardar la configuración"); return; }
      bells_get();
      return;
    }
  fail(404, "Tipo de timbre inexistente");
}

// ------------------------------------------------------------------ alarmas
static void alarms_get() {
  if (!guard(false)) return;
  JsonDocument d;
  d["active"] = bell_alarm_active();
  JsonArray a = d["alarms"].to<JsonArray>();
  for (auto &x : cfg.alarms) {
    JsonObject o = a.add<JsonObject>();
    o["id"] = x.id; o["name"] = x.name;
    JsonArray s = o["steps"].to<JsonArray>();
    for (auto v : x.steps) s.add(v);
  }
  send_json(d);
}

// Lee y valida el patrón; si no es válido responde con el error y devuelve false.
static bool read_steps(JsonDocument &d, std::vector<uint32_t> &steps) {
  for (JsonVariant v : d["steps"].as<JsonArray>()) {
    uint32_t ms = v.as<uint32_t>();
    if (ms < MIN_MS || ms > MAX_MS) { fail(400, "Cada tramo debe durar entre 0,1 y 60 s"); return false; }
    steps.push_back(ms);
  }
  if (steps.size() < 2 || steps.size() % 2 || steps.size() > (size_t)MAX_ALARM_STEPS) {
    fail(400, "El patrón debe tener de 1 a 8 pares timbre+pausa");
    return false;
  }
  return true;
}

static void alarm_test() {
  if (!guard(true)) return;
  JsonDocument d;
  if (!read_body(d)) return;
  std::vector<uint32_t> steps;
  if (!read_steps(d, steps)) return;
  if (!bell_test_pattern(steps)) { fail(409, "Hay una alarma activa: no se puede probar ahora"); return; }
  uint32_t total = 0;
  for (auto s : steps) total += s;
  JsonDocument r;
  r["ms"] = total;
  send_json(r);
}

static void alarm_test_stop() {
  if (!guard(true)) return;
  bell_test_stop();
  JsonDocument r;
  r["ms"] = 0;
  send_json(r);
}

static void alarm_save() {
  if (!guard(true)) return;
  JsonDocument d;
  if (!read_body(d)) return;
  String name = clean_name(d["name"], 40);
  if (name.isEmpty()) { fail(400, "El nombre no puede estar vacío"); return; }
  std::vector<uint32_t> steps;
  if (!read_steps(d, steps)) return;
  int id = d["id"] | 0;
  if (id) {
    AlarmType *a = find_alarm(id);
    if (!a) { fail(404, "Alarma inexistente"); return; }
    a->name = name; a->steps = steps;
    if (bell_alarm_active() == id) bell_alarm_stop();  // el patrón cambió: se detiene por seguridad
  } else {
    if (cfg.alarms.size() >= MAX_ALARMS) { fail(409, "Demasiadas alarmas"); return; }
    cfg.alarms.push_back({next_id_alarm(), name, steps});
  }
  if (!changed(true)) { fail(500, "No se pudo guardar la configuración"); return; }
  alarms_get();
}

static void alarm_delete() {
  if (!guard(true)) return;
  int id = S->arg("id").toInt();
  for (size_t i = 0; i < cfg.alarms.size(); i++)
    if (cfg.alarms[i].id == id) {
      if (bell_alarm_active() == id) bell_alarm_stop();
      cfg.alarms.erase(cfg.alarms.begin() + i);
      if (!changed(true)) { fail(500, "No se pudo guardar la configuración"); return; }
      alarms_get();
      return;
    }
  fail(404, "Alarma inexistente");
}

// ------------------------------------------------------------------ programas
static void programs_get() {
  if (!guard(false)) return;
  JsonDocument d;
  d["active"] = cfg.activeProgram;
  JsonArray b = d["bells"].to<JsonArray>();
  for (auto &x : cfg.bells) {
    JsonObject o = b.add<JsonObject>();
    o["id"] = x.id; o["name"] = x.name;
  }
  JsonArray pr = d["programs"].to<JsonArray>();
  for (auto &p : cfg.programs) {
    JsonObject o = pr.add<JsonObject>();
    o["id"] = p.id; o["name"] = p.name;
    JsonArray days = o["days"].to<JsonArray>();
    for (auto &day : p.day) {
      JsonArray da = days.add<JsonArray>();
      for (auto &r : day) { da.add(r.minute); da.add(r.type); }  // [minuto, tipo, minuto, tipo…]
    }
  }
  send_json(d);
}

static void program_save() {
  if (!guard(true)) return;
  JsonDocument d;
  if (!read_body(d)) return;
  String name = clean_name(d["name"], 40);
  if (name.isEmpty()) { fail(400, "El nombre no puede estar vacío"); return; }
  JsonArray days = d["days"].as<JsonArray>();
  if (days.size() != 7) { fail(400, "Un programa tiene 7 días"); return; }
  Program np;
  np.name = name;
  int di = 0;
  for (JsonVariant dv : days) {
    if (!dv.is<JsonArray>()) { fail(400, "Lista de timbres no válida"); return; }
    JsonArray da = dv.as<JsonArray>();
    if (da.size() % 2 || da.size() > 400) { fail(400, "Lista de timbres no válida"); return; }
    for (size_t k = 0; k < da.size(); k += 2) {
      int m = da[k] | -1, t = da[k + 1] | 0;
      if (m < 0 || m > 1439) { fail(400, "Hora no válida"); return; }
      if (t < 1 || t > 255 || !find_bell(t)) { fail(400, "Tipo de timbre inexistente"); return; }
      for (auto &r : np.day[di])
        if (r.minute == m) { fail(400, "Hay dos timbres a la misma hora el mismo día"); return; }
      np.day[di].push_back({(uint16_t)m, (uint8_t)t});
    }
    di++;
  }
  sort_rings(np);
  int id = d["id"] | 0;
  if (id) {
    Program *p = find_program(id);
    if (!p) { fail(404, "Programa inexistente"); return; }
    np.id = p->id;
    *p = np;
  } else {
    if (cfg.programs.size() >= MAX_PROGRAMS) { fail(409, "Demasiados programas"); return; }
    np.id = next_id_program();
    cfg.programs.push_back(np);
    if (!cfg.activeProgram) cfg.activeProgram = np.id;
  }
  if (!changed(true)) { fail(500, "No se pudo guardar la configuración"); return; }
  programs_get();
}

static void program_delete() {
  if (!guard(true)) return;
  int id = S->arg("id").toInt();
  for (size_t i = 0; i < cfg.programs.size(); i++)
    if (cfg.programs[i].id == id) {
      cfg.programs.erase(cfg.programs.begin() + i);
      if (cfg.activeProgram == id) cfg.activeProgram = 0;
      if (!changed(true)) { fail(500, "No se pudo guardar la configuración"); return; }
      programs_get();
      return;
    }
  fail(404, "Programa inexistente");
}

static void program_activate() {
  if (!guard(true)) return;
  JsonDocument d;
  if (!read_body(d)) return;
  int id = d["id"] | 0;
  if (id && !find_program(id)) { fail(404, "Programa inexistente"); return; }
  cfg.activeProgram = id;  // 0 = ningún programa
  if (!changed(true)) { fail(500, "No se pudo guardar la configuración"); return; }
  programs_get();
}

// ------------------------------------------------------------------ actualización remota
static void fw_status_json() {
  FwStatus st;
  fw_update_status(st);
  JsonDocument d;
  d["state"] = fw_state_name(st.state);
  d["env"] = st.env;
  d["current"] = st.current;
  d["latest"] = st.latest;
  d["notes_url"] = st.notes_url;
  d["size"] = st.size;
  d["done"] = st.done;
  d["has_digest"] = st.has_digest;
  d["error"] = st.error;
  d["data_model"] = st.data_model;
  d["target"] = st.target;
  FwReleaseInfo ri[FW_MAX_RELEASES];
  const int nr = fw_update_releases(ri, FW_MAX_RELEASES);
  JsonArray ra = d["releases"].to<JsonArray>();
  for (int i = 0; i < nr; i++) {
    JsonObject o = ra.add<JsonObject>();
    o["tag"] = ri[i].tag;
    o["pre"] = ri[i].prerelease;
    o["installed"] = ri[i].installed;
    o["cmp"] = (int)ri[i].cmp;
    o["size"] = ri[i].size;
    o["has_digest"] = ri[i].has_digest;
  }
  send_json(d);
}

static void fw_status() {
  if (!guard(false)) return;
  fw_status_json();
}

static void fw_check() {
  if (!guard(true)) return;
  if (!fw_update_check_async()) { fail(409, "Ya hay una operación de actualización en curso"); return; }
  fw_status_json();
}

static void fw_install() {
  if (!guard(true)) return;
  if (bell_alarm_active()) { fail(409, "Hay una alarma activa: no se puede actualizar ahora"); return; }
  // ?tag=vX.Y.Z elige la versión (una de las que lista /api/fw/status); sin él, la última estable
  if (!fw_update_install_async(S->arg("tag").c_str())) {
    fail(409, "No hay una versión disponible para instalar, la etiqueta no es de la lista o hay otra operación en curso");
    return;
  }
  fw_status_json();
}

// ------------------------------------------------------------------ registro
void webapi_setup(WebServer &server, bool (*auth)()) {
  S = &server;
  AUTH = auth;
  server.on("/api/center", HTTP_GET, center_get);
  server.on("/api/center", HTTP_POST, center_set);
  server.on("/api/datetime", HTTP_GET, datetime_get);
  server.on("/api/datetime", HTTP_POST, datetime_set);
  server.on("/api/bells", HTTP_GET, bells_get);
  server.on("/api/bell/save", HTTP_POST, bell_save);
  server.on("/api/bell/delete", HTTP_POST, bell_delete);
  server.on("/api/bell/test", HTTP_POST, bell_test);
  server.on("/api/alarms", HTTP_GET, alarms_get);
  server.on("/api/alarm/save", HTTP_POST, alarm_save);
  server.on("/api/alarm/delete", HTTP_POST, alarm_delete);
  server.on("/api/alarm/test", HTTP_POST, alarm_test);
  server.on("/api/alarm/test/stop", HTTP_POST, alarm_test_stop);
  server.on("/api/programs", HTTP_GET, programs_get);
  server.on("/api/program/save", HTTP_POST, program_save);
  server.on("/api/program/delete", HTTP_POST, program_delete);
  server.on("/api/program/activate", HTTP_POST, program_activate);
  server.on("/api/fw/status", HTTP_GET, fw_status);
  server.on("/api/fw/check", HTTP_POST, fw_check);
  server.on("/api/fw/install", HTTP_POST, fw_install);
}

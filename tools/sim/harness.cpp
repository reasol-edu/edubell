// Simulador de la UI de EduBell en el PC: LVGL + UI real + datos de ejemplo, volcado a PPM.
// uso: preview <escena> <salida.ppm>
#include <lvgl.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include "Arduino.h"
#include "model.h"
#include "bell.h"
#include "i18n.h"
#include "ui.h"
#include "sim_state.h"

static uint32_t g_now = 0;
uint32_t millis() { return g_now; }
static uint16_t *fb;
static const int W = 800, H = 480;

static void flush_cb(lv_display_t *d, const lv_area_t *a, uint8_t *px) {
  const uint16_t *src = (const uint16_t *)px;
  int w = a->x2 - a->x1 + 1;
  for (int y = a->y1; y <= a->y2; y++) memcpy(&fb[y * W + a->x1], src + (y - a->y1) * w, w * 2);
  lv_display_flush_ready(d);
}

static int tx = -1, ty = -1;
static void touch_read(lv_indev_t *, lv_indev_data_t *d) {
  if (tx >= 0) { d->state = LV_INDEV_STATE_PRESSED; d->point.x = tx; d->point.y = ty; }
  else d->state = LV_INDEV_STATE_RELEASED;
}
static void run(int ms) {
  for (int i = 0; i < ms / 16; i++) { g_now += 16; lv_timer_handler(); ui::tick(); }
}
static void press(int x, int y) { tx = x; ty = y; run(60); }
static void release() { tx = -1; ty = -1; run(120); }
static void click(int x, int y) { press(x, y); release(); run(250); }

// Busca un label cuyo texto (ya traducido) contenga `txt`; devuelve su centro.
static bool find_label(lv_obj_t *o, const char *txt, int &nth, lv_point_t &c) {
  if (lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN)) return false;
  if (lv_obj_check_type(o, &lv_label_class)) {
    const char *t = lv_label_get_text(o);
    if (t && strstr(t, txt)) {
      if (nth-- == 0) {
        lv_area_t a; lv_obj_get_coords(o, &a);
        c.x = (a.x1 + a.x2) / 2; c.y = (a.y1 + a.y2) / 2;
        return true;
      }
    }
  }
  uint32_t n = lv_obj_get_child_count(o);
  for (uint32_t i = 0; i < n; i++)
    if (find_label(lv_obj_get_child(o, i), txt, nth, c)) return true;
  return false;
}
static bool locate(const char *spanish, int nth, lv_point_t &c) {
  const char *txt = T(spanish);
  lv_obj_update_layout(lv_screen_active());
  int k = nth;
  if (find_label(lv_layer_top(), txt, k, c)) return true;   // modales encima
  k = nth;
  return find_label(lv_screen_active(), txt, k, c);
}
static void tap(const char *spanish, int nth = 0) {
  lv_point_t c;
  if (!locate(spanish, nth, c)) { fprintf(stderr, "no encuentro «%s»\n", spanish); exit(2); }
  click(c.x, c.y);
}

static void save_ppm(const char *path) {
  FILE *f = fopen(path, "wb");
  fprintf(f, "P6\n%d %d\n255\n", W, H);
  for (int i = 0; i < W * H; i++) {
    uint16_t c = fb[i];
    uint8_t rgb[3] = {(uint8_t)(((c >> 11) & 31) * 255 / 31), (uint8_t)(((c >> 5) & 63) * 255 / 63), (uint8_t)((c & 31) * 255 / 31)};
    fwrite(rgb, 1, 3, f);
  }
  fclose(f);
}

// ---- datos de ejemplo
static void demo_config() {
  cfg_defaults();
  cfg.centerName = "IES Ejemplo";
  cfg.bells.push_back({3, "Aviso de recreo", 3000});
  cfg.nonSchool = {1012, 1101, 1206, 1208, 1225};
  cfg.wifiSsid = "COLEGIO-PROFESORADO";
  cfg.remoteHost = "timbre-ejemplo";
  Program &p = cfg.programs[0];
  p.name = "Horario ordinario";
  const int ord[][2] = {{8 * 60 + 15, 2}, {9 * 60 + 10, 1}, {10 * 60 + 5, 1}, {11 * 60, 3}, {11 * 60 + 30, 1},
                        {12 * 60 + 25, 1}, {13 * 60 + 20, 1}, {14 * 60 + 15, 2}};
  for (int d = 0; d < 5; d++)
    for (auto &r : ord) {
      if (d == 4 && r[0] > 13 * 60 + 20) continue;   // los viernes se sale a las 13:20
      p.day[d].push_back({(uint16_t)r[0], (uint8_t)r[1]});
    }
  Program q; q.id = 2; q.name = "Horario de exámenes";
  for (int d = 0; d < 5; d++) { q.day[d].push_back({9 * 60, 2}); q.day[d].push_back({11 * 60, 3}); q.day[d].push_back({13 * 60, 2}); }
  cfg.programs.push_back(q);
  Program r; r.id = 3; r.name = "Jornada reducida (junio)";
  for (int d = 0; d < 5; d++) { r.day[d].push_back({8 * 60 + 15, 2}); r.day[d].push_back({10 * 60 + 15, 1}); r.day[d].push_back({12 * 60 + 15, 2}); }
  cfg.programs.push_back(r);
  cfg.activeProgram = 1;
}

int main(int argc, char **argv) {
  std::string scene = argc > 1 ? argv[1] : "main";
  const char *out = argc > 2 ? argv[2] : "out/shot.ppm";

  // Lunes 14/09/2026 10:42:15, dentro del período lectivo
  sim.now.tm_year = 126; sim.now.tm_mon = 8; sim.now.tm_mday = 14;
  sim.now.tm_hour = 10; sim.now.tm_min = 42; sim.now.tm_sec = 15;
  sim.now.tm_wday = 1; sim.now.tm_yday = 256;
  demo_config();
  if (scene == "main_notime") sim.timeValid = false;
  if (scene == "updates_available") sim.fwState = 3;
  if (scene == "updates_downloading") { sim.fwState = 4; sim.fwDone = 1100000; }
  if (scene == "updates_error") sim.fwState = 6;
  if (scene == "main_nonschool") cfg.nonSchool.push_back(914), sort_nonschool();
  if (scene == "datetime_picker") cfg.ntp = false;
  if (scene == "remote" || scene == "remote_password") { cfg.remoteEnabled = true; cfg.remotePass = "secreto"; }
  if (scene == "wifi_notconnected") { sim.wifi = false; cfg.wifiSsid = ""; }

  lv_init();
  lv_tick_set_cb([]() -> uint32_t { return g_now; });
  fb = (uint16_t *)calloc(W * H, 2);
  lv_display_t *d = lv_display_create(W, H);
  static uint16_t *buf = (uint16_t *)malloc(W * H * 2);
  lv_display_set_buffers(d, buf, nullptr, W * H * 2, LV_DISPLAY_RENDER_MODE_FULL);
  lv_display_set_flush_cb(d, flush_cb);
  lv_indev_t *ind = lv_indev_create();
  lv_indev_set_type(ind, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(ind, touch_read);
  ui::start();
  run(600);

  auto settings = []() { tap(LV_SYMBOL_SETTINGS); run(300); };
  auto program_edit = [&]() { settings(); tap("Programas"); run(300); tap("Horario ordinario"); run(300); };

  if (scene == "main" || scene == "main_notime" || scene == "main_nonschool") {
  } else if (scene == "main_hold") {
    lv_point_t c;
    locate("Confinamiento", 0, c);
    press(c.x, c.y); run(1600);   // + 500 ms finales: en pleno latido
  } else if (scene == "main_hold_released") {
    lv_point_t c;
    locate("Confinamiento", 0, c);
    press(c.x, c.y); run(2080); release();
  } else if (scene == "main_alarm") {
    bell_alarm_start(1); run(500);
  } else if (scene == "settings") {
    settings();
  } else if (scene == "programs") {
    settings(); tap("Programas");
  } else if (scene == "program_edit") {
    program_edit();
  } else if (scene == "program_add") {
    program_edit(); tap("Añadir timbre");
  } else if (scene == "program_copy") {
    program_edit(); tap("Copiar día a…");
  } else if (scene == "bells") {
    settings(); tap("Timbres");
  } else if (scene == "bell_edit") {
    settings(); tap("Timbres"); run(300); tap("Timbre largo");
  } else if (scene == "bell_duration") {
    settings(); tap("Timbres"); run(300); tap("Timbre largo"); run(300); tap("4,0 s");
  } else if (scene == "alarms") {
    settings(); tap("Alarmas");
  } else if (scene == "alarm_edit") {
    settings(); tap("Alarmas"); run(300); tap("Confinamiento");
  } else if (scene == "alarm_test") {
    settings(); tap("Alarmas"); run(300); tap("Confinamiento"); run(300); tap(LV_SYMBOL_BELL "  Probar esta alarma (un ciclo)");
  } else if (scene == "datetime") {
    settings(); tap("Fecha y hora");
  } else if (scene == "datetime_picker") {
    settings(); tap("Fecha y hora"); run(300); tap("Cambiar…");
  } else if (scene == "center") {
    settings(); tap("Centro educativo");
  } else if (scene == "center_date") {
    settings(); tap("Centro educativo"); run(300); tap("8 de septiembre");
  } else if (scene == "center_name") {
    settings(); tap("Centro educativo"); run(300); tap("IES Ejemplo");
  } else if (scene == "wifi" || scene == "wifi_notconnected") {
    settings(); tap("WiFi");
  } else if (scene == "wifi_ip_auto") {
    settings(); tap("WiFi"); run(300); tap("Configuración IP");
  } else if (scene == "wifi_ip" || scene == "wifi_ip_edit" || scene == "wifi_ip_back") {
    settings(); tap("WiFi"); run(300); tap("Configuración IP"); run(300); click(730, 118);   // interruptor
    if (scene == "wifi_ip_edit") { run(300); tap("192.168.1.57"); }
    if (scene == "wifi_ip_back") { run(300); click(52, 32); }
  } else if (scene == "wifi_scan") {
    settings(); tap("WiFi"); run(300); tap("Buscar redes"); run(1800);
  } else if (scene == "wifi_password") {
    settings(); tap("WiFi"); run(300); tap("Buscar redes"); run(1800); tap("COLEGIO-ADMIN");
  } else if (scene.rfind("updates", 0) == 0) {
    settings(); tap("Actualizaciones");
  } else if (scene == "remote") {
    settings(); tap("Acceso remoto", 0);
  } else if (scene == "remote_password") {
    settings(); tap("Acceso remoto", 0); run(300); tap("••••••••");
  } else {
    fprintf(stderr, "escena desconocida: %s\n", scene.c_str());
    return 1;
  }
  run(500);
  save_ppm(out);
  return 0;
}

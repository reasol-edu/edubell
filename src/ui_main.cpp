#include "ui.h"
#include "ui_common.h"
#include "bell.h"
#include "scheduler.h"
#include "timeutil.h"
#include "netmgr.h"

extern uint32_t cfg_rev;

namespace ui {

static constexpr uint32_t ALARM_HOLD_MS = 5000;

struct AlarmBtn {
  uint8_t id = 0;
  lv_obj_t *btn = nullptr;
  bool pressed = false;
  uint32_t start = 0;
  int lastRem = -1;    // segundos mostrados
  int lastMix = 0;     // mezcla de color aplicada (0 = rojo normal)
};

static lv_obj_t *scr = nullptr;
static lv_obj_t *lName, *lDate, *lTime, *lSec, *lCount, *lWifi, *lRelay, *lProg;
static lv_obj_t *timeline = nullptr, *tlTitle = nullptr;
static lv_obj_t *btnBell = nullptr;
static std::vector<AlarmBtn> abtn;
static lv_obj_t *alarmOverlay = nullptr;
static lv_obj_t *alarmIcon = nullptr;   // círculo con campana: relleno = relé activo (timbre sonando)
static int alarmIconState = -1;
static bool invalid = false;
static uint32_t tlSig = 0xFFFFFFFF;
static int lastSec = -1;

static String alarm_label(const AlarmBtn &a, int remaining) {
  AlarmType *t = find_alarm(a.id);
  String s = t ? t->name : "?";
  char b[48];
  if (remaining >= 0) snprintf(b, sizeof b, T("Mantén… %d s"), remaining);
  else snprintf(b, sizeof b, T("Mantener 5 s"));
  return s + "\n" + b;
}

// Latido doble («pum-pum») una vez por segundo, al compás de la cuenta atrás: 0 = reposo, 255 = máximo.
static int heartbeat(uint32_t ms) {
  auto beat = [](int t, int len, int peak) { return t < 0 || t >= len ? 0 : peak * 4 * t * (len - t) / (len * len); };
  int t = ms % 1000;
  return beat(t, 240, 255) + beat(t - 280, 240, 160);
}

static void alarm_btn_color(AlarmBtn &a, int mix) {
  if (mix == a.lastMix) return;
  a.lastMix = mix;
  lv_obj_set_style_bg_color(a.btn, lv_color_mix(lv_color_hex(C_WARN), lv_color_hex(C_DANGER), mix), 0);
}

// Botón en reposo: color y texto normales.
static void alarm_btn_reset(AlarmBtn &a) {
  a.pressed = false;
  a.lastRem = -1;
  alarm_btn_color(a, 0);
  lv_label_set_text(lv_obj_get_child(a.btn, 0), alarm_label(a, -1).c_str());
}

static void rebuild_timeline(const struct tm *now) {
  lv_obj_clean(timeline);
  DayPlan plan = scheduler_today();
  if (plan.reason != DayReason::OK) {
    const char *msg = T("Hoy no hay timbres programados");
    switch (plan.reason) {
      case DayReason::NO_TIME: msg = T("Hora sin configurar"); break;
      case DayReason::NO_PROGRAM: msg = T("No hay ningún programa activo"); break;
      case DayReason::OUT_OF_TERM: msg = T("Fuera del período lectivo: no hay timbres"); break;
      case DayReason::NON_SCHOOL: msg = T("Hoy es un día no lectivo: no hay timbres"); break;
      default: break;
    }
    lv_obj_set_flex_align(timeline, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    label(timeline, msg, f24, C_MUTED);
    lv_label_set_text(tlTitle, T("Timbres de hoy"));
    return;
  }
  lv_obj_set_flex_align(timeline, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  int sod = now->tm_hour * 3600 + now->tm_min * 60 + now->tm_sec;
  lv_obj_t *nextChip = nullptr;
  int done = 0;
  for (auto &r : plan.rings) {
    bool isDone = r.minute * 60 <= sod;
    bool isNext = !isDone && !nextChip;
    lv_obj_t *c = lv_obj_create(timeline);
    lv_obj_set_size(c, 120, 76);
    lv_obj_set_style_radius(c, 14, 0);
    lv_obj_set_style_pad_all(c, 6, 0);
    lv_obj_set_style_border_width(c, 2, 0);
    lv_obj_remove_flag(c, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_flex_flow(c, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(c, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    uint32_t bg = isDone ? C_DONE : (isNext ? C_WARN : C_CARD2);
    uint32_t fg = isNext ? 0x1A1200 : (isDone ? C_MUTED : C_TEXT);
    lv_obj_set_style_bg_color(c, lv_color_hex(bg), 0);
    lv_obj_set_style_border_color(c, lv_color_hex(isDone ? C_DONE : (isNext ? C_WARN : C_ACCENT)), 0);
    String tt = (isDone ? String(LV_SYMBOL_OK " ") : String()) + fmt_hm(r.minute);
    label(c, tt.c_str(), f24, fg);
    BellType *b = find_bell(r.type);
    lv_obj_t *n = label(c, b ? b->name.c_str() : "?", f16, fg);
    lv_obj_set_size(n, 104, 20);
    lv_label_set_long_mode(n, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_align(n, LV_TEXT_ALIGN_CENTER, 0);
    if (isDone) done++;
    if (isNext) nextChip = c;
  }
  char b[48];
  snprintf(b, sizeof b, "%s  (%d/%d)", T("Timbres de hoy"), done, (int)plan.rings.size());
  lv_label_set_text(tlTitle, b);
  lv_obj_update_layout(timeline);
  if (nextChip) {
    int x = lv_obj_get_x(nextChip) - 300;
    lv_obj_scroll_to_x(timeline, x < 0 ? 0 : x, LV_ANIM_ON);
  } else {
    lv_obj_scroll_to_x(timeline, LV_COORD_MAX, LV_ANIM_OFF);
  }
}

static void update_alarm_icon() {
  if (!alarmOverlay || !alarmIcon) return;
  int on = bell_relay_on() ? 1 : 0;
  if (on == alarmIconState) return;
  alarmIconState = on;
  lv_obj_set_style_bg_color(alarmIcon, lv_color_white(), 0);
  lv_obj_set_style_bg_opa(alarmIcon, on ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
  lv_obj_set_style_text_color(lv_obj_get_child(alarmIcon, 0), on ? lv_color_hex(0x8B1A12) : lv_color_hex(0xFFD6D2), 0);
}

static void update_alarm_overlay() {
  uint8_t id = bell_alarm_active();
  if (id && !alarmOverlay) {
    alarmOverlay = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(alarmOverlay);
    lv_obj_set_size(alarmOverlay, LV_PCT(100), LV_PCT(100));
    lv_obj_set_style_bg_color(alarmOverlay, lv_color_hex(0x8B1A12), 0);
    lv_obj_set_style_bg_opa(alarmOverlay, LV_OPA_COVER, 0);
    lv_obj_add_flag(alarmOverlay, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_flex_flow(alarmOverlay, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(alarmOverlay, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(alarmOverlay, 24, 0);
    label(alarmOverlay, LV_SYMBOL_WARNING "  " , f48, C_TEXT);
    lv_obj_t *t = lv_obj_get_child(alarmOverlay, 0);
    lv_label_set_text(t, T("ALARMA ACTIVA"));
    AlarmType *a = find_alarm(id);
    label(alarmOverlay, a ? a->name.c_str() : "", f48, C_TEXT);
    alarmIcon = lv_obj_create(alarmOverlay);
    lv_obj_remove_style_all(alarmIcon);
    lv_obj_set_size(alarmIcon, 84, 84);
    lv_obj_set_style_radius(alarmIcon, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_border_width(alarmIcon, 4, 0);
    lv_obj_set_style_border_color(alarmIcon, lv_color_white(), 0);
    lv_obj_remove_flag(alarmIcon, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_t *bi = lv_label_create(alarmIcon);
    lv_label_set_text(bi, LV_SYMBOL_BELL);
    lv_obj_set_style_text_font(bi, &lv_font_montserrat_28, 0);
    lv_obj_center(bi);
    alarmIconState = -1;
    update_alarm_icon();
    label(alarmOverlay, T("El programa de timbres está suspendido"), f24, 0xFFD6D2);
    button(alarmOverlay, T("DETENER ALARMA"), 420, 90, 0x000000, []() {
      confirm(T("Detener alarma"), T("¿Seguro que quieres detener la alarma y reanudar el programa?"),
              []() { bell_alarm_stop(); }, T("Detener"), false);
    });
  } else if (!id && alarmOverlay) {
    lv_obj_delete(alarmOverlay);
    alarmOverlay = nullptr;
    alarmIcon = nullptr;
  }
}

static void build_action_bar(lv_obj_t *bar) {
  abtn.clear();
  abtn.reserve(cfg.alarms.size());
  btnBell = lv_button_create(bar);
  lv_obj_set_size(btnBell, 236, 80);
  lv_obj_set_style_bg_color(btnBell, lv_color_hex(C_ACCENT), 0);
  lv_obj_set_style_radius(btnBell, 14, 0);
  lv_obj_t *l = label(btnBell, LV_SYMBOL_BELL "  ", f24, C_TEXT);
  lv_label_set_text_fmt(l, LV_SYMBOL_BELL "  %s\n%s", T("TIMBRE"), T("Mantener pulsado"));
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_center(l);
  on(btnBell, LV_EVENT_PRESSED, [](lv_event_t *) { bell_hold(true); });
  on(btnBell, LV_EVENT_RELEASED, [](lv_event_t *) { bell_hold(false); });
  on(btnBell, LV_EVENT_PRESS_LOST, [](lv_event_t *) { bell_hold(false); });
  on(btnBell, LV_EVENT_DELETE, [](lv_event_t *) { bell_hold(false); });

  for (auto &a : cfg.alarms) {
    abtn.push_back(AlarmBtn());
    AlarmBtn &ab = abtn.back();
    ab.id = a.id;
    lv_obj_t *b = lv_button_create(bar);
    ab.btn = b;
    lv_obj_set_height(b, 80);
    lv_obj_set_flex_grow(b, 1);
    lv_obj_set_style_bg_color(b, lv_color_hex(C_DANGER), 0);
    lv_obj_set_style_radius(b, 14, 0);
    lv_obj_t *lb = label(b, alarm_label(ab, -1).c_str(), f20, C_TEXT);
    lv_obj_set_style_text_align(lb, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_center(lb);
    size_t idx = abtn.size() - 1;
    on(b, LV_EVENT_PRESSED, [idx](lv_event_t *) {
      if (idx < abtn.size()) { abtn[idx].pressed = true; abtn[idx].start = millis(); }
    });
    auto cancel = [idx](lv_event_t *) {
      if (idx < abtn.size()) alarm_btn_reset(abtn[idx]);
    };
    on(b, LV_EVENT_RELEASED, cancel);
    on(b, LV_EVENT_PRESS_LOST, cancel);
  }
}

static void build_main() {
  scr = lv_obj_create(nullptr);
  lv_obj_set_style_bg_color(scr, lv_color_hex(C_BG), 0);
  lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
  lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

  // Cabecera
  lv_obj_t *hdr = lv_obj_create(scr);
  lv_obj_remove_style_all(hdr);
  lv_obj_set_size(hdr, LV_PCT(100), 56);
  lv_obj_set_style_pad_hor(hdr, 16, 0);
  lv_obj_set_flex_flow(hdr, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(hdr, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(hdr, 16, 0);
  lv_obj_remove_flag(hdr, LV_OBJ_FLAG_SCROLLABLE);
  lName = label(hdr, cfg.centerName.c_str(), f24, C_TEXT);
  lv_obj_set_flex_grow(lName, 1);
  lv_label_set_long_mode(lName, LV_LABEL_LONG_DOT);
  lProg = label(hdr, "", f16, C_MUTED);
  lRelay = label(hdr, LV_SYMBOL_BELL, f20, C_MUTED);
  lWifi = label(hdr, LV_SYMBOL_WIFI, f20, C_MUTED);
  lv_obj_t *gear = button(hdr, LV_SYMBOL_SETTINGS, 64, 44, C_CARD2, []() { page_settings(); });

  // Reloj
  lDate = label(scr, "", f32, C_MUTED);
  lv_obj_set_width(lDate, LV_PCT(100));
  lv_obj_set_style_text_align(lDate, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_pos(lDate, 0, 58);

  lv_obj_t *tr = lv_obj_create(scr);
  lv_obj_remove_style_all(tr);
  lv_obj_set_size(tr, LV_PCT(100), 150);
  lv_obj_set_pos(tr, 0, 96);
  lv_obj_set_flex_flow(tr, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(tr, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
  lv_obj_set_style_pad_column(tr, 8, 0);
  lv_obj_remove_flag(tr, LV_OBJ_FLAG_SCROLLABLE);
  lTime = label(tr, "--:--", f128, C_TEXT);
  lv_obj_set_style_pad_bottom(lTime, 0, 0);
  lSec = label(tr, "", f48, C_MUTED);
  lv_obj_set_style_pad_bottom(lSec, 18, 0);

  lCount = label(scr, "", f24, C_WARN);
  lv_obj_set_width(lCount, LV_PCT(100));
  lv_obj_set_style_text_align(lCount, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_pos(lCount, 0, 244);

  // Timeline
  tlTitle = label(scr, T("Timbres de hoy"), f16, C_MUTED);
  lv_obj_set_pos(tlTitle, 20, 280);
  timeline = lv_obj_create(scr);
  lv_obj_remove_style_all(timeline);
  lv_obj_set_pos(timeline, 0, 300);
  lv_obj_set_size(timeline, LV_PCT(100), 86);
  lv_obj_set_style_pad_hor(timeline, 16, 0);
  lv_obj_set_flex_flow(timeline, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(timeline, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(timeline, 10, 0);
  lv_obj_add_flag(timeline, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_scroll_dir(timeline, LV_DIR_HOR);
  lv_obj_set_scrollbar_mode(timeline, LV_SCROLLBAR_MODE_OFF);

  // Barra de acciones
  lv_obj_t *bar = lv_obj_create(scr);
  lv_obj_remove_style_all(bar);
  lv_obj_set_pos(bar, 0, 392);
  lv_obj_set_size(bar, LV_PCT(100), 88);
  lv_obj_set_style_pad_hor(bar, 16, 0);
  lv_obj_set_style_pad_bottom(bar, 4, 0);
  lv_obj_set_flex_flow(bar, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(bar, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(bar, 12, 0);
  lv_obj_remove_flag(bar, LV_OBJ_FLAG_SCROLLABLE);
  build_action_bar(bar);

  tlSig = 0xFFFFFFFF;
  lastSec = -1;
  set_main_screen(scr);
}

void main_show() {
  modal_close();  // un diálogo abierto podría referenciar páginas que se van a borrar
  if (!scr) build_main();
  load(scr, true);
}

static bool main_dirty = false;
void main_invalidate() { main_dirty = true; }

void start() {
  init();
  build_main();
  lv_screen_load(scr);
}

static void fmt_countdown(char *b, size_t n, uint32_t s) {
  if (s >= 3600) snprintf(b, n, "%u:%02u:%02u", (unsigned)(s / 3600), (unsigned)(s / 60 % 60), (unsigned)(s % 60));
  else snprintf(b, n, "%02u:%02u", (unsigned)(s / 60), (unsigned)(s % 60));
}

static void refresh_main() {
  struct tm t;
  bool ok = time_now(t);
  Program *p = active_program();
  lv_label_set_text(lProg, p ? p->name.c_str() : "");
  lv_label_set_text(lName, cfg.centerName.c_str());
  lv_obj_set_style_text_color(lWifi, lv_color_hex(net_connected() ? C_OK : (net_connecting() ? C_WARN : C_MUTED)), 0);
  lv_obj_set_style_text_color(lRelay, lv_color_hex(bell_relay_on() ? C_DANGER : C_MUTED), 0);

  if (!ok) {
    lv_label_set_text(lDate, T("Fecha y hora sin configurar"));
    lv_label_set_text(lTime, "--:--");
    lv_label_set_text(lSec, "");
    lv_label_set_text(lCount, T(LV_SYMBOL_WARNING " Sin hora fiable: los timbres programados están desactivados"));
    lv_obj_set_style_text_color(lCount, lv_color_hex(C_DANGER), 0);
    uint32_t sig = 0x7F000001;
    if (sig != tlSig) { tlSig = sig; struct tm z = {}; rebuild_timeline(&z); }
    return;
  }
  if (t.tm_sec != lastSec) {
    lastSec = t.tm_sec;
    lv_label_set_text(lDate, fmt_full_date(t).c_str());
    char b[8];
    snprintf(b, sizeof b, "%02d:%02d", t.tm_hour, t.tm_min);
    lv_label_set_text(lTime, b);
    snprintf(b, sizeof b, ":%02d", t.tm_sec);
    lv_label_set_text(lSec, b);

    uint32_t secs;
    Ring r;
    lv_obj_set_style_text_color(lCount, lv_color_hex(C_WARN), 0);
    if (bell_alarm_active()) {
      lv_label_set_text(lCount, T("Programa suspendido por alarma"));
    } else if (scheduler_next(secs, r)) {
      char cd[16], line[120];
      fmt_countdown(cd, sizeof cd, secs);
      BellType *bt = find_bell(r.type);
      snprintf(line, sizeof line, "%s %s  ·  %s %s", T("Próximo timbre en"), cd, fmt_hm(r.minute).c_str(), bt ? bt->name.c_str() : "");
      lv_label_set_text(lCount, line);
    } else {
      DayPlan pl = scheduler_today();
      lv_label_set_text(lCount, pl.reason == DayReason::OK ? T("No quedan más timbres hoy") : "");
    }
  }
  // Timeline: reconstruir sólo si cambia el estado
  int sod = t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec;
  DayPlan pl = scheduler_today();
  int done = 0;
  for (auto &r : pl.rings) if (r.minute * 60 <= sod) done++;
  uint32_t sig = (uint32_t)t.tm_yday * 100003u + done * 1009u + cfg_rev * 31u + (uint32_t)pl.reason;
  if (sig != tlSig) { tlSig = sig; rebuild_timeline(&t); }
}

void tick() {
  static uint32_t last = 0;
  uint32_t now = millis();

  // Progreso de pulsación larga de alarmas (cada vuelta)
  for (auto &a : abtn) {
    if (!a.pressed) continue;
    uint32_t el = now - a.start;
    if (el >= ALARM_HOLD_MS) {
      bell_alarm_start(a.id);
      alarm_btn_reset(a);
    } else {
      int rem = (ALARM_HOLD_MS - el + 999) / 1000;
      alarm_btn_color(a, heartbeat(el));
      if (a.lastRem != rem) {
        a.lastRem = rem;
        lv_label_set_text(lv_obj_get_child(a.btn, 0), alarm_label(a, rem).c_str());
      }
    }
  }

  update_alarm_icon();   // el icono sigue al relé (cada vuelta: los tramos pueden ser de 100 ms)

  if (now - last < 200) return;
  last = now;

  update_alarm_overlay();

  if (lv_screen_active() == scr) {
    if (main_dirty) {
      main_dirty = false;
      lv_obj_t *old = scr;
      scr = nullptr;
      build_main();
      load(scr, false);
      lv_obj_delete(old);
    }
    refresh_main();
  } else {
    // Volver a la pantalla principal tras 2 min de inactividad
    if (lv_display_get_inactive_time(nullptr) > 120000 && !alarmOverlay) {
      cfg_save();
      main_show();
    }
  }
}

}  // namespace ui

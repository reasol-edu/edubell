#include "ui.h"
#include "ui_common.h"
#include "bell.h"

namespace ui {

static void back_bells() { cfg_save(); page_bells(); }
static void back_alarms() { cfg_save(); page_alarms(); }
static void back_settings() { cfg_save(); page_settings(); }

// ================================================================= TIMBRES
static void page_bell_edit(uint8_t id);

static lv_obj_t *list_row(lv_obj_t *parent, const char *name, const char *right, uint32_t rightColor,
                          std::function<void()> fn) {
  lv_obj_t *c = card(parent);
  lv_obj_set_size(c, LV_PCT(100), 72);
  lv_obj_add_flag(c, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_bg_color(c, lv_color_hex(C_CARD2), LV_STATE_PRESSED);
  lv_obj_set_flex_flow(c, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(c, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_t *n = label(c, name, f24, C_TEXT);
  lv_obj_set_flex_grow(n, 1);
  lv_label_set_long_mode(n, LV_LABEL_LONG_DOT);
  label(c, right, f24, rightColor);
  label(c, LV_SYMBOL_RIGHT, f20, C_MUTED);
  click(c, fn);
  return c;
}

void page_bells() {
  lv_obj_t *content, *hr;
  lv_obj_t *scr = page(T("Tipos de timbre"), back_settings, &content, &hr);
  button(hr, (String(LV_SYMBOL_PLUS "  ") + T("Nuevo")).c_str(), 150, 46, C_ACCENT, []() {
    BellType b{next_id_bell(), String(T("Nuevo timbre")), 1500};
    cfg.bells.push_back(b);
    page_bell_edit(b.id);
  });
  if (cfg.bells.empty()) label(content, T("No hay tipos de timbre. Crea uno con «Nuevo»."), f20, C_MUTED);
  for (auto &b : cfg.bells) {
    uint8_t id = b.id;
    list_row(content, b.name.c_str(), fmt_dur(b.durMs).c_str(), C_WARN, [id]() { page_bell_edit(id); });
  }
  load(scr);
}

static void page_bell_edit(uint8_t id) {
  BellType *b = find_bell(id);
  if (!b) { page_bells(); return; }
  lv_obj_t *content, *hr;
  lv_obj_t *scr = page(T("Tipo de timbre"), back_bells, &content, &hr);
  button(hr, LV_SYMBOL_TRASH, 64, 46, C_DANGER, [id]() {
    if (bell_in_use(id)) { toast(T("No se puede eliminar: se usa en algún programa")); return; }
    confirm(T("Eliminar tipo de timbre"), T("¿Eliminar este tipo de timbre?"), [id]() {
      for (size_t i = 0; i < cfg.bells.size(); i++)
        if (cfg.bells[i].id == id) { cfg.bells.erase(cfg.bells.begin() + i); break; }
      back_bells();
    }, T("Eliminar"));
  });
  lv_obj_t *bn = field(content, T("Nombre"), b->name.c_str(), nullptr, 380);
  click(bn, [bn, id]() {
    BellType *b = find_bell(id);
    if (!b) return;
    pick_text(T("Nombre del timbre"), b->name, false, 40, [bn, id](String v) {
      BellType *b = find_bell(id);
      v.trim();
      if (!b || v.isEmpty()) return;
      b->name = v;
      set_button_text(bn, v.c_str());
    }, false);
  });
  lv_obj_t *bd = field(content, T("Duración"), fmt_dur(b->durMs).c_str(), nullptr, 200);
  click(bd, [bd, id]() {
    BellType *b = find_bell(id);
    if (!b) return;
    pick_duration(T("Duración del timbre"), b->durMs, 100, 60000, [bd, id](uint32_t ms) {
      BellType *b = find_bell(id);
      if (!b) return;
      b->durMs = ms;
      set_button_text(bd, fmt_dur(ms).c_str());
    });
  });
  button(content, (String(LV_SYMBOL_BELL "  ") + T("Probar este timbre")).c_str(), LV_PCT(100), 60, C_ACCENT, [id]() {
    BellType *b = find_bell(id);
    if (!b) return;
    if (bell_alarm_active()) { toast(T("Hay una alarma activa: no se puede probar ahora")); return; }
    bell_ring(b->durMs);
  });
  load(scr);
}

// ================================================================= ALARMAS
static void page_alarm_edit(uint8_t id);

void page_alarms() {
  lv_obj_t *content, *hr;
  lv_obj_t *scr = page(T("Alarmas"), back_settings, &content, &hr);
  button(hr, (String(LV_SYMBOL_PLUS "  ") + T("Nueva")).c_str(), 150, 46, C_ACCENT, []() {
    AlarmType a{next_id_alarm(), String(T("Nueva alarma")), {2000, 3500}};
    cfg.alarms.push_back(a);
    page_alarm_edit(a.id);
  });
  if (cfg.alarms.empty()) label(content, T("No hay alarmas. Crea una con «Nueva»."), f20, C_MUTED);
  for (auto &a : cfg.alarms) {
    uint8_t id = a.id;
    uint32_t total = 0;
    for (auto s : a.steps) total += s;
    String r = String(a.steps.size() / 2) + " " + T("timbres") + " · " + fmt_dur(total);
    list_row(content, a.name.c_str(), r.c_str(), C_DANGER, [id]() { page_alarm_edit(id); });
  }
  load(scr);
}

static void alarm_steps_rebuild(lv_obj_t *box, uint8_t id) {
  lv_obj_clean(box);
  AlarmType *a = find_alarm(id);
  if (!a) return;
  uint32_t total = 0;
  for (auto s : a->steps) total += s;
  if (total == 0) total = 1;

  // Vista previa proporcional del patrón
  lv_obj_t *bar = lv_obj_create(box);
  lv_obj_remove_style_all(bar);
  lv_obj_set_size(bar, LV_PCT(100), 34);
  lv_obj_set_flex_flow(bar, LV_FLEX_FLOW_ROW);
  lv_obj_remove_flag(bar, LV_OBJ_FLAG_SCROLLABLE);
  for (size_t i = 0; i < a->steps.size(); i++) {
    lv_obj_t *s = lv_obj_create(bar);
    lv_obj_remove_style_all(s);
    int w = (int)((uint64_t)a->steps[i] * 730 / total);
    lv_obj_set_size(s, w < 3 ? 3 : w, 34);
    lv_obj_set_style_bg_opa(s, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(s, lv_color_hex(i % 2 == 0 ? C_DANGER : C_CARD2), 0);
    lv_obj_set_style_border_width(s, 1, 0);
    lv_obj_set_style_border_color(s, lv_color_hex(C_BG), 0);
  }
  String note = String(T("Ciclo completo:")) + " " + fmt_dur(total) + " · " + T("se repite indefinidamente");
  label(box, note.c_str(), f16, C_MUTED);

  for (size_t i = 0; i < a->steps.size(); i++) {
    bool ring = i % 2 == 0;
    String t = String(ring ? T("Timbre") : T("Pausa")) + " " + String(i / 2 + 1);
    lv_obj_t *r = field(box, t.c_str(), fmt_dur(a->steps[i]).c_str(), nullptr, 160);
    lv_obj_set_style_bg_color(lv_obj_get_parent(r), lv_color_hex(ring ? 0x3A1F24 : C_CARD), 0);
    click(r, [box, id, i, ring]() {
      AlarmType *a = find_alarm(id);
      if (!a || i >= a->steps.size()) return;
      pick_duration(ring ? T("Duración del timbre") : T("Duración de la pausa"), a->steps[i], 100, 60000,
                    [box, id, i](uint32_t ms) {
                      AlarmType *a = find_alarm(id);
                      if (!a || i >= a->steps.size()) return;
                      a->steps[i] = ms;
                      alarm_steps_rebuild(box, id);
                    });
    });
  }
  lv_obj_t *br = row(box, 56);
  if (a->steps.size() + 2 <= (size_t)MAX_ALARM_STEPS)
    button(br, (String(LV_SYMBOL_PLUS "  ") + T("Añadir timbre + pausa")).c_str(), 320, 52, C_ACCENT, [box, id]() {
      AlarmType *a = find_alarm(id);
      if (!a) return;
      a->steps.push_back(2000);
      a->steps.push_back(2000);
      alarm_steps_rebuild(box, id);
    });
  if (a->steps.size() > 2)
    button(br, T("Quitar último par"), 240, 52, C_CARD2, [box, id]() {
      AlarmType *a = find_alarm(id);
      if (!a || a->steps.size() <= 2) return;
      a->steps.pop_back();
      a->steps.pop_back();
      alarm_steps_rebuild(box, id);
    });
}

static void test_button_refresh(lv_obj_t *btn) {
  bool on = bell_test_active();
  String t = on ? String(LV_SYMBOL_CLOSE "  ") + T("Detener prueba")
                : String(LV_SYMBOL_BELL "  ") + T("Probar esta alarma (un ciclo)");
  if (t == lv_label_get_text(lv_obj_get_child(btn, 0))) return;
  set_button_text(btn, t.c_str());
  lv_obj_set_style_bg_color(btn, lv_color_hex(on ? C_DANGER : C_ACCENT), 0);
}

static void page_alarm_edit(uint8_t id) {
  AlarmType *a = find_alarm(id);
  if (!a) { page_alarms(); return; }
  lv_obj_t *content, *hr;
  lv_obj_t *scr = page(T("Alarma"), back_alarms, &content, &hr);
  button(hr, LV_SYMBOL_TRASH, 64, 46, C_DANGER, [id]() {
    confirm(T("Eliminar alarma"), T("¿Eliminar esta alarma?"), [id]() {
      if (bell_alarm_active() == id) bell_alarm_stop();
      for (size_t i = 0; i < cfg.alarms.size(); i++)
        if (cfg.alarms[i].id == id) { cfg.alarms.erase(cfg.alarms.begin() + i); break; }
      main_invalidate();
      back_alarms();
    }, T("Eliminar"));
  });
  lv_obj_t *bn = field(content, T("Nombre"), a->name.c_str(), nullptr, 380);
  click(bn, [bn, id]() {
    AlarmType *a = find_alarm(id);
    if (!a) return;
    pick_text(T("Nombre de la alarma"), a->name, false, 40, [bn, id](String v) {
      AlarmType *a = find_alarm(id);
      v.trim();
      if (!a || v.isEmpty()) return;
      a->name = v;
      set_button_text(bn, v.c_str());
    }, false);
  });
  lv_obj_t *bt = button(content, "", LV_PCT(100), 60, C_ACCENT, nullptr);
  click(bt, [bt, id]() {
    AlarmType *a = find_alarm(id);
    if (bell_test_active()) bell_test_stop();
    else if (a && !bell_test_pattern(a->steps)) toast(T("Hay una alarma activa: no se puede probar ahora"));
    test_button_refresh(bt);
  });
  test_button_refresh(bt);
  lv_timer_t *tm = lv_timer_create([](lv_timer_t *t) { test_button_refresh((lv_obj_t *)lv_timer_get_user_data(t)); }, 200, bt);
  section(content, T("Patrón (timbre y pausa alternos)"));
  lv_obj_t *box = col(content);
  alarm_steps_rebuild(box, id);
  on(scr, LV_EVENT_DELETE, [tm](lv_event_t *) {
    lv_timer_delete(tm);
    bell_test_stop();  // al salir de la pantalla no queda ninguna prueba sonando
    main_invalidate();
  });
  load(scr);
}

}  // namespace ui

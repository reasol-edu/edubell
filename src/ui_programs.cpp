#include "ui.h"
#include "ui_common.h"
#include <algorithm>

namespace ui {

static void back_settings() { cfg_save(); page_settings(); }
static void back_programs() { cfg_save(); page_programs(); }
static void page_program_edit(uint8_t id, int day);

static int total_rings(const Program &p) {
  int n = 0;
  for (auto &d : p.day) n += d.size();
  return n;
}

// ================================================================= lista
void page_programs() {
  lv_obj_t *content, *hr;
  lv_obj_t *scr = page(T("Programas"), back_settings, &content, &hr);
  button(hr, (String(LV_SYMBOL_PLUS "  ") + T("Nuevo")).c_str(), 150, 46, C_ACCENT, []() {
    pick_text(T("Nombre del programa"), "", false, 40, [](String v) {
      v.trim();
      if (v.isEmpty()) return;
      Program p;
      p.id = next_id_program();
      p.name = v;
      cfg.programs.push_back(p);
      if (!cfg.activeProgram) cfg.activeProgram = p.id;
      page_program_edit(p.id, 0);
    }, false);
  });
  // Opción «ninguno»: no suena ningún timbre programado (las alarmas y el timbre manual siguen disponibles).
  {
    bool none = cfg.activeProgram == 0 || !find_program(cfg.activeProgram);
    lv_obj_t *c = card(content);
    lv_obj_set_size(c, LV_PCT(100), 84);
    if (none) {
      lv_obj_set_style_border_width(c, 2, 0);
      lv_obj_set_style_border_color(c, lv_color_hex(C_OK), 0);
    }
    lv_obj_set_flex_flow(c, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(c, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(c, 14, 0);
    lv_obj_t *col1 = lv_obj_create(c);
    lv_obj_remove_style_all(col1);
    lv_obj_set_height(col1, LV_SIZE_CONTENT);
    lv_obj_set_flex_grow(col1, 1);
    lv_obj_set_flex_flow(col1, LV_FLEX_FLOW_COLUMN);
    lv_obj_remove_flag(col1, LV_OBJ_FLAG_SCROLLABLE);
    label(col1, T("Ninguno"), f24, C_TEXT);
    label(col1, T("No suena ningún timbre programado"), f16, C_MUTED);
    if (none) {
      label(c, (String(LV_SYMBOL_OK " ") + T("En vigor")).c_str(), f20, C_OK);
    } else {
      button(c, T("Activar"), 130, 48, C_OK, []() {
        cfg.activeProgram = 0;
        cfg_save();
        toast(T("Ningún programa activo: no sonarán timbres programados"));
        page_programs();
      });
    }
  }
  if (cfg.programs.empty()) label(content, T("No hay programas. Crea uno con «Nuevo»."), f20, C_MUTED);
  for (auto &p : cfg.programs) {
    uint8_t id = p.id;
    bool active = cfg.activeProgram == id;
    lv_obj_t *c = card(content);
    lv_obj_set_size(c, LV_PCT(100), 84);
    lv_obj_add_flag(c, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_color(c, lv_color_hex(C_CARD2), LV_STATE_PRESSED);
    if (active) {
      lv_obj_set_style_border_width(c, 2, 0);
      lv_obj_set_style_border_color(c, lv_color_hex(C_OK), 0);
    }
    lv_obj_set_flex_flow(c, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(c, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(c, 14, 0);
    lv_obj_t *col1 = lv_obj_create(c);
    lv_obj_remove_style_all(col1);
    lv_obj_set_height(col1, LV_SIZE_CONTENT);
    lv_obj_set_flex_grow(col1, 1);
    lv_obj_set_flex_flow(col1, LV_FLEX_FLOW_COLUMN);
    lv_obj_remove_flag(col1, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(col1, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_t *n = label(col1, p.name.c_str(), f24, C_TEXT);
    lv_obj_set_width(n, LV_PCT(100));
    lv_label_set_long_mode(n, LV_LABEL_LONG_DOT);
    char b[64];
    snprintf(b, sizeof b, "%d %s", total_rings(p), T("timbres por semana"));
    label(col1, b, f16, C_MUTED);
    if (active) {
      label(c, (String(LV_SYMBOL_OK " ") + T("En vigor")).c_str(), f20, C_OK);
    } else {
      button(c, T("Activar"), 130, 48, C_OK, [id]() {
        cfg.activeProgram = id;
        cfg_save();
        Program *p = find_program(id);
        toast((String(T("Programa activado: ")) + (p ? p->name : String())).c_str());
        page_programs();
      });
    }
    label(c, LV_SYMBOL_RIGHT, f20, C_MUTED);
    click(c, [id]() { page_program_edit(id, 0); });
  }
  load(scr);
}

// ================================================================= editor
struct Ctx {
  uint8_t pid;
  int day;
  lv_obj_t *tabs[7];
  lv_obj_t *list;
};

static void refresh_tabs(Ctx *c) {
  Program *p = find_program(c->pid);
  if (!p) return;
  for (int d = 0; d < 7; d++) {
    char b[24];
    snprintf(b, sizeof b, "%s\n%d", day_name(d, true), (int)p->day[d].size());
    lv_label_set_text(lv_obj_get_child(c->tabs[d], 0), b);
    lv_obj_set_style_bg_color(c->tabs[d], lv_color_hex(d == c->day ? C_ACCENT : C_CARD2), 0);
  }
}

static void rebuild_list(Ctx *c);

static bool minute_taken(const std::vector<Ring> &v, int minute, int except = -1) {
  for (size_t i = 0; i < v.size(); i++)
    if ((int)i != except && v[i].minute == minute) return true;
  return false;
}

static void add_ring(Ctx *c) {
  Program *p = find_program(c->pid);
  if (!p) return;
  if (cfg.bells.empty()) { toast(T("Crea primero un tipo de timbre")); return; }
  auto &v = p->day[c->day];
  int prop = 8 * 60;
  uint8_t type = cfg.bells[0].id;
  if (!v.empty()) {
    int last = v.back().minute;
    int iv = v.size() >= 2 ? last - v[v.size() - 2].minute : 60;
    if (iv <= 0) iv = 60;
    prop = std::min(last + iv, 1439);
    type = v.back().type;
  }
  pick_time(T("Hora del timbre"), prop, [c, type](int m) {
    Program *p = find_program(c->pid);
    if (!p) return;
    auto &v = p->day[c->day];
    if (minute_taken(v, m)) { toast(T("Ya hay un timbre a esa hora")); return; }
    v.push_back({(uint16_t)m, type});
    sort_rings(*p);
    refresh_tabs(c);
    rebuild_list(c);
  });
}

static void rebuild_list(Ctx *c) {
  lv_obj_clean(c->list);
  Program *p = find_program(c->pid);
  if (!p) return;
  auto &v = p->day[c->day];
  if (v.empty()) {
    lv_obj_t *l = label(c->list, T("Sin timbres este día.\nPulsa «Añadir timbre» para empezar."), f20, C_MUTED);
    lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_width(l, LV_PCT(100));
    lv_obj_set_style_pad_top(l, 40, 0);
    return;
  }
  String opts;
  for (size_t i = 0; i < cfg.bells.size(); i++) {
    opts += cfg.bells[i].name;
    if (i + 1 < cfg.bells.size()) opts += "\n";
  }
  for (size_t i = 0; i < v.size(); i++) {
    lv_obj_t *r = card(c->list);
    lv_obj_set_size(r, LV_PCT(100), 68);
    lv_obj_set_style_pad_all(r, 8, 0);
    lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(r, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(r, 12, 0);
    lv_obj_t *tb = button(r, fmt_hm(v[i].minute).c_str(), 150, 52, C_CARD2, nullptr);
    lv_obj_set_style_text_font(lv_obj_get_child(tb, 0), f32, 0);
    lv_obj_set_style_bg_color(tb, lv_color_hex(0x2B4260), 0);
    click(tb, [c, i]() {
      Program *p = find_program(c->pid);
      if (!p || i >= p->day[c->day].size()) return;
      pick_time(T("Hora del timbre"), p->day[c->day][i].minute, [c, i](int m) {
        Program *p = find_program(c->pid);
        if (!p || i >= p->day[c->day].size()) return;
        if (minute_taken(p->day[c->day], m, i)) { toast(T("Ya hay un timbre a esa hora")); return; }
        p->day[c->day][i].minute = m;
        sort_rings(*p);
        rebuild_list(c);
      });
    });
    int sel = 0;
    for (size_t k = 0; k < cfg.bells.size(); k++) if (cfg.bells[k].id == v[i].type) sel = k;
    lv_obj_t *dd = lv_dropdown_create(r);
    lv_dropdown_set_options(dd, opts.c_str());
    lv_dropdown_set_selected(dd, sel);
    lv_obj_set_height(dd, 52);
    lv_obj_set_flex_grow(dd, 1);
    lv_obj_set_style_bg_color(dd, lv_color_hex(C_CARD2), 0);
    lv_obj_set_style_border_width(dd, 0, 0);
    on(dd, LV_EVENT_VALUE_CHANGED, [c, i, dd](lv_event_t *) {
      Program *p = find_program(c->pid);
      uint16_t s = lv_dropdown_get_selected(dd);
      if (!p || i >= p->day[c->day].size() || s >= cfg.bells.size()) return;
      p->day[c->day][i].type = cfg.bells[s].id;
    });
    button(r, LV_SYMBOL_TRASH, 64, 52, C_DANGER, [c, i]() {
      Program *p = find_program(c->pid);
      if (!p || i >= p->day[c->day].size()) return;
      p->day[c->day].erase(p->day[c->day].begin() + i);
      refresh_tabs(c);
      rebuild_list(c);
    });
  }
}

static void copy_day_dialog(Ctx *c) {
  lv_obj_t *m = modal_open(640, 400, T("Copiar este día a…"));
  lv_obj_t *wrap = lv_obj_create(m);
  lv_obj_remove_style_all(wrap);
  lv_obj_set_size(wrap, LV_PCT(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(wrap, LV_FLEX_FLOW_ROW_WRAP);
  lv_obj_set_style_pad_row(wrap, 8, 0);
  lv_obj_remove_flag(wrap, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_t **cb = new lv_obj_t *[7]();
  on(m, LV_EVENT_DELETE, [cb](lv_event_t *) { delete[] cb; });
  for (int d = 0; d < 7; d++) {
    if (d == c->day) continue;
    cb[d] = lv_checkbox_create(wrap);
    lv_checkbox_set_text(cb[d], day_name(d, false));
    lv_obj_set_width(cb[d], 280);
    lv_obj_set_style_text_font(cb[d], f24, 0);
  }
  lv_obj_t *qr = row(m, 52);
  button(qr, T("Lunes a viernes"), 220, 48, C_CARD2, [cb, c]() {
    for (int d = 0; d < 7; d++) if (cb[d]) { if (d < 5) lv_obj_add_state(cb[d], LV_STATE_CHECKED); else lv_obj_remove_state(cb[d], LV_STATE_CHECKED); }
  });
  button(qr, T("Todos"), 140, 48, C_CARD2, [cb]() {
    for (int d = 0; d < 7; d++) if (cb[d]) lv_obj_add_state(cb[d], LV_STATE_CHECKED);
  });
  lv_obj_t *sp = lv_obj_create(m);
  lv_obj_remove_style_all(sp);
  lv_obj_set_flex_grow(sp, 1);
  lv_obj_set_width(sp, 1);
  lv_obj_t *r = row(m, 56);
  lv_obj_set_flex_align(r, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  button(r, T("Cancelar"), 150, 52, C_CARD2, []() { modal_close(); });
  button(r, T("Copiar"), 150, 52, C_ACCENT, [cb, c]() {
    Program *p = find_program(c->pid);
    int n = 0;
    if (p) {
      for (int d = 0; d < 7; d++)
        if (cb[d] && lv_obj_has_state(cb[d], LV_STATE_CHECKED)) { p->day[d] = p->day[c->day]; n++; }
    }
    modal_close();
    if (n) {
      refresh_tabs(c);
      char b[48];
      snprintf(b, sizeof b, T("Copiado a %d días"), n);
      toast(b);
    }
  });
}

static void page_program_edit(uint8_t id, int day) {
  Program *p = find_program(id);
  if (!p) { page_programs(); return; }
  lv_obj_t *content, *hr;
  lv_obj_t *scr = page(p->name.c_str(), back_programs, &content, &hr);
  Ctx *c = new Ctx();
  c->pid = id;
  c->day = day;
  on(scr, LV_EVENT_DELETE, [c](lv_event_t *) { delete c; });

  if (cfg.activeProgram != id)
    button(hr, T("Activar"), 130, 46, C_OK, [id]() {
      cfg.activeProgram = id;
      cfg_save();
      toast(T("Programa activado"));
      page_program_edit(id, 0);
    });
  button(hr, LV_SYMBOL_EDIT, 64, 46, C_CARD2, [id]() {
    Program *p = find_program(id);
    if (!p) return;
    pick_text(T("Nombre del programa"), p->name, false, 40, [id](String v) {
      Program *p = find_program(id);
      v.trim();
      if (!p || v.isEmpty()) return;
      p->name = v;
      cfg_save();
      page_program_edit(id, 0);
    }, false);
  });
  button(hr, LV_SYMBOL_TRASH, 64, 46, C_DANGER, [id]() {
    confirm(T("Eliminar programa"), cfg.activeProgram == id ? T("Este programa está en vigor. Si lo eliminas no sonará ningún timbre hasta activar otro.") : T("¿Eliminar este programa y todos sus timbres?"),
            [id]() {
              for (size_t i = 0; i < cfg.programs.size(); i++)
                if (cfg.programs[i].id == id) { cfg.programs.erase(cfg.programs.begin() + i); break; }
              if (cfg.activeProgram == id) cfg.activeProgram = 0;
              back_programs();
            }, T("Eliminar"));
  });

  lv_obj_set_style_pad_all(content, 10, 0);
  lv_obj_remove_flag(content, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_pad_row(content, 8, 0);

  // Pestañas de días
  lv_obj_t *tabs = lv_obj_create(content);
  lv_obj_remove_style_all(tabs);
  lv_obj_set_size(tabs, LV_PCT(100), 64);
  lv_obj_set_flex_flow(tabs, LV_FLEX_FLOW_ROW);
  lv_obj_set_style_pad_column(tabs, 6, 0);
  lv_obj_remove_flag(tabs, LV_OBJ_FLAG_SCROLLABLE);
  for (int d = 0; d < 7; d++) {
    lv_obj_t *b = button(tabs, "", 0, 64, C_CARD2, [c, d]() {
      c->day = d;
      refresh_tabs(c);
      rebuild_list(c);
    });
    lv_obj_set_flex_grow(b, 1);
    c->tabs[d] = b;
  }

  // Lista de timbres del día
  c->list = lv_obj_create(content);
  lv_obj_remove_style_all(c->list);
  lv_obj_set_width(c->list, LV_PCT(100));
  lv_obj_set_flex_grow(c->list, 1);
  lv_obj_set_flex_flow(c->list, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(c->list, 8, 0);
  lv_obj_add_flag(c->list, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_scroll_dir(c->list, LV_DIR_VER);

  // Barra inferior
  lv_obj_t *ft = row(content, 60);
  lv_obj_set_style_pad_column(ft, 10, 0);
  lv_obj_t *add = button(ft, (String(LV_SYMBOL_PLUS "  ") + T("Añadir timbre")).c_str(), 0, 56, C_ACCENT, [c]() { add_ring(c); });
  lv_obj_set_flex_grow(add, 2);
  lv_obj_t *cp = button(ft, T("Copiar día a…"), 0, 56, C_CARD2, [c]() { copy_day_dialog(c); });
  lv_obj_set_flex_grow(cp, 1);
  lv_obj_t *cl = button(ft, T("Vaciar día"), 0, 56, C_CARD2, [c]() {
    Program *p = find_program(c->pid);
    if (!p || p->day[c->day].empty()) return;
    confirm(T("Vaciar día"), T("¿Eliminar todos los timbres de este día?"), [c]() {
      Program *p = find_program(c->pid);
      if (!p) return;
      p->day[c->day].clear();
      refresh_tabs(c);
      rebuild_list(c);
    }, T("Vaciar"));
  });
  lv_obj_set_flex_grow(cl, 1);

  refresh_tabs(c);
  rebuild_list(c);
  load(scr);
}

}  // namespace ui

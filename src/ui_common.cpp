#include "ui_common.h"
#include "ip_logic.h"

extern const uint8_t font_ui_ttf[];
extern const size_t font_ui_ttf_len;

namespace ui {

const lv_font_t *f16, *f20, *f24, *f32, *f48, *f128;

static const lv_font_t *mkfont(int sz, const lv_font_t *fb) {
  lv_font_t *f = lv_tiny_ttf_create_data(font_ui_ttf, font_ui_ttf_len, sz);
  if (f) f->fallback = fb;
  return f ? f : fb;
}

void init() {
  f16 = mkfont(16, &lv_font_montserrat_16);
  f20 = mkfont(20, &lv_font_montserrat_20);
  f24 = mkfont(24, &lv_font_montserrat_28);
  f32 = mkfont(32, &lv_font_montserrat_28);
  f48 = mkfont(48, &lv_font_montserrat_28);
  f128 = mkfont(128, &lv_font_montserrat_28);
  lv_theme_t *th = lv_theme_default_init(lv_display_get_default(), lv_color_hex(C_ACCENT), lv_color_hex(C_OK), true, f20);
  lv_display_set_theme(lv_display_get_default(), th);
}

// ---------------------------------------------------------------- eventos
struct Fn { std::function<void(lv_event_t *)> f; };
static void tramp(lv_event_t *e) {
  Fn *p = (Fn *)lv_event_get_user_data(e);
  if (!p || !p->f) return;
  auto f = p->f;  // copia: el handler puede borrar el objeto (y con él este Fn)
  f(e);
}
static void tramp_free(lv_event_t *e) { delete (Fn *)lv_event_get_user_data(e); }

void on(lv_obj_t *o, lv_event_code_t code, std::function<void(lv_event_t *)> fn) {
  Fn *p = new Fn{fn};
  lv_obj_add_event_cb(o, tramp, code, p);
  lv_obj_add_event_cb(o, tramp_free, LV_EVENT_DELETE, p);
}

// ---------------------------------------------------------------- widgets
lv_obj_t *label(lv_obj_t *parent, const char *text, const lv_font_t *font, uint32_t color) {
  lv_obj_t *l = lv_label_create(parent);
  lv_label_set_text(l, text);
  lv_obj_set_style_text_font(l, font ? font : f20, 0);
  lv_obj_set_style_text_color(l, lv_color_hex(color), 0);
  return l;
}

lv_obj_t *button(lv_obj_t *parent, const char *text, int w, int h, uint32_t color, std::function<void()> fn) {
  lv_obj_t *b = lv_button_create(parent);
  lv_obj_set_size(b, w, h);
  lv_obj_set_style_bg_color(b, lv_color_hex(color), 0);
  lv_obj_set_style_radius(b, 12, 0);
  lv_obj_set_style_shadow_width(b, 0, 0);
  lv_obj_set_style_bg_opa(b, LV_OPA_COVER, 0);
  lv_obj_t *l = label(b, text, f20, C_TEXT);
  lv_obj_set_style_text_align(l, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_center(l);
  if (fn) click(b, fn);
  return b;
}

void set_button_text(lv_obj_t *btn, const char *text) {
  lv_obj_t *l = lv_obj_get_child(btn, 0);
  if (l) lv_label_set_text(l, text);
}

lv_obj_t *row(lv_obj_t *parent, int h) {
  lv_obj_t *r = lv_obj_create(parent);
  lv_obj_remove_style_all(r);
  lv_obj_set_size(r, LV_PCT(100), h);
  lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(r, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(r, 12, 0);
  lv_obj_remove_flag(r, LV_OBJ_FLAG_SCROLLABLE);
  return r;
}

lv_obj_t *col(lv_obj_t *parent) {
  lv_obj_t *r = lv_obj_create(parent);
  lv_obj_remove_style_all(r);
  lv_obj_set_size(r, LV_PCT(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(r, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(r, 10, 0);
  lv_obj_remove_flag(r, LV_OBJ_FLAG_SCROLLABLE);
  return r;
}

lv_obj_t *card(lv_obj_t *parent) {
  lv_obj_t *c = lv_obj_create(parent);
  lv_obj_set_style_bg_color(c, lv_color_hex(C_CARD), 0);
  lv_obj_set_style_bg_opa(c, LV_OPA_COVER, 0);
  lv_obj_set_style_border_width(c, 0, 0);
  lv_obj_set_style_radius(c, 16, 0);
  lv_obj_set_style_pad_all(c, 16, 0);
  lv_obj_set_style_shadow_width(c, 0, 0);
  lv_obj_remove_flag(c, LV_OBJ_FLAG_SCROLLABLE);
  return c;
}

lv_obj_t *field(lv_obj_t *parent, const char *title, const char *value, std::function<void()> fn, int btnW) {
  lv_obj_t *c = card(parent);
  lv_obj_set_size(c, LV_PCT(100), 76);
  lv_obj_set_flex_flow(c, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(c, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_t *t = label(c, title, f20, C_TEXT);
  lv_obj_set_flex_grow(t, 1);
  lv_obj_t *b = button(c, value, btnW, 48, C_CARD2, fn);
  lv_label_set_long_mode(lv_obj_get_child(b, 0), LV_LABEL_LONG_DOT);
  lv_obj_set_width(lv_obj_get_child(b, 0), btnW - 24);
  return b;
}

lv_obj_t *toggle(lv_obj_t *parent, const char *title, bool on, std::function<void(bool)> fn) {
  lv_obj_t *c = card(parent);
  lv_obj_set_size(c, LV_PCT(100), 76);
  lv_obj_set_flex_flow(c, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(c, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_t *t = label(c, title, f20, C_TEXT);
  lv_obj_set_flex_grow(t, 1);
  lv_obj_t *sw = lv_switch_create(c);
  lv_obj_set_size(sw, 76, 40);
  if (on) lv_obj_add_state(sw, LV_STATE_CHECKED);
  lv_obj_set_style_bg_color(sw, lv_color_hex(C_OK), LV_PART_INDICATOR | LV_STATE_CHECKED);
  ui::on(sw, LV_EVENT_VALUE_CHANGED, [sw, fn](lv_event_t *) { if (fn) fn(lv_obj_has_state(sw, LV_STATE_CHECKED)); });
  return sw;
}

lv_obj_t *dropdown_field(lv_obj_t *parent, const char *title, const String &options, int sel,
                         std::function<void(int)> fn, int w) {
  lv_obj_t *c = card(parent);
  lv_obj_set_size(c, LV_PCT(100), 76);
  lv_obj_set_flex_flow(c, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(c, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_t *t = label(c, title, f20, C_TEXT);
  lv_obj_set_flex_grow(t, 1);
  lv_obj_t *dd = lv_dropdown_create(c);
  lv_dropdown_set_options(dd, options.c_str());
  lv_dropdown_set_selected(dd, sel);
  lv_obj_set_size(dd, w, 48);
  lv_obj_set_style_bg_color(dd, lv_color_hex(C_CARD2), 0);
  lv_obj_set_style_border_width(dd, 0, 0);
  ui::on(dd, LV_EVENT_VALUE_CHANGED, [dd, fn](lv_event_t *) { fn(lv_dropdown_get_selected(dd)); });
  return dd;
}

lv_obj_t *section(lv_obj_t *parent, const char *title) {
  lv_obj_t *l = label(parent, title, f20, C_MUTED);
  lv_obj_set_style_pad_top(l, 8, 0);
  return l;
}

// ---------------------------------------------------------------- pantallas
lv_obj_t *page(const char *title, std::function<void()> onBack, lv_obj_t **content, lv_obj_t **headerRight) {
  lv_obj_t *scr = lv_obj_create(nullptr);
  lv_obj_set_style_bg_color(scr, lv_color_hex(C_BG), 0);
  lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
  lv_obj_remove_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

  lv_obj_t *hdr = lv_obj_create(scr);
  lv_obj_remove_style_all(hdr);
  lv_obj_set_size(hdr, LV_PCT(100), 64);
  lv_obj_set_style_bg_color(hdr, lv_color_hex(C_CARD), 0);
  lv_obj_set_style_bg_opa(hdr, LV_OPA_COVER, 0);
  lv_obj_set_style_pad_hor(hdr, 12, 0);
  lv_obj_set_flex_flow(hdr, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(hdr, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(hdr, 14, 0);
  lv_obj_remove_flag(hdr, LV_OBJ_FLAG_SCROLLABLE);
  button(hdr, LV_SYMBOL_LEFT "  " , 80, 46, C_CARD2, onBack);
  lv_obj_t *t = label(hdr, title, f32, C_TEXT);
  lv_obj_set_flex_grow(t, 1);
  lv_label_set_long_mode(t, LV_LABEL_LONG_DOT);
  if (headerRight) {
    lv_obj_t *r = lv_obj_create(hdr);
    lv_obj_remove_style_all(r);
    lv_obj_set_size(r, LV_SIZE_CONTENT, 52);
    lv_obj_set_flex_flow(r, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(r, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(r, 10, 0);
    lv_obj_remove_flag(r, LV_OBJ_FLAG_SCROLLABLE);
    *headerRight = r;
  }

  lv_obj_t *c = lv_obj_create(scr);
  lv_obj_remove_style_all(c);
  lv_obj_set_pos(c, 0, 64);
  lv_obj_set_size(c, LV_PCT(100), 480 - 64);
  lv_obj_set_flex_flow(c, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_all(c, 16, 0);
  lv_obj_set_style_pad_row(c, 12, 0);
  lv_obj_add_flag(c, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_scroll_dir(c, LV_DIR_VER);
  *content = c;
  return scr;
}

static lv_obj_t *g_main = nullptr;
void set_main_screen(lv_obj_t *s) { g_main = s; }

void load(lv_obj_t *scr, bool deleteOld) {
  lv_obj_t *old = lv_screen_active();
  lv_screen_load(scr);
  if (deleteOld && old && old != scr && old != g_main) lv_obj_delete_async(old);
}

// ---------------------------------------------------------------- modal
static lv_obj_t *g_overlay = nullptr;

void modal_close() {
  if (g_overlay) {
    lv_obj_delete_async(g_overlay);
    g_overlay = nullptr;
  }
}

lv_obj_t *modal_open(int w, int h, const char *title) {
  modal_close();
  g_overlay = lv_obj_create(lv_layer_top());
  lv_obj_remove_style_all(g_overlay);
  lv_obj_set_size(g_overlay, LV_PCT(100), LV_PCT(100));
  lv_obj_set_style_bg_color(g_overlay, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(g_overlay, LV_OPA_60, 0);
  lv_obj_add_flag(g_overlay, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_t *p = card(g_overlay);
  lv_obj_set_size(p, w, h);
  lv_obj_center(p);
  lv_obj_set_style_bg_color(p, lv_color_hex(C_CARD), 0);
  lv_obj_set_flex_flow(p, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(p, 12, 0);
  if (title) label(p, title, f24, C_TEXT);
  return p;
}

static lv_obj_t *buttons_row(lv_obj_t *p, const char *okText, std::function<void()> ok, bool okEnabled = true) {
  lv_obj_t *r = row(p, 56);
  lv_obj_set_flex_align(r, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  button(r, T("Cancelar"), 150, 52, C_CARD2, []() { modal_close(); });
  button(r, okText, 150, 52, C_ACCENT, ok);
  return r;
}

void toast(const char *msg) {
  lv_obj_t *t = lv_obj_create(lv_layer_top());
  lv_obj_set_size(t, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
  lv_obj_set_style_max_width(t, 700, 0);
  lv_obj_set_style_bg_color(t, lv_color_hex(0x000000), 0);
  lv_obj_set_style_bg_opa(t, LV_OPA_80, 0);
  lv_obj_set_style_border_color(t, lv_color_hex(C_MUTED), 0);
  lv_obj_set_style_border_width(t, 1, 0);
  lv_obj_set_style_radius(t, 22, 0);
  lv_obj_set_style_pad_hor(t, 24, 0);
  lv_obj_set_style_pad_ver(t, 12, 0);
  lv_obj_remove_flag(t, (lv_obj_flag_t)(LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE));
  label(t, msg, f20, C_TEXT);
  lv_obj_align(t, LV_ALIGN_BOTTOM_MID, 0, -24);
  lv_obj_delete_delayed(t, 2500);
}

void confirm(const char *title, const char *msg, std::function<void()> yes, const char *yesLabel, bool danger) {
  lv_obj_t *p = modal_open(560, 260, title);
  lv_obj_t *m = label(p, msg, f20, C_MUTED);
  lv_obj_set_width(m, LV_PCT(100));
  lv_obj_set_flex_grow(m, 1);
  lv_obj_t *r = row(p, 56);
  lv_obj_set_flex_align(r, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  button(r, T("Cancelar"), 150, 52, C_CARD2, []() { modal_close(); });
  button(r, yesLabel ? yesLabel : T("Aceptar"), 170, 52, danger ? C_DANGER : C_ACCENT, [yes]() {
    modal_close();
    yes();
  });
}

// ---------------------------------------------------------------- rollers
static lv_obj_t *mk_roller(lv_obj_t *parent, const String &opts, int sel, int w, bool infinite = true) {
  lv_obj_t *r = lv_roller_create(parent);
  lv_roller_set_options(r, opts.c_str(), infinite ? LV_ROLLER_MODE_INFINITE : LV_ROLLER_MODE_NORMAL);
  lv_roller_set_visible_row_count(r, 5);
  lv_roller_set_selected(r, sel, LV_ANIM_OFF);
  lv_obj_set_width(r, w);
  lv_obj_set_style_text_font(r, f32, 0);
  lv_obj_set_style_bg_color(r, lv_color_hex(C_CARD2), 0);
  lv_obj_set_style_border_width(r, 0, 0);
  lv_obj_set_style_bg_color(r, lv_color_hex(C_ACCENT), LV_PART_SELECTED);
  lv_obj_set_style_text_color(r, lv_color_hex(C_MUTED), 0);
  lv_obj_set_style_text_color(r, lv_color_hex(C_TEXT), LV_PART_SELECTED);
  return r;
}

static String numopts(int from, int to) {
  String s;
  for (int i = from; i <= to; i++) {
    char b[8];
    snprintf(b, sizeof b, "%02d", i);
    s += b;
    if (i < to) s += "\n";
  }
  return s;
}

static int days_in_month(int m, int y = 2024) {
  static const int d[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) return 29;
  return d[(m - 1) % 12];
}

void pick_time(const char *title, int minute, std::function<void(int)> cb) {
  lv_obj_t *p = modal_open(460, 420, title);
  lv_obj_t *r = row(p, LV_SIZE_CONTENT);
  lv_obj_set_flex_align(r, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_t *rh = mk_roller(r, numopts(0, 23), minute / 60, 120);
  label(r, ":", f48, C_TEXT);
  lv_obj_t *rm = mk_roller(r, numopts(0, 59), minute % 60, 120);
  lv_obj_set_flex_grow(r, 1);
  buttons_row(p, T("Aceptar"), [=]() {
    int v = lv_roller_get_selected(rh) * 60 + lv_roller_get_selected(rm);
    modal_close();
    cb(v);
  });
}

void pick_date(const char *title, int d, int m, std::function<void(int, int)> cb) {
  lv_obj_t *p = modal_open(520, 420, title);
  lv_obj_t *r = row(p, LV_SIZE_CONTENT);
  lv_obj_set_flex_align(r, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_t *rd = mk_roller(r, numopts(1, 31), d - 1, 110);
  String mo;
  for (int i = 1; i <= 12; i++) { mo += month_name(i); if (i < 12) mo += "\n"; }
  lv_obj_t *rm = mk_roller(r, mo, m - 1, 240);
  lv_obj_set_flex_grow(r, 1);
  buttons_row(p, T("Aceptar"), [=]() {
    int mm = lv_roller_get_selected(rm) + 1;
    int dd = lv_roller_get_selected(rd) + 1;
    if (dd > days_in_month(mm)) dd = days_in_month(mm);
    modal_close();
    cb(dd, mm);
  });
}

void pick_datetime(const char *title, const struct tm &init, std::function<void(const struct tm &)> cb) {
  lv_obj_t *p = modal_open(760, 440, title);
  lv_obj_t *r = row(p, LV_SIZE_CONTENT);
  lv_obj_set_flex_align(r, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(r, 8, 0);
  lv_obj_t *rd = mk_roller(r, numopts(1, 31), init.tm_mday - 1, 90);
  String mo;
  for (int i = 1; i <= 12; i++) { mo += month_name(i); if (i < 12) mo += "\n"; }
  lv_obj_t *rm = mk_roller(r, mo, init.tm_mon, 190);
  String yo;
  for (int y = 2024; y <= 2050; y++) { yo += String(y); if (y < 2050) yo += "\n"; }
  int y0 = init.tm_year + 1900;
  lv_obj_t *ry = mk_roller(r, yo, constrain(y0 - 2024, 0, 26), 130, false);
  lv_obj_t *sp = lv_obj_create(r);
  lv_obj_remove_style_all(sp);
  lv_obj_set_size(sp, 18, 1);
  lv_obj_t *rh = mk_roller(r, numopts(0, 23), init.tm_hour, 90);
  label(r, ":", f32, C_TEXT);
  lv_obj_t *rmi = mk_roller(r, numopts(0, 59), init.tm_min, 90);
  lv_obj_set_flex_grow(r, 1);
  buttons_row(p, T("Aplicar"), [=]() {
    struct tm t = {};
    t.tm_year = lv_roller_get_selected(ry) + 2024 - 1900;
    t.tm_mon = lv_roller_get_selected(rm);
    t.tm_mday = lv_roller_get_selected(rd) + 1;
    int dim = days_in_month(t.tm_mon + 1, t.tm_year + 1900);
    if (t.tm_mday > dim) t.tm_mday = dim;
    t.tm_hour = lv_roller_get_selected(rh);
    t.tm_min = lv_roller_get_selected(rmi);
    modal_close();
    cb(t);
  });
}

// ---------------------------------------------------------------- duración
void pick_duration(const char *title, uint32_t ms, uint32_t mn, uint32_t mx, std::function<void(uint32_t)> cb) {
  lv_obj_t *p = modal_open(620, 380, title);
  uint32_t *val = new uint32_t(ms);
  lv_obj_t *lbl = label(p, fmt_dur(ms).c_str(), f128 ? f48 : f48, C_TEXT);
  lv_obj_set_width(lbl, LV_PCT(100));
  lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
  on(p, LV_EVENT_DELETE, [val](lv_event_t *) { delete val; });
  auto step = [=](int delta) {
    int64_t v = (int64_t)*val + delta;
    if (v < (int64_t)mn) v = mn;
    if (v > (int64_t)mx) v = mx;
    *val = v;
    lv_label_set_text(lbl, fmt_dur(*val).c_str());
  };
  lv_obj_t *r = row(p, 64);
  lv_obj_set_flex_align(r, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  struct S { const char *t; int d; };
  S steps[] = {{"-1 s", -1000}, {"-0,1", -100}, {"+0,1", 100}, {"+1 s", 1000}};
  for (auto &s : steps) {
    String txt = s.t;
    if (cfg.lang == LANG_EN) txt.replace(',', '.');
    lv_obj_t *b = button(r, txt.c_str(), 120, 60, C_CARD2, nullptr);
    int d = s.d;
    on(b, LV_EVENT_CLICKED, [=](lv_event_t *) { step(d); });
    on(b, LV_EVENT_LONG_PRESSED_REPEAT, [=](lv_event_t *) { step(d); });
  }
  lv_obj_t *sp = lv_obj_create(p);
  lv_obj_remove_style_all(sp);
  lv_obj_set_flex_grow(sp, 1);
  lv_obj_set_width(sp, 1);
  buttons_row(p, T("Aceptar"), [=]() {
    uint32_t v = *val;
    modal_close();
    cb(v);
  });
}

// ---------------------------------------------------------------- texto
static const char *kb_lower[] = {
  "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", LV_SYMBOL_BACKSPACE, "\n",
  "q", "w", "e", "r", "t", "y", "u", "i", "o", "p", "\n",
  "a", "s", "d", "f", "g", "h", "j", "k", "l", "ñ", "\n",
  "ABC", "z", "x", "c", "v", "b", "n", "m", ",", ".", "\n",
  "1#", "á", "é", "í", "ó", "ú", "ü", " ", "-", LV_SYMBOL_OK, ""};
static const char *kb_upper[] = {
  "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", LV_SYMBOL_BACKSPACE, "\n",
  "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P", "\n",
  "A", "S", "D", "F", "G", "H", "J", "K", "L", "Ñ", "\n",
  "abc", "Z", "X", "C", "V", "B", "N", "M", ",", ".", "\n",
  "1#", "Á", "É", "Í", "Ó", "Ú", "Ü", " ", "-", LV_SYMBOL_OK, ""};
#define KF (LV_BUTTONMATRIX_CTRL_NO_REPEAT | LV_BUTTONMATRIX_CTRL_CLICK_TRIG | LV_BUTTONMATRIX_CTRL_CHECKED)
static const uint32_t kb_ctrl_raw[] = {
  4, 4, 4, 4, 4, 4, 4, 4, 4, 4, (KF | 6),
  4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
  4, 4, 4, 4, 4, 4, 4, 4, 4, 4,
  (KF | 6), 4, 4, 4, 4, 4, 4, 4, 4, 4,
  (KF | 6), 4, 4, 4, 4, 4, 4, 12, 4, (KF | 6)};
static const lv_buttonmatrix_ctrl_t *kb_ctrl = (const lv_buttonmatrix_ctrl_t *)kb_ctrl_raw;
static const char *kb_ip[] = {"1", "2", "3", "\n", "4", "5", "6", "\n", "7", "8", "9", "\n", ".", "0", LV_SYMBOL_BACKSPACE, ""};
static const uint32_t kb_ip_ctrl_raw[] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, (LV_BUTTONMATRIX_CTRL_CHECKED | 1)};

static void text_dialog(const char *title, const String &init, bool password, int maxlen,
                        std::function<void(String)> cb, bool allowEmpty, bool ip) {
  modal_close();
  g_overlay = lv_obj_create(lv_layer_top());
  lv_obj_remove_style_all(g_overlay);
  lv_obj_set_size(g_overlay, LV_PCT(100), LV_PCT(100));
  lv_obj_set_style_bg_color(g_overlay, lv_color_hex(C_BG), 0);
  lv_obj_set_style_bg_opa(g_overlay, LV_OPA_COVER, 0);
  lv_obj_add_flag(g_overlay, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(g_overlay, LV_OBJ_FLAG_SCROLLABLE);

  label(g_overlay, title, f24, C_MUTED);
  lv_obj_set_pos(lv_obj_get_child(g_overlay, 0), 20, 14);

  lv_obj_t *ta = lv_textarea_create(g_overlay);
  lv_obj_set_pos(ta, 20, 56);
  lv_obj_set_size(ta, 520, 64);
  lv_textarea_set_one_line(ta, true);
  lv_textarea_set_max_length(ta, maxlen);
  lv_textarea_set_password_mode(ta, password);
  lv_textarea_set_text(ta, init.c_str());
  lv_obj_set_style_text_font(ta, f32, 0);

  lv_obj_t *show = nullptr;
  auto accept = [=]() {
    String v = lv_textarea_get_text(ta);
    if (v.isEmpty() && !allowEmpty) return;
    uint32_t parsed;
    if (ip && !ip_parse(v.c_str(), parsed)) { toast(T("Dirección no válida: escribe cuatro números del 0 al 255 separados por puntos")); return; }
    modal_close();
    cb(v);
  };
  button(g_overlay, T("Cancelar"), 140, 64, C_CARD2, []() { modal_close(); });
  lv_obj_t *bc = lv_obj_get_child(g_overlay, -1);
  lv_obj_set_pos(bc, 552, 56);
  button(g_overlay, LV_SYMBOL_OK, 90, 64, C_ACCENT, accept);
  lv_obj_set_pos(lv_obj_get_child(g_overlay, -1), 704, 56);

  if (password) {
    lv_obj_t *sw = lv_checkbox_create(g_overlay);
    lv_checkbox_set_text(sw, T("Mostrar contraseña"));
    lv_obj_set_style_text_font(sw, f20, 0);
    lv_obj_set_style_text_color(sw, lv_color_hex(C_TEXT), 0);
    lv_obj_set_pos(sw, 24, 134);
    on(sw, LV_EVENT_VALUE_CHANGED, [=](lv_event_t *) {
      lv_textarea_set_password_mode(ta, !lv_obj_has_state(sw, LV_STATE_CHECKED));
    });
  }

  lv_obj_t *kb = lv_keyboard_create(g_overlay);
  lv_obj_set_size(kb, LV_PCT(100), 280);
  lv_obj_align(kb, LV_ALIGN_BOTTOM_MID, 0, 0);
  lv_obj_set_style_text_font(kb, f24, LV_PART_ITEMS);
  lv_keyboard_set_map(kb, LV_KEYBOARD_MODE_TEXT_LOWER, kb_lower, kb_ctrl);
  lv_keyboard_set_map(kb, LV_KEYBOARD_MODE_TEXT_UPPER, kb_upper, kb_ctrl);
  if (ip) {
    lv_textarea_set_accepted_chars(ta, "0123456789.");
    lv_keyboard_set_map(kb, LV_KEYBOARD_MODE_NUMBER, kb_ip, (const lv_buttonmatrix_ctrl_t *)kb_ip_ctrl_raw);
  }
  lv_keyboard_set_mode(kb, ip ? LV_KEYBOARD_MODE_NUMBER : LV_KEYBOARD_MODE_TEXT_LOWER);
  lv_keyboard_set_textarea(kb, ta);
  on(kb, LV_EVENT_READY, [=](lv_event_t *) { accept(); });
  on(kb, LV_EVENT_CANCEL, [](lv_event_t *) { modal_close(); });
}

void pick_text(const char *title, const String &init, bool password, int maxlen, std::function<void(String)> cb,
               bool allowEmpty) {
  text_dialog(title, init, password, maxlen, cb, allowEmpty, false);
}

void pick_ip(const char *title, const String &init, std::function<void(String)> cb) {
  text_dialog(title, init, false, 15, cb, false, true);
}

}  // namespace ui

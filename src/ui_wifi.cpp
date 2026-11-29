#include "ui.h"
#include "ui_common.h"
#include "netmgr.h"
#include <WiFi.h>

namespace ui {

static const char *quality(int rssi) {
  if (rssi >= -55) return T("Excelente");
  if (rssi >= -67) return T("Buena");
  if (rssi >= -75) return T("Aceptable");
  return T("Débil");
}

static const char *rssi_icon(int rssi) { return LV_SYMBOL_WIFI; }

struct WifiPage {
  lv_obj_t *info, *bar, *list, *btnScan, *btnForget;
  bool scanning = false;
};

static void connect_flow(const String &ssid, bool secure) {
  String initial = (ssid == cfg.wifiSsid) ? cfg.wifiPass : String();
  if (!secure) {
    net_connect(ssid, "");
    toast(T("Conectando…"));
    return;
  }
  String title = String(T("Contraseña de ")) + ssid + " " + T("(opcional)");
  pick_text(title.c_str(), initial, true, 63, [ssid](String pass) {
    net_connect(ssid, pass);
    toast(T("Conectando…"));
  });
}

static void fill_list(WifiPage *w, int n) {
  lv_obj_clean(w->list);
  // Ordenar por señal y quitar duplicados / ocultas
  struct E { String ssid; int rssi; bool sec; };
  std::vector<E> v;
  for (int i = 0; i < n; i++) {
    String s = WiFi.SSID(i);
    if (s.isEmpty()) continue;
    bool dup = false;
    for (auto &e : v) if (e.ssid == s) { if (WiFi.RSSI(i) > e.rssi) e.rssi = WiFi.RSSI(i); dup = true; break; }
    if (!dup) v.push_back({s, WiFi.RSSI(i), WiFi.encryptionType(i) != WIFI_AUTH_OPEN});
  }
  std::sort(v.begin(), v.end(), [](const E &a, const E &b) { return a.rssi > b.rssi; });
  if (v.empty()) label(w->list, T("No se han encontrado redes"), f20, C_MUTED);
  for (auto &e : v) {
    lv_obj_t *c = card(w->list);
    lv_obj_set_size(c, LV_PCT(100), 60);
    lv_obj_set_style_pad_all(c, 10, 0);
    lv_obj_add_flag(c, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_color(c, lv_color_hex(C_CARD2), LV_STATE_PRESSED);
    lv_obj_set_flex_flow(c, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(c, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(c, 10, 0);
    lv_obj_t *n = label(c, e.ssid.c_str(), f20, e.ssid == cfg.wifiSsid ? C_OK : C_TEXT);
    lv_obj_set_flex_grow(n, 1);
    lv_label_set_long_mode(n, LV_LABEL_LONG_DOT);
    if (e.sec) label(c, "*", f20, C_MUTED);
    char b[24];
    snprintf(b, sizeof b, "%d dBm", e.rssi);
    label(c, b, f16, e.rssi >= -67 ? C_OK : (e.rssi >= -75 ? C_WARN : C_DANGER));
    String ssid = e.ssid;
    bool sec = e.sec;
    click(c, [ssid, sec]() { connect_flow(ssid, sec); });
  }
  WiFi.scanDelete();
}

static void refresh_info(WifiPage *w) {
  char b[400];
  int len = snprintf(b, sizeof b, "MAC: %s\n", net_mac().c_str());
  if (net_connected()) {
    int r = net_rssi();
    snprintf(b + len, sizeof b - len,
             "%s: %s\n%s: %s\n%s: %s\n%s: %s\n%s: %s\n%s: %d dBm (%s)",
             T("Red"), net_ssid().c_str(), "IP", net_ip().c_str(), T("Máscara"), net_mask().c_str(),
             T("Puerta de enlace"), net_gateway().c_str(), "DNS", net_dns().c_str(), T("Señal"), r, quality(r));
    lv_bar_set_value(w->bar, constrain(2 * (r + 100), 0, 100), LV_ANIM_OFF);
    lv_obj_remove_flag(w->bar, LV_OBJ_FLAG_HIDDEN);
  } else {
    snprintf(b + len, sizeof b - len, "%s", net_connecting() ? T("Conectando…") : T("Sin conexión"));
    lv_obj_add_flag(w->bar, LV_OBJ_FLAG_HIDDEN);
  }
  lv_label_set_text(w->info, b);
  if (cfg.wifiSsid.isEmpty()) lv_obj_add_flag(w->btnForget, LV_OBJ_FLAG_HIDDEN);
  else lv_obj_remove_flag(w->btnForget, LV_OBJ_FLAG_HIDDEN);

  if (w->scanning) {
    int st = net_scan_state();
    if (st >= 0) {
      w->scanning = false;
      set_button_text(w->btnScan, T("Buscar redes"));
      lv_obj_remove_state(w->btnScan, LV_STATE_DISABLED);
      fill_list(w, st);
    } else if (st == -2) {
      w->scanning = false;
      set_button_text(w->btnScan, T("Buscar redes"));
      lv_obj_remove_state(w->btnScan, LV_STATE_DISABLED);
      lv_obj_clean(w->list);
      label(w->list, T("Error al buscar redes"), f20, C_DANGER);
    }
  }
}

void page_wifi() {
  lv_obj_t *content;
  lv_obj_t *scr = page("WiFi", []() { cfg_save(); page_settings(); }, &content);
  lv_obj_set_style_pad_all(content, 12, 0);
  lv_obj_remove_flag(content, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_flex_flow(content, LV_FLEX_FLOW_ROW);
  lv_obj_set_style_pad_column(content, 12, 0);

  WifiPage *w = new WifiPage();

  // Columna izquierda: estado
  lv_obj_t *left = card(content);
  lv_obj_set_size(left, 330, LV_PCT(100));
  lv_obj_set_flex_flow(left, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(left, 10, 0);
  label(left, T("Estado de la conexión"), f20, C_TEXT);
  w->info = label(left, "", f16, C_MUTED);
  lv_obj_set_width(w->info, LV_PCT(100));
  w->bar = lv_bar_create(left);
  lv_obj_set_size(w->bar, LV_PCT(100), 10);
  lv_bar_set_range(w->bar, 0, 100);
  w->btnForget = button(left, T("Olvidar red"), LV_PCT(100), 48, C_CARD2, []() {
    confirm(T("Olvidar red"), T("Se desconectará de la red WiFi guardada."), []() { net_forget(); page_wifi(); },
            T("Olvidar"));
  });

  // Columna derecha: redes
  lv_obj_t *right = lv_obj_create(content);
  lv_obj_remove_style_all(right);
  lv_obj_set_height(right, LV_PCT(100));
  lv_obj_set_flex_grow(right, 1);
  lv_obj_set_flex_flow(right, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(right, 10, 0);
  lv_obj_remove_flag(right, LV_OBJ_FLAG_SCROLLABLE);
  w->btnScan = button(right, T("Buscar redes"), LV_PCT(100), 56, C_ACCENT, nullptr);
  click(w->btnScan, [w]() {
    if (w->scanning) return;
    w->scanning = true;
    net_scan_start();
    set_button_text(w->btnScan, T("Buscando…"));
    lv_obj_add_state(w->btnScan, LV_STATE_DISABLED);
    lv_obj_clean(w->list);
  });
  w->list = lv_obj_create(right);
  lv_obj_remove_style_all(w->list);
  lv_obj_set_width(w->list, LV_PCT(100));
  lv_obj_set_flex_grow(w->list, 1);
  lv_obj_set_flex_flow(w->list, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(w->list, 8, 0);
  lv_obj_add_flag(w->list, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_scroll_dir(w->list, LV_DIR_VER);
  label(w->list, T("Pulsa «Buscar redes» para ver las redes disponibles"), f16, C_MUTED);

  refresh_info(w);
  lv_timer_t *t = lv_timer_create([](lv_timer_t *t) { refresh_info((WifiPage *)lv_timer_get_user_data(t)); }, 700, w);
  on(scr, LV_EVENT_DELETE, [t, w](lv_event_t *) {
    lv_timer_delete(t);
    delete w;
  });
  load(scr);
}

}  // namespace ui

#include "ui.h"
#include "ui_common.h"
#include "netmgr.h"
#include "ip_logic.h"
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
             T("Red"), net_ssid().c_str(), cfg.ipManual ? T("IP (manual)") : "IP", net_ip().c_str(), T("Máscara"), net_mask().c_str(),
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

// ------------------------------------------------------------- configuración IP
// Se edita un borrador: nada cambia hasta pulsar «Aplicar», porque obliga a reconectar.
struct IpDraft {
  bool manual;
  String ip, mask, gw, dns;
  bool dirty() const {
    return manual != cfg.ipManual ||
           (manual && (ip != cfg.ipAddr || mask != cfg.ipMask || gw != cfg.ipGateway || dns != cfg.ipDns));
  }
};

static void ip_rebuild(lv_obj_t *box, IpDraft *d) {
  lv_obj_clean(box);
  if (!d->manual) {
    lv_obj_t *l = label(box, T("La red asigna la dirección automáticamente (DHCP). Es lo habitual."), f20, C_MUTED);
    lv_obj_set_width(l, LV_PCT(100));
    return;
  }
  struct F { const char *title; String *v; };
  const F fields[] = {{T("Dirección IP"), &d->ip}, {T("Máscara de subred"), &d->mask},
                      {T("Puerta de enlace"), &d->gw}, {"DNS", &d->dns}};
  for (auto &f : fields) {
    lv_obj_t *b = field(box, f.title, f.v->isEmpty() ? "—" : f.v->c_str(), nullptr, 260);
    const char *title = f.title;
    String *v = f.v;
    click(b, [b, title, v]() {
      pick_ip(title, *v, [b, v](String s) {
        *v = s;
        set_button_text(b, s.c_str());
      });
    });
  }
}

static const char *ip_error(IpError e) {
  switch (e) {
    case IpError::IP: return T("La dirección IP no es válida para esa máscara");
    case IpError::MASK: return T("La máscara de subred no es válida");
    case IpError::GATEWAY: return T("La puerta de enlace no es válida");
    case IpError::GATEWAY_SUBNET: return T("La puerta de enlace no está en la misma subred que la IP");
    case IpError::DNS: return T("El servidor DNS no es válido");
    default: return "";
  }
}

static void page_ip() {
  IpDraft *d = new IpDraft{cfg.ipManual, cfg.ipAddr, cfg.ipMask, cfg.ipGateway, cfg.ipDns};
  lv_obj_t *content, *hr;
  lv_obj_t *scr = page(T("Configuración IP"), [d]() {
    if (!d->dirty()) { page_wifi(); return; }
    confirm(T("Cambios sin aplicar"), T("¿Salir sin aplicar la configuración IP?"), []() { page_wifi(); }, T("Salir"));
  }, &content, &hr);
  button(hr, T("Aplicar"), 150, 46, C_OK, [d]() {
    if (d->manual) {
      IpError e = ip_check(d->ip.c_str(), d->mask.c_str(), d->gw.c_str(), d->dns.c_str());
      if (e != IpError::OK) { toast(ip_error(e)); return; }
    }
    if (d->dirty()) {
      cfg.ipManual = d->manual;
      if (d->manual) { cfg.ipAddr = d->ip; cfg.ipMask = d->mask; cfg.ipGateway = d->gw; cfg.ipDns = d->dns; }
      cfg_save();
      net_ip_apply();
      if (!cfg.wifiSsid.isEmpty()) toast(T("Conectando…"));
    }
    page_wifi();
  });
  lv_obj_t *sw = toggle(content, T("Configurar la IP manualmente"), d->manual, nullptr);
  lv_obj_t *box = col(content);
  on(sw, LV_EVENT_VALUE_CHANGED, [sw, box, d](lv_event_t *) {
    d->manual = lv_obj_has_state(sw, LV_STATE_CHECKED);
    // La primera vez se parte de lo que ha dado la red, que suele valer casi todo.
    if (d->manual && d->ip.isEmpty() && net_connected()) {
      d->ip = net_ip(); d->mask = net_mask(); d->gw = net_gateway(); d->dns = net_dns();
    }
    ip_rebuild(box, d);
  });
  ip_rebuild(box, d);
  on(scr, LV_EVENT_DELETE, [d](lv_event_t *) { delete d; });
  load(scr);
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
  button(left, T("Configuración IP"), LV_PCT(100), 48, C_CARD2, []() { page_ip(); });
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

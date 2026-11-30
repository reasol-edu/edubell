#include "ui.h"
#include "ui_common.h"
#include "bell.h"
#include "timeutil.h"
#include "netmgr.h"
#include "version.h"
#include "fw_update.h"

namespace ui {

static void back_to_main() {
  cfg_save();
  main_show();
}
static void back_to_settings() {
  cfg_save();
  page_settings();
}

// ---------------------------------------------------------------- inicio
static lv_obj_t *home_card(lv_obj_t *parent, const char *icon, const char *title, const String &sub, uint32_t color,
                           std::function<void()> fn) {
  lv_obj_t *c = card(parent);
  lv_obj_set_size(c, 246, 124);
  lv_obj_add_flag(c, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_bg_color(c, lv_color_hex(C_CARD2), LV_STATE_PRESSED);
  lv_obj_set_flex_flow(c, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(c, 4, 0);
  lv_obj_t *ic = label(c, icon, nullptr, color);
  lv_obj_set_style_text_font(ic, &lv_font_montserrat_28, 0);
  label(c, title, f24, C_TEXT);
  lv_obj_t *s = label(c, sub.c_str(), f16, C_MUTED);
  lv_obj_set_width(s, LV_PCT(100));
  lv_label_set_long_mode(s, LV_LABEL_LONG_DOT);
  click(c, fn);
  return c;
}

void page_settings() {
  lv_obj_t *content;
  lv_obj_t *scr = page(T("Configuración"), back_to_main, &content);
  lv_obj_t *grid = lv_obj_create(content);
  lv_obj_remove_style_all(grid);
  lv_obj_set_size(grid, LV_PCT(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(grid, LV_FLEX_FLOW_ROW_WRAP);
  lv_obj_set_style_pad_row(grid, 14, 0);
  lv_obj_set_style_pad_column(grid, 14, 0);
  lv_obj_remove_flag(grid, LV_OBJ_FLAG_SCROLLABLE);

  Program *p = active_program();
  char b[64];
  // Orden por frecuencia de uso esperada
  home_card(grid, LV_SYMBOL_LIST, T("Programas"), p ? p->name : String(T("Sin programa activo")), C_ACCENT,
            []() { cfg_save(); page_programs(); });
  snprintf(b, sizeof b, T("%d tipos"), (int)cfg.bells.size());
  home_card(grid, LV_SYMBOL_BELL, T("Timbres"), b, C_WARN, []() { page_bells(); });
  snprintf(b, sizeof b, T("%d alarmas"), (int)cfg.alarms.size());
  home_card(grid, LV_SYMBOL_WARNING, T("Alarmas"), b, C_DANGER, []() { page_alarms(); });
  String dt = String(TZ_TABLE[cfg.tz < TZ_COUNT ? cfg.tz : 0].name) + (cfg.ntp ? " · NTP" : "");
  home_card(grid, LV_SYMBOL_REFRESH, T("Fecha y hora"), dt, C_OK, []() { page_datetime(); });
  home_card(grid, LV_SYMBOL_HOME, T("Centro educativo"), cfg.centerName, C_ACCENT, []() { page_center(); });
  home_card(grid, LV_SYMBOL_WIFI, "WiFi", net_connected() ? net_ssid() : String(T("Sin conexión")), C_ACCENT,
            []() { page_wifi(); });
  home_card(grid, LV_SYMBOL_EYE_OPEN, T("Acceso remoto"),
            cfg.remoteEnabled ? net_remote_url().substring(7) : String(T("Desactivado")), C_MUTED,
            []() { page_remote(); });
  FwStatus fs;
  fw_update_status(fs);
  home_card(grid, LV_SYMBOL_DOWNLOAD, T("Actualizaciones"),
            fs.state == FwState::AVAILABLE ? String(T("Hay una versión nueva")) : String("v" EDUBELL_VERSION), C_OK,
            []() { page_updates(); });
  lv_obj_t *ver = label(content, "EduBell v" EDUBELL_VERSION, f16, C_MUTED);
  lv_obj_set_width(ver, LV_PCT(100));
  lv_obj_set_style_text_align(ver, LV_TEXT_ALIGN_CENTER, 0);
  load(scr);
}

// ---------------------------------------------------------------- centro
static void ns_rebuild(lv_obj_t *box) {
  lv_obj_clean(box);
  lv_obj_t *add = button(box, (String(LV_SYMBOL_PLUS "  ") + T("Añadir día")).c_str(), 200, 52, C_ACCENT, [box]() {
    pick_date(T("Nuevo día no lectivo"), 1, 1, [box](int d, int m) {
      cfg.nonSchool.push_back(m * 100 + d);
      sort_nonschool();
      ns_rebuild(box);
    });
  });
  for (uint16_t v : cfg.nonSchool) {
    String t = fmt_dm(v % 100, v / 100) + "  " LV_SYMBOL_CLOSE;
    button(box, t.c_str(), LV_SIZE_CONTENT, 52, C_CARD2, [box, v]() {
      for (size_t i = 0; i < cfg.nonSchool.size(); i++)
        if (cfg.nonSchool[i] == v) { cfg.nonSchool.erase(cfg.nonSchool.begin() + i); break; }
      ns_rebuild(box);
    });
  }
  if (cfg.nonSchool.empty()) {
    lv_obj_t *l = label(box, T("Ningún día no lectivo definido"), f16, C_MUTED);
  }
}

void page_center() {
  lv_obj_t *content;
  lv_obj_t *scr = page(T("Centro educativo"), back_to_settings, &content);

  lv_obj_t *bn = field(content, T("Nombre del centro"), cfg.centerName.c_str(), nullptr, 380);
  click(bn, [bn]() {
    pick_text(T("Nombre del centro"), cfg.centerName, false, 60, [bn](String v) {
      v.trim();
      if (v.isEmpty()) v = "Centro educativo";
      cfg.centerName = v;
      set_button_text(bn, v.c_str());
    }, false);
  });

  lv_obj_t *bs = field(content, T("Inicio del período lectivo"), fmt_dm(cfg.termStartD, cfg.termStartM).c_str(), nullptr, 260);
  click(bs, [bs]() {
    pick_date(T("Inicio del período lectivo"), cfg.termStartD, cfg.termStartM, [bs](int d, int m) {
      cfg.termStartD = d; cfg.termStartM = m;
      set_button_text(bs, fmt_dm(d, m).c_str());
    });
  });
  lv_obj_t *be = field(content, T("Fin del período lectivo"), fmt_dm(cfg.termEndD, cfg.termEndM).c_str(), nullptr, 260);
  click(be, [be]() {
    pick_date(T("Fin del período lectivo"), cfg.termEndD, cfg.termEndM, [be](int d, int m) {
      cfg.termEndD = d; cfg.termEndM = m;
      set_button_text(be, fmt_dm(d, m).c_str());
    });
  });

  String langs;
  for (int i = 0; i < LANG_COUNT; i++) { langs += lang_name(i); if (i + 1 < LANG_COUNT) langs += "\n"; }
  dropdown_field(content, T("Idioma de la interfaz"), langs, cfg.lang, [](int i) {
    cfg.lang = i;
    cfg_save();
    main_invalidate();
    page_center();
  }, 260);

  section(content, T("Días no lectivos (festivos, puentes…)"));
  lv_obj_t *box = lv_obj_create(content);
  lv_obj_remove_style_all(box);
  lv_obj_set_size(box, LV_PCT(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(box, LV_FLEX_FLOW_ROW_WRAP);
  lv_obj_set_style_pad_row(box, 10, 0);
  lv_obj_set_style_pad_column(box, 10, 0);
  lv_obj_remove_flag(box, LV_OBJ_FLAG_SCROLLABLE);
  ns_rebuild(box);
  load(scr);
}

// ---------------------------------------------------------------- fecha/hora
void page_datetime() {
  lv_obj_t *content;
  lv_obj_t *scr = page(T("Fecha y hora"), back_to_settings, &content);

  // Reloj en vivo
  lv_obj_t *cc = card(content);
  lv_obj_set_size(cc, LV_PCT(100), 150);
  lv_obj_set_flex_flow(cc, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(cc, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_t *lt = label(cc, "--:--:--", f48, C_TEXT);
  lv_obj_t *ld = label(cc, "", f24, C_MUTED);
  lv_obj_t *li = label(cc, "", f16, C_MUTED);

  static lv_obj_t *swNtp, *btnSet, *lst;
  swNtp = toggle(content, T("Obtener automáticamente de la red"), cfg.ntp, nullptr);
  lst = label(content, "", f16, C_MUTED);

  String tzs;
  for (int i = 0; i < TZ_COUNT; i++) { tzs += TZ_TABLE[i].name; if (i + 1 < TZ_COUNT) tzs += "\n"; }
  dropdown_field(content, T("Zona horaria"), tzs, cfg.tz < TZ_COUNT ? cfg.tz : 0, [](int i) {
    cfg.tz = i;
    time_apply();
  }, 360);

  btnSet = field(content, T("Fijar fecha y hora manualmente"), T("Cambiar…"), []() {
    struct tm t;
    if (!time_now(t)) {
      time_t n = 1767225600;  // 2026-01-01 00:00 UTC como punto de partida
      localtime_r(&n, &t);
      t.tm_hour = 8; t.tm_min = 0;
    }
    pick_datetime(T("Fecha y hora"), t, [](const struct tm &n) {
      time_set_manual(n.tm_year + 1900, n.tm_mon + 1, n.tm_mday, n.tm_hour, n.tm_min, 0);
      toast(T("Fecha y hora actualizadas"));
    });
  }, 200);

  auto refresh = [lt, ld, li]() {
    struct tm t;
    bool ok = time_now(t);
    if (ok) {
      char b[16];
      snprintf(b, sizeof b, "%02d:%02d:%02d", t.tm_hour, t.tm_min, t.tm_sec);
      lv_label_set_text(lt, b);
      lv_label_set_text(ld, fmt_full_date(t).c_str());
      char z[8];
      strftime(z, sizeof z, "%z", &t);
      char info[96];
      snprintf(info, sizeof info, "UTC%c%c%c:%c%c  ·  %s", z[0], z[1], z[2], z[3], z[4],
               t.tm_isdst > 0 ? T("Horario de verano activo") : T("Horario de invierno / estándar"));
      lv_label_set_text(li, info);
    } else {
      lv_label_set_text(lt, "--:--:--");
      lv_label_set_text(ld, T("Hora sin configurar"));
      lv_label_set_text(li, "");
    }
    bool ntp = lv_obj_has_state(swNtp, LV_STATE_CHECKED);
    if (ntp) {
      lv_label_set_text(lst, !net_connected() ? T("Sin conexión WiFi: no se puede sincronizar")
                             : (time_valid() ? T("Sincronizado con la red (NTP)") : T("Esperando sincronización…")));
      lv_obj_add_state(btnSet, LV_STATE_DISABLED);
    } else {
      lv_label_set_text(lst, T("Sincronización automática desactivada: la hora se fija a mano"));
      lv_obj_remove_state(btnSet, LV_STATE_DISABLED);
    }
  };
  on(swNtp, LV_EVENT_VALUE_CHANGED, [refresh](lv_event_t *) {
    cfg.ntp = lv_obj_has_state(swNtp, LV_STATE_CHECKED);
    time_apply();
    refresh();
  });
  refresh();
  lv_timer_t *tm = lv_timer_create([](lv_timer_t *t) { (*(std::function<void()> *)lv_timer_get_user_data(t))(); }, 500,
                                   new std::function<void()>(refresh));
  on(scr, LV_EVENT_DELETE, [tm](lv_event_t *) {
    delete (std::function<void()> *)lv_timer_get_user_data(tm);
    lv_timer_delete(tm);
  });
  load(scr);
}

// ---------------------------------------------------------------- acceso remoto
void page_remote() {
  lv_obj_t *content;
  lv_obj_t *scr = page(T("Acceso remoto"), []() { cfg_save(); net_remote_apply(); page_settings(); }, &content);

  toggle(content, T("Activar acceso remoto desde la red local"), cfg.remoteEnabled, [](bool on) {
    if (on && cfg.remotePass.isEmpty()) {
      toast(T("Define primero una contraseña"));
      page_remote();  // restablece el interruptor
      return;
    }
    cfg.remoteEnabled = on;
    net_remote_apply();
    page_remote();
  });

  String host = cfg.remoteHost;
  lv_obj_t *bh = field(content, T("Nombre en la red (mDNS)"), (host + ".local").c_str(), nullptr, 320);
  click(bh, [bh]() {
    pick_text(T("Nombre en la red (sin espacios)"), cfg.remoteHost, false, 32, [bh](String v) {
      v.toLowerCase();
      String o;
      for (char c : v) if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-') o += c;
      if (o.isEmpty()) o = "edubell";
      cfg.remoteHost = o;
      set_button_text(bh, (o + ".local").c_str());
      net_remote_apply();
    }, false);
  });

  lv_obj_t *bp = field(content, T("Contraseña de acceso"), cfg.remotePass.isEmpty() ? T("Sin definir") : "••••••••", nullptr, 320);
  click(bp, [bp]() {
    pick_text(T("Contraseña de acceso"), cfg.remotePass, true, 32, [bp](String v) {
      cfg.remotePass = v;
      set_button_text(bp, v.isEmpty() ? T("Sin definir") : "••••••••");
      if (v.isEmpty() && cfg.remoteEnabled) { cfg.remoteEnabled = false; }
      net_remote_apply();
      page_remote();
    });
  });

  lv_obj_t *info = card(content);
  lv_obj_set_size(info, LV_PCT(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(info, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(info, 6, 0);
  char b[160];
  label(info, T("Cómo acceder"), f20, C_TEXT);
  snprintf(b, sizeof b, "%s  %s", T("Dirección:"), net_remote_url().c_str());
  label(info, b, f20, C_ACCENT);
  if (net_connected()) {
    snprintf(b, sizeof b, "%s  http://%s", T("o por IP:"), net_ip().c_str());
    label(info, b, f16, C_MUTED);
  }
  label(info, T("Usuario: admin  ·  Contraseña: la definida arriba"), f16, C_MUTED);
  lv_obj_t *n = label(info, T("Desde la web se pueden activar y detener las alarmas. Requiere WiFi y contraseña. Solo red local."), f16, C_MUTED);
  lv_obj_set_width(n, LV_PCT(100));
  load(scr);
}

}  // namespace ui

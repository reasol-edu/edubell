#include "ui.h"
#include "ui_common.h"
#include "fw_update.h"
#include "version.h"
#include "netmgr.h"

namespace ui {

struct UpPage {
  lv_obj_t *msg, *bar, *pct, *btnCheck, *btnInstall, *dd, *note;
  FwReleaseInfo rel[FW_MAX_RELEASES];
  int nrel = 0;
  int sig = -1;
};

static const char *state_msg(const FwStatus &s) {
  switch (s.state) {
    case FwState::CHECKING: return T("Consultando GitHub…");
    case FwState::UP_TO_DATE: return T("Ya tienes la última versión. Puedes elegir otra abajo.");
    case FwState::AVAILABLE: return T("Hay una versión nueva disponible.");
    case FwState::DOWNLOADING: return T("Descargando e instalando… no apagues el aparato.");
    case FwState::INSTALLED: return T("Instalado. El aparato se está reiniciando…");
    case FwState::ERROR: return T("Error");
    default: return T("Pulsa «Buscar actualizaciones» para consultar las últimas versiones publicadas.");
  }
}

static String option_text(const FwReleaseInfo &r) {
  String t = r.tag;
  if (r.installed) t += String("  (") + T("instalada") + ")";
  else if (r.cmp < 0) t += String("  (") + T("anterior") + ")";
  else t += String("  (") + T("nueva") + ")";
  if (r.prerelease) t += String(" · ") + T("preliminar");
  return t;
}

static void refresh(UpPage *p) {
  FwStatus s;
  fw_update_status(s);
  const bool busy = s.state == FwState::CHECKING || s.state == FwState::DOWNLOADING || s.state == FwState::INSTALLED;
  const bool idleWithList = (s.state == FwState::UP_TO_DATE || s.state == FwState::AVAILABLE || s.state == FwState::ERROR) &&
                            s.n_releases > 0;

  String m = state_msg(s);
  if (s.state == FwState::ERROR && s.error[0]) m += String(": ") + s.error;
  if (s.state == FwState::AVAILABLE && s.latest[0]) m = String(T("Hay una versión nueva: ")) + s.latest;
  if (s.state == FwState::DOWNLOADING && s.target[0]) m = String(T("Descargando e instalando ")) + s.target + "… " + T("no apagues el aparato.");
  lv_label_set_text(p->msg, m.c_str());
  lv_obj_set_style_text_color(p->msg, lv_color_hex(s.state == FwState::ERROR ? C_DANGER : (s.state == FwState::AVAILABLE ? C_OK : C_TEXT)), 0);

  // Barra de progreso
  bool showBar = s.state == FwState::DOWNLOADING || s.state == FwState::INSTALLED;
  if (showBar) {
    int pc = s.state == FwState::INSTALLED ? 100 : (s.size ? (int)((uint64_t)s.done * 100 / s.size) : 0);
    lv_bar_set_value(p->bar, pc, LV_ANIM_OFF);
    char b[8];
    snprintf(b, sizeof b, "%d %%", pc);
    lv_label_set_text(p->pct, b);
    lv_obj_remove_flag(p->bar, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(p->pct, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_add_flag(p->bar, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(p->pct, LV_OBJ_FLAG_HIDDEN);
  }

  if (busy) lv_obj_add_state(p->btnCheck, LV_STATE_DISABLED);
  else lv_obj_remove_state(p->btnCheck, LV_STATE_DISABLED);

  // Selector de versión: se reconstruye solo cuando cambia la lista o el estado
  int sig = (int)s.state * 100 + s.n_releases;
  if (sig != p->sig) {
    p->sig = sig;
    if (idleWithList) {
      p->nrel = fw_update_releases(p->rel, FW_MAX_RELEASES);
      String opts;
      int sel = 0;
      FwStatus st = s;
      for (int i = 0; i < p->nrel; i++) {
        opts += option_text(p->rel[i]);
        if (i + 1 < p->nrel) opts += "\n";
        if (st.latest[0] && strcmp(p->rel[i].tag, st.latest) == 0) sel = i;
      }
      lv_dropdown_set_options(p->dd, opts.c_str());
      lv_dropdown_set_selected(p->dd, sel);
    } else {
      p->nrel = 0;
    }
  }
  if (idleWithList && p->nrel > 0) {
    lv_obj_remove_flag(p->dd, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(p->btnInstall, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(p->note, LV_OBJ_FLAG_HIDDEN);
    const FwReleaseInfo &r = p->rel[lv_dropdown_get_selected(p->dd)];
    String t = r.installed ? T("Reinstalar") : (r.cmp < 0 ? T("Volver a") : T("Instalar"));
    t += String(" ") + r.tag;
    set_button_text(p->btnInstall, t.c_str());
    char nb[140];
    snprintf(nb, sizeof nb, "%u KB%s%s", (unsigned)(r.size / 1024), r.has_digest ? " · SHA-256" : "",
             r.cmp < 0 ? " · " : "");
    String n = nb;
    if (r.cmp < 0) n += T("Versión anterior: solo se instala si su modelo de datos no es inferior al de este aparato.");
    lv_label_set_text(p->note, n.c_str());
  } else {
    lv_obj_add_flag(p->dd, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(p->btnInstall, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(p->note, LV_OBJ_FLAG_HIDDEN);
  }
}

void page_updates() {
  lv_obj_t *content;
  lv_obj_t *scr = page(T("Actualizaciones"), []() { page_settings(); }, &content);
  UpPage *p = new UpPage();

  lv_obj_t *info = card(content);
  lv_obj_set_size(info, LV_PCT(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_flow(info, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_row(info, 4, 0);
  label(info, (String(T("Versión instalada:")) + " v" + EDUBELL_VERSION).c_str(), f24, C_TEXT);
  String sub = String(T("Placa:")) + " " + FW_ENV_NAME + "  ·  " + T("Modelo de datos:") + " " + String(fw_data_model());
  label(info, sub.c_str(), f16, C_MUTED);
  if (!net_connected()) label(info, T("Sin conexión WiFi: no se puede consultar GitHub."), f16, C_WARN);

  p->msg = label(content, "", f20, C_TEXT);
  lv_obj_set_width(p->msg, LV_PCT(100));
  p->bar = lv_bar_create(content);
  lv_obj_set_size(p->bar, LV_PCT(100), 14);
  lv_bar_set_range(p->bar, 0, 100);
  p->pct = label(content, "", f16, C_MUTED);

  p->btnCheck = button(content, T("Buscar actualizaciones"), LV_PCT(100), 56, C_ACCENT, []() {
    if (!fw_update_check_async()) toast(T("Ya hay una operación en curso"));
  });
  p->dd = lv_dropdown_create(content);
  lv_obj_set_size(p->dd, LV_PCT(100), 52);
  lv_obj_set_style_bg_color(p->dd, lv_color_hex(C_CARD2), 0);
  lv_obj_set_style_border_width(p->dd, 0, 0);
  p->note = label(content, "", f16, C_MUTED);
  lv_obj_set_width(p->note, LV_PCT(100));
  p->btnInstall = button(content, "", LV_PCT(100), 56, C_OK, [p]() {
    if (p->nrel == 0) return;
    const FwReleaseInfo r = p->rel[lv_dropdown_get_selected(p->dd)];
    String tag = r.tag;
    String msg = String(T("El aparato descargará la versión ")) + tag + T(" y se reiniciará. No lo apagues durante la instalación.");
    confirm(T("Actualizar"), msg.c_str(), [tag]() {
      if (!fw_update_install_async(tag.c_str())) toast(T("No se puede instalar ahora"));
    }, T("Instalar"), false);
  });
  on(p->dd, LV_EVENT_VALUE_CHANGED, [p](lv_event_t *) { p->sig = -1; });

  refresh(p);
  lv_timer_t *t = lv_timer_create([](lv_timer_t *t) { refresh((UpPage *)lv_timer_get_user_data(t)); }, 500, p);
  on(scr, LV_EVENT_DELETE, [t, p](lv_event_t *) {
    lv_timer_delete(t);
    delete p;
  });
  load(scr);
}

}  // namespace ui

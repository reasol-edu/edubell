#include "i18n.h"
#include "model.h"
#include <string.h>
#include <lvgl.h>

struct Tr { const char *es; const char *en; };
#include "i18n_table.inc"

const char *T(const char *es) {
  if (cfg.lang == LANG_ES) return es;
  for (const Tr &t : TABLE)
    if (strcmp(t.es, es) == 0) return t.en;
  return es;
}

const char *lang_name(int l) {
  static const char *n[] = {"Español", "English"};
  return n[l < LANG_COUNT ? l : 0];
}

static const char *DAYS[2][7] = {
  {"Lunes", "Martes", "Miércoles", "Jueves", "Viernes", "Sábado", "Domingo"},
  {"Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"}};
static const char *DAYS_S[2][7] = {
  {"Lun", "Mar", "Mié", "Jue", "Vie", "Sáb", "Dom"},
  {"Mon", "Tue", "Wed", "Thu", "Fri", "Sat", "Sun"}};
static const char *MONTHS[2][12] = {
  {"enero", "febrero", "marzo", "abril", "mayo", "junio", "julio", "agosto", "septiembre", "octubre", "noviembre", "diciembre"},
  {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"}};

const char *day_name(int d, bool s) {
  int l = cfg.lang < LANG_COUNT ? cfg.lang : 0;
  return (s ? DAYS_S : DAYS)[l][d % 7];
}
const char *month_name(int m) {
  int l = cfg.lang < LANG_COUNT ? cfg.lang : 0;
  return MONTHS[l][(m - 1) % 12];
}

String fmt_dm(int d, int m) {
  char b[40];
  if (cfg.lang == LANG_EN) snprintf(b, sizeof b, "%s %d", month_name(m), d);
  else snprintf(b, sizeof b, "%d de %s", d, month_name(m));
  return b;
}

String fmt_dur(uint32_t ms) {
  char b[24];
  snprintf(b, sizeof b, "%u.%u s", (unsigned)(ms / 1000), (unsigned)((ms % 1000) / 100));
  String s = b;
  if (cfg.lang == LANG_ES) s.replace('.', ',');
  return s;
}

String fmt_hm(int minute) {
  char b[8];
  snprintf(b, sizeof b, "%02d:%02d", minute / 60, minute % 60);
  return b;
}

String fmt_full_date(const struct tm &t) {
  char b[80];
  int d0 = (t.tm_wday + 6) % 7;
  if (cfg.lang == LANG_EN)
    snprintf(b, sizeof b, "%s, %s %d, %d", day_name(d0, false), month_name(t.tm_mon + 1), t.tm_mday, t.tm_year + 1900);
  else
    snprintf(b, sizeof b, "%s, %d de %s de %d", day_name(d0, false), t.tm_mday, month_name(t.tm_mon + 1), t.tm_year + 1900);
  return b;
}

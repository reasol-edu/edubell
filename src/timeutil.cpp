#include "timeutil.h"
#include "model.h"
#include <esp_sntp.h>
#include <sys/time.h>

// Cadenas POSIX TZ: el DST se calcula automáticamente por libc.
const TzInfo TZ_TABLE[] = {
  {"Europa/Madrid", "CET-1CEST,M3.5.0,M10.5.0/3"},
  {"Atlántico/Canarias", "WET0WEST,M3.5.0/1,M10.5.0"},
  {"Europa/Lisboa", "WET0WEST,M3.5.0/1,M10.5.0"},
  {"Europa/Londres", "GMT0BST,M3.5.0/1,M10.5.0"},
  {"Europa/París", "CET-1CEST,M3.5.0,M10.5.0/3"},
  {"Europa/Berlín", "CET-1CEST,M3.5.0,M10.5.0/3"},
  {"Europa/Roma", "CET-1CEST,M3.5.0,M10.5.0/3"},
  {"Europa/Atenas", "EET-2EEST,M3.5.0/3,M10.5.0/4"},
  {"UTC", "UTC0"},
  {"América/Nueva York", "EST5EDT,M3.2.0,M11.1.0"},
  {"América/Chicago", "CST6CDT,M3.2.0,M11.1.0"},
  {"América/Los Ángeles", "PST8PDT,M3.2.0,M11.1.0"},
  {"México/Ciudad de México", "CST6"},
  {"América/Bogotá", "<-05>5"},
  {"América/Lima", "<-05>5"},
  {"América/Caracas", "<-04>4"},
  {"América/Santiago", "<-04>4<-03>,M9.1.6/24,M4.1.6/24"},
  {"América/Buenos Aires", "<-03>3"},
  {"América/Montevideo", "<-03>3"},
};
const int TZ_COUNT = sizeof(TZ_TABLE) / sizeof(TZ_TABLE[0]);

static volatile bool s_valid = false;

static void sntp_cb(struct timeval *) { s_valid = true; }

static const char *posix() {
  int i = cfg.tz < TZ_COUNT ? cfg.tz : 0;
  return TZ_TABLE[i].posix;
}

void time_init() {
  sntp_set_time_sync_notification_cb(sntp_cb);
  setenv("TZ", posix(), 1);
  tzset();
}

void time_apply() {
  if (cfg.ntp) {
    // «c0» es el servidor NTP local de los centros de la Junta de Andalucía, cuya red puede bloquear el NTP
    // externo. Si un servidor no resuelve o no responde en 15 s, lwIP pasa solo al siguiente (máximo 3:
    // CONFIG_LWIP_SNTP_MAX_SERVERS).
    configTzTime(posix(), "pool.ntp.org", "c0", "time.google.com");
  } else {
    if (esp_sntp_enabled()) esp_sntp_stop();
    setenv("TZ", posix(), 1);
    tzset();
  }
}

bool time_valid() { return s_valid; }

void time_set_manual(int y, int mo, int d, int h, int mi, int s) {
  struct tm t = {};
  t.tm_year = y - 1900; t.tm_mon = mo - 1; t.tm_mday = d;
  t.tm_hour = h; t.tm_min = mi; t.tm_sec = s;
  t.tm_isdst = -1;
  time_t e = mktime(&t);  // interpreta en la zona local configurada
  struct timeval tv = {e, 0};
  settimeofday(&tv, nullptr);
  s_valid = true;
}

bool time_now(struct tm &t) {
  if (!s_valid) return false;
  time_t n = time(nullptr);
  localtime_r(&n, &t);
  return true;
}

int time_dow_mon0(const struct tm &t) { return (t.tm_wday + 6) % 7; }

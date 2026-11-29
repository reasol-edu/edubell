#include "scheduler.h"
#include "timeutil.h"
#include "bell.h"
#include <algorithm>

static bool in_term(int d, int m) {
  int x = m * 100 + d, s = cfg.termStartM * 100 + cfg.termStartD, e = cfg.termEndM * 100 + cfg.termEndD;
  return s <= e ? (x >= s && x <= e) : (x >= s || x <= e);
}

DayPlan scheduler_today() {
  DayPlan p;
  struct tm t;
  if (!time_now(t)) { p.reason = DayReason::NO_TIME; return p; }
  Program *pr = active_program();
  if (!pr) { p.reason = DayReason::NO_PROGRAM; return p; }
  if (!in_term(t.tm_mday, t.tm_mon + 1)) { p.reason = DayReason::OUT_OF_TERM; return p; }
  uint16_t key = (t.tm_mon + 1) * 100 + t.tm_mday;
  if (std::binary_search(cfg.nonSchool.begin(), cfg.nonSchool.end(), key)) { p.reason = DayReason::NON_SCHOOL; return p; }
  p.rings = pr->day[time_dow_mon0(t)];
  p.reason = p.rings.empty() ? DayReason::NO_RINGS : DayReason::OK;
  return p;
}

static int lastYday = -1, lastSod = -1;

void scheduler_tick() {
  struct tm t;
  if (!time_now(t)) { lastYday = -1; return; }
  int sod = t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec;
  if (sod == lastSod && t.tm_yday == lastYday) return;
  if (t.tm_yday != lastYday || sod < lastSod || sod - lastSod > 30) {
    // Primer paso, cambio de día o salto de reloj (NTP/manual): no se disparan timbres.
    lastYday = t.tm_yday; lastSod = sod;
    return;
  }
  int from = lastSod; lastSod = sod;
  if (bell_alarm_active()) return;  // alarma activa: programa suspendido
  DayPlan plan = scheduler_today();
  if (plan.reason != DayReason::OK) return;
  for (auto &r : plan.rings) {
    int rs = r.minute * 60;
    if (rs > from && rs <= sod) {
      BellType *b = find_bell(r.type);
      if (b) bell_ring(b->durMs);
    }
  }
}

bool scheduler_next(uint32_t &secsUntil, Ring &out) {
  struct tm t;
  if (!time_now(t)) return false;
  DayPlan plan = scheduler_today();
  if (plan.reason != DayReason::OK) return false;
  int sod = t.tm_hour * 3600 + t.tm_min * 60 + t.tm_sec;
  for (auto &r : plan.rings) {
    if (r.minute * 60 > sod) { out = r; secsUntil = r.minute * 60 - sod; return true; }
  }
  return false;
}

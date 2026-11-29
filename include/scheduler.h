#pragma once
#include "model.h"
#include <vector>

enum class DayReason { OK, NO_TIME, NO_PROGRAM, OUT_OF_TERM, NON_SCHOOL, NO_RINGS };

struct DayPlan {
  DayReason reason = DayReason::NO_TIME;
  std::vector<Ring> rings;
};

DayPlan scheduler_today();
void scheduler_tick();   // llamar en cada vuelta de loop()
// Próximo timbre de hoy. Devuelve false si no queda ninguno.
bool scheduler_next(uint32_t &secsUntil, Ring &r);

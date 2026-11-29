#include "model.h"
#include <algorithm>

Config cfg;
uint32_t cfg_rev = 0;

void cfg_defaults() {
  cfg = Config();
  cfg.bells.push_back({1, "Timbre corto", 1500});
  cfg.bells.push_back({2, "Timbre largo", 4000});
  cfg.alarms.push_back({1, "Confinamiento", {2000, 3500, 4000, 3500}});
  cfg.alarms.push_back({2, "Evacuación", {10000, 2000}});
  Program p;
  p.id = 1;
  p.name = "Horario ordinario";
  cfg.programs.push_back(p);
  cfg.activeProgram = 1;
}

template <typename T> static T *find_by_id(std::vector<T> &v, uint8_t id) {
  for (auto &e : v) if (e.id == id) return &e;
  return nullptr;
}
BellType *find_bell(uint8_t id) { return find_by_id(cfg.bells, id); }
Program *find_program(uint8_t id) { return find_by_id(cfg.programs, id); }
AlarmType *find_alarm(uint8_t id) { return find_by_id(cfg.alarms, id); }
Program *active_program() { return find_program(cfg.activeProgram); }

template <typename T> static uint8_t next_id(std::vector<T> &v) {
  uint8_t m = 0;
  for (auto &e : v) m = max(m, e.id);
  return m + 1;
}
uint8_t next_id_bell() { return next_id(cfg.bells); }
uint8_t next_id_program() { return next_id(cfg.programs); }
uint8_t next_id_alarm() { return next_id(cfg.alarms); }

bool bell_in_use(uint8_t id) {
  for (auto &p : cfg.programs)
    for (auto &d : p.day)
      for (auto &r : d)
        if (r.type == id) return true;
  return false;
}

void sort_rings(Program &p) {
  for (auto &d : p.day)
    std::stable_sort(d.begin(), d.end(), [](const Ring &a, const Ring &b) { return a.minute < b.minute; });
}
void sort_nonschool() {
  std::sort(cfg.nonSchool.begin(), cfg.nonSchool.end());
  cfg.nonSchool.erase(std::unique(cfg.nonSchool.begin(), cfg.nonSchool.end()), cfg.nonSchool.end());
}

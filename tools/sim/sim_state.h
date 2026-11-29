#pragma once
#include <ctime>
#include <cstdint>
struct SimState {
  struct tm now = {};
  bool timeValid = true;
  bool wifi = true;
  uint8_t alarmId = 0;
  int scanPolls = 0;
};
extern SimState sim;

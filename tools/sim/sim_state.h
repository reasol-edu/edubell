#pragma once
#include <ctime>
#include <cstdint>
struct SimState {
  struct tm now = {};
  bool timeValid = true;
  bool wifi = true;
  uint8_t alarmId = 0;
  bool testing = false;
  int scanPolls = 0;
  int fwState = 0;      // FwState simulado (0 IDLE, 1 CHECKING, 2 UP_TO_DATE, 3 AVAILABLE, 4 DOWNLOADING, 5 INSTALLED, 6 ERROR)
  int fwDone = 0;
};
extern SimState sim;

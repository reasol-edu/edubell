#pragma once
#include <Arduino.h>
#include <time.h>

struct TzInfo { const char *name; const char *posix; };
extern const TzInfo TZ_TABLE[];
extern const int TZ_COUNT;

void time_init();                  // aplica zona horaria y callback SNTP
void time_apply();                 // (re)aplica zona + arranca/para NTP según cfg
bool time_valid();                 // hora fiable (NTP o fijada a mano)
void time_set_manual(int y, int mo, int d, int h, int mi, int s);
bool time_now(struct tm &t);       // hora local; false si no es fiable
int time_dow_mon0(const struct tm &t);  // 0 = lunes ... 6 = domingo

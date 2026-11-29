#pragma once
#include <Arduino.h>
#include <time.h>

enum { LANG_ES = 0, LANG_EN = 1, LANG_COUNT = 2 };

// La cadena en español es la clave. Si no hay traducción se devuelve tal cual.
const char *T(const char *es);
const char *lang_name(int lang);
const char *day_name(int d0mon, bool shortName);
const char *month_name(int m1);
String fmt_dm(int d, int m);            // "8 de septiembre" / "September 8"
String fmt_dur(uint32_t ms);            // "1,5 s" / "1.5 s"
String fmt_hm(int minute);              // "08:15"
String fmt_full_date(const struct tm &t);

// Shim mínimo de Arduino para compilar la UI de EduBell en el PC (simulador de capturas).
#pragma once
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <functional>
#include <string>
#include <type_traits>
#include <vector>

using std::max;
using std::min;
#define constrain(x, lo, hi) ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))
#define HIGH 1
#define LOW 0
#define PROGMEM

uint32_t millis();  // la define el harness (reloj simulado)

class String : public std::string {
 public:
  String() {}
  String(const char *c) : std::string(c ? c : "") {}
  String(const std::string &s) : std::string(s) {}
  template <typename T, typename = typename std::enable_if<std::is_arithmetic<T>::value>::type>
  String(T v) : std::string(std::to_string(v)) {}

  bool isEmpty() const { return empty(); }
  void trim() {
    size_t a = find_first_not_of(" \t\r\n");
    size_t b = find_last_not_of(" \t\r\n");
    *this = (a == npos) ? String() : String(substr(a, b - a + 1));
  }
  void toLowerCase() { for (auto &c : *this) c = (char)tolower(c); }
  void replace(char a, char b) { for (auto &c : *this) if (c == a) c = b; }
  String substring(size_t from) const { return from >= size() ? String() : String(substr(from)); }
  long toInt() const { return atol(c_str()); }
  String &operator+=(const String &o) { append(o); return *this; }
  String &operator+=(const char *o) { append(o); return *this; }
  String &operator+=(char o) { push_back(o); return *this; }
  operator const char *() const = delete;
};
inline String operator+(const String &a, const String &b) { return String(std::string(a) + std::string(b)); }
inline String operator+(const String &a, const char *b) { return String(std::string(a) + b); }
inline String operator+(const char *a, const String &b) { return String(std::string(a) + std::string(b)); }
inline String operator+(const String &a, char b) { return String(std::string(a) + b); }

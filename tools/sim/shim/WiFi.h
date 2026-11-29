// WiFi falso para el simulador: redes de ejemplo fijas.
#pragma once
#include "Arduino.h"

enum wifi_auth_mode_t { WIFI_AUTH_OPEN = 0, WIFI_AUTH_WPA2_PSK = 3 };

struct FakeWiFi {
  struct Net { const char *ssid; int rssi; wifi_auth_mode_t enc; };
  static const Net *nets(int &n) {
    static const Net v[] = {{"COLEGIO-PROFESORADO", -48, WIFI_AUTH_WPA2_PSK}, {"COLEGIO-ADMIN", -61, WIFI_AUTH_WPA2_PSK},
                            {"Invitados", -70, WIFI_AUTH_OPEN}, {"MOVISTAR_4F2A", -82, WIFI_AUTH_WPA2_PSK}};
    n = 4;
    return v;
  }
  String SSID(int i) { int n; return nets(n)[i].ssid; }
  int RSSI(int i) { int n; return nets(n)[i].rssi; }
  wifi_auth_mode_t encryptionType(int i) { int n; return nets(n)[i].enc; }
  void scanDelete() {}
};
extern FakeWiFi WiFi;

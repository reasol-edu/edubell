#pragma once
#include <Arduino.h>

void net_init();
void net_loop();                    // llamar en cada vuelta de loop()
bool net_connected();
void net_connect(const String &ssid, const String &pass);  // guarda y conecta
void net_ip_apply();                // reconecta con la configuración IP de cfg (manual o DHCP)
void net_forget();                  // olvida la red y desconecta
void net_remote_apply();            // aplica la config de acceso remoto (mDNS + web)
void net_scan_start();
int net_scan_state();               // -1 en curso, >=0 nº de redes, -2 sin escaneo
String net_mac();
String net_ip();
String net_mask();
String net_gateway();
String net_dns();
String net_ssid();
int net_rssi();
bool net_connecting();
String net_remote_url();

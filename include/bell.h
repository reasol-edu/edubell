#pragma once
#include <Arduino.h>
#include "model.h"

// Motor del relé: corre en su propia tarea FreeRTOS, de modo que los pulsos y
// patrones de alarma no dependen de la UI ni de operaciones bloqueantes.
void bell_init();
void bell_ring(uint32_t ms);          // pulso (si ya hay uno, queda el más largo)
void bell_hold(bool on);              // timbre inmediato mientras se pulsa
void bell_alarm_start(uint8_t id);    // suspende programa y repite el patrón
void bell_alarm_stop();
// Prueba de un patrón: un solo ciclo, sin suspender el programa. No cuenta como alarma activa y cede ante
// cualquier timbre programado o alarma real. Devuelve false si hay una alarma activa.
bool bell_test_pattern(const std::vector<uint32_t> &steps);
void bell_test_stop();                // detiene la prueba; nunca una alarma real
bool bell_test_active();
uint8_t bell_alarm_active();          // id de alarma activa o 0
bool bell_relay_on();

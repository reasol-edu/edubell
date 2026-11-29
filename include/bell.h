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
uint8_t bell_alarm_active();          // id de alarma activa o 0
bool bell_relay_on();

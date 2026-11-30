// EduBell - gestor de timbres para centros educativos (ESP32-8048S070C, LVGL 9.6)
#include <Arduino.h>
#include <LittleFS.h>
#include <lvgl.h>
#include "board_pins.h"
#include "display.h"
#include "model.h"
#include "bell.h"
#include "scheduler.h"
#include "timeutil.h"
#include "netmgr.h"
#include "ui.h"
#include "version.h"
#include "fw_update.h"

// La UI de LVGL + lambdas + ArduinoJson puede superar los 8 KB por defecto del loopTask.
SET_LOOP_TASK_STACK_SIZE(12 * 1024);

void setup() {
  // Lo primero: relé en reposo (evita que suene el timbre durante el arranque).
  pinMode(PIN_RELAY, OUTPUT);
  digitalWrite(PIN_RELAY, !RELAY_ACTIVE_LEVEL);

  Serial.begin(115200);
  Serial.println("\nEduBell " EDUBELL_VERSION " arrancando…");

  if (!LittleFS.begin(true)) Serial.println("[fs] error montando LittleFS");
  if (!cfg_load()) {
    Serial.println("[cfg] sin configuración válida: valores por defecto");
    cfg_save();
  }

  bell_init();
  time_init();
  time_apply();
  display_init();
  ui::start();
  net_init();
  Serial.printf("[mem] interna libre=%u (max bloque %u)  PSRAM libre=%u\n",
                (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
                (unsigned)heap_caps_get_largest_free_block(MALLOC_CAP_INTERNAL),
                (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
}

void loop() {
  lv_timer_handler();
  ui::tick();
  scheduler_tick();
  net_loop();
  fw_update_service();
  static uint32_t lastMem = 0;
  if (millis() - lastMem > 30000) {
    lastMem = millis();
    Serial.printf("[mem] interna libre=%u mín=%u\n", (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
                  (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL));
  }
  delay(5);
}

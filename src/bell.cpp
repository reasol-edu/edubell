#include "bell.h"
#include "board_pins.h"

static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static uint32_t pulseEnd = 0;
static bool pulseActive = false;
static bool holdOn = false;
static uint32_t holdStart = 0;
static constexpr uint32_t HOLD_MAX_MS = 20000;  // seguridad: el relé nunca queda enclavado por la UI
static uint8_t alarmId = 0;
static uint32_t alarmSteps[MAX_ALARM_STEPS];
static uint8_t alarmN = 0;
static uint8_t alarmIdx = 0;
static uint32_t alarmStepEnd = 0;
static volatile bool relayState = false;

static inline bool reached(uint32_t now, uint32_t t) { return (int32_t)(now - t) >= 0; }

static void set_relay(bool on) {
  relayState = on;
  digitalWrite(PIN_RELAY, on ? RELAY_ACTIVE_LEVEL : !RELAY_ACTIVE_LEVEL);
}

static void engine_task(void *) {
  for (;;) {
    uint32_t now = millis();
    bool out = false;
    portENTER_CRITICAL(&mux);
    if (alarmId) {
      while (reached(now, alarmStepEnd)) {
        alarmIdx = (alarmIdx + 1) % alarmN;
        alarmStepEnd += alarmSteps[alarmIdx];
        if (reached(now, alarmStepEnd)) alarmStepEnd = now + alarmSteps[alarmIdx];
      }
      out = (alarmIdx % 2) == 0;
    } else {
      if (pulseActive && reached(now, pulseEnd)) pulseActive = false;
      if (holdOn && now - holdStart > HOLD_MAX_MS) holdOn = false;
      out = pulseActive || holdOn;
    }
    portEXIT_CRITICAL(&mux);
    if (out != relayState) set_relay(out);
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

void bell_init() {
  set_relay(false);
  xTaskCreatePinnedToCore(engine_task, "bell", 3072, nullptr, configMAX_PRIORITIES - 2, nullptr, 0);
}

void bell_ring(uint32_t ms) {
  uint32_t now = millis();
  portENTER_CRITICAL(&mux);
  if (!pulseActive || (int32_t)((now + ms) - pulseEnd) > 0) pulseEnd = now + ms;
  pulseActive = true;
  portEXIT_CRITICAL(&mux);
}

void bell_hold(bool on) {
  portENTER_CRITICAL(&mux);
  if (on && !holdOn) holdStart = millis();
  holdOn = on;
  portEXIT_CRITICAL(&mux);
}

void bell_alarm_start(uint8_t id) {
  AlarmType *a = find_alarm(id);
  if (!a || a->steps.empty()) return;
  uint8_t n = min((size_t)MAX_ALARM_STEPS, a->steps.size());
  if (n % 2) n--;  // siempre pares (timbre+pausa)
  if (n == 0) return;
  uint32_t now = millis();
  portENTER_CRITICAL(&mux);
  for (uint8_t i = 0; i < n; i++) alarmSteps[i] = max<uint32_t>(a->steps[i], 50);
  alarmN = n;
  alarmIdx = 0;
  alarmStepEnd = now + alarmSteps[0];
  alarmId = id;
  pulseActive = false;
  portEXIT_CRITICAL(&mux);
}

void bell_alarm_stop() {
  portENTER_CRITICAL(&mux);
  alarmId = 0;
  pulseActive = false;
  portEXIT_CRITICAL(&mux);
}

uint8_t bell_alarm_active() { return alarmId; }
bool bell_relay_on() { return relayState; }

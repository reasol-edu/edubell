#include "bell.h"
#include "board_pins.h"

static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
static uint32_t pulseEnd = 0;
static bool pulseActive = false;
static bool holdOn = false;
static uint32_t holdStart = 0;
static constexpr uint32_t HOLD_MAX_MS = 20000;  // seguridad: el relé nunca queda enclavado por la UI
static uint8_t alarmId = 0;
static bool testing = false;  // reproduce el mismo patrón una sola vez (nunca a la vez que alarmId)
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
    if (alarmId || testing) {
      while (reached(now, alarmStepEnd)) {
        alarmIdx = (alarmIdx + 1) % alarmN;
        if (testing && alarmIdx == 0) { testing = false; break; }  // ciclo de prueba terminado
        alarmStepEnd += alarmSteps[alarmIdx];
        if (reached(now, alarmStepEnd)) alarmStepEnd = now + alarmSteps[alarmIdx];
      }
      out = (alarmId || testing) && (alarmIdx % 2) == 0;
    }
    if (!alarmId) {
      if (pulseActive && reached(now, pulseEnd)) pulseActive = false;
      if (holdOn && now - holdStart > HOLD_MAX_MS) holdOn = false;
      out = out || pulseActive || holdOn;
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
  testing = false;  // un timbre de verdad manda sobre la prueba
  portEXIT_CRITICAL(&mux);
}

void bell_hold(bool on) {
  portENTER_CRITICAL(&mux);
  if (on && !holdOn) holdStart = millis();
  holdOn = on;
  portEXIT_CRITICAL(&mux);
}

// Arranca el patrón: como alarma (id) o, con id = 0, como prueba de un ciclo.
static bool pattern_start(const std::vector<uint32_t> &steps, uint8_t id) {
  uint8_t n = min((size_t)MAX_ALARM_STEPS, steps.size());
  if (n % 2) n--;  // siempre pares (timbre+pausa)
  if (n == 0) return false;
  uint32_t now = millis();
  portENTER_CRITICAL(&mux);
  bool ok = id || !alarmId;  // una prueba nunca sustituye a una alarma activa
  if (ok) {
    for (uint8_t i = 0; i < n; i++) alarmSteps[i] = max<uint32_t>(steps[i], 50);
    alarmN = n;
    alarmIdx = 0;
    alarmStepEnd = now + alarmSteps[0];
    alarmId = id;
    testing = id == 0;
    if (id) pulseActive = false;
  }
  portEXIT_CRITICAL(&mux);
  return ok;
}

void bell_alarm_start(uint8_t id) {
  AlarmType *a = find_alarm(id);
  if (a) pattern_start(a->steps, a->id);
}

bool bell_test_pattern(const std::vector<uint32_t> &steps) { return pattern_start(steps, 0); }

void bell_test_stop() {
  portENTER_CRITICAL(&mux);
  testing = false;
  portEXIT_CRITICAL(&mux);
}

bool bell_test_active() { return testing; }

void bell_alarm_stop() {
  portENTER_CRITICAL(&mux);
  alarmId = 0;
  testing = false;
  pulseActive = false;
  portEXIT_CRITICAL(&mux);
}

uint8_t bell_alarm_active() { return alarmId; }
bool bell_relay_on() { return relayState; }

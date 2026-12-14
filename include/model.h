#pragma once
#include <Arduino.h>
#include <vector>

// Todos los elementos se referencian por ID estable (nunca por índice).
struct BellType {
  uint8_t id;
  String name;
  uint32_t durMs;
};

struct Ring {
  uint16_t minute;  // minutos desde 00:00
  uint8_t type;     // id de BellType
};

struct Program {
  uint8_t id;
  String name;
  std::vector<Ring> day[7];  // 0 = lunes ... 6 = domingo
};

struct AlarmType {
  uint8_t id;
  String name;
  // Alterna timbre / pausa: [on, off, on, off, ...] en ms. Se repite indefinidamente.
  std::vector<uint32_t> steps;
};

struct Config {
  String centerName = "Centro educativo";
  uint8_t termStartD = 8, termStartM = 9;   // inicio período lectivo
  uint8_t termEndD = 22, termEndM = 6;      // fin período lectivo
  std::vector<uint16_t> nonSchool;          // mes*100+día, ordenado

  uint8_t tz = 0;       // índice en la tabla de zonas
  bool ntp = true;
  String wifiSsid, wifiPass;
  bool ipManual = false;                    // false = DHCP; los valores se conservan aunque no se usen
  String ipAddr, ipMask, ipGateway, ipDns;

  bool remoteEnabled = false;
  String remoteHost = "edubell";
  String remotePass;

  uint8_t lang = 0;          // 0 = es, 1 = en
  uint8_t activeProgram = 0; // id, 0 = ninguno

  std::vector<BellType> bells;
  std::vector<Program> programs;
  std::vector<AlarmType> alarms;
};

extern Config cfg;
extern uint32_t cfg_rev;  // se incrementa en cada cfg_save()

constexpr int MAX_ALARM_STEPS = 16;

void cfg_defaults();
bool cfg_load();
bool cfg_save();

BellType *find_bell(uint8_t id);
Program *find_program(uint8_t id);
AlarmType *find_alarm(uint8_t id);
Program *active_program();
uint8_t next_id_bell();
uint8_t next_id_program();
uint8_t next_id_alarm();
bool bell_in_use(uint8_t id);
void sort_rings(Program &p);
void sort_nonschool();

# Créditos y licencias de terceros

EduBell se distribuye bajo la **GNU General Public License v3.0** (ver [`LICENSE`](LICENSE)). Usa el siguiente software de terceros, cuyas licencias (MIT, LGPL, Apache 2.0 y OFL) son compatibles con ella:

| Componente | Uso | Licencia |
|---|---|---|
| [LVGL](https://lvgl.io) 9.6 | Interfaz gráfica | MIT |
| [ArduinoJson](https://arduinojson.org) 7 | Persistencia y API web | MIT |
| [Arduino-ESP32](https://github.com/espressif/arduino-esp32) / [ESP-IDF](https://github.com/espressif/esp-idf) (vía [pioarduino](https://github.com/pioarduino/platform-espressif32)) | Plataforma | LGPL 2.1 / Apache 2.0 |
| [mbedtls](https://github.com/Mbed-TLS/mbedtls) (incluido en ESP-IDF) | TLS y SHA-256 de la actualización remota | Apache 2.0 |
| [Open Sans](https://github.com/googlefonts/opensans) | Fuente de la interfaz, incrustada en el firmware (`src/font_ui.c`) | SIL Open Font License 1.1 |
| [MkDocs Material](https://squidfunk.github.io/mkdocs-material/) | Generación del manual (no forma parte del firmware) | MIT |

Los pines y la configuración del panel de la Sunton ESP32-8048S070C se han contrastado con
[rzeldent/platformio-espressif32-sunton](https://github.com/rzeldent/platformio-espressif32-sunton),
[Arduino_GFX](https://github.com/moononournation/Arduino_GFX) y [ESPHome](https://esphome.io).

<p align="center">
  <img src="docs/manual/assets/logo.svg" alt="EduBell" width="88">
</p>

<h1 align="center">EduBell</h1>

<p align="center">
  Gestor de timbres para centros educativos con pantalla táctil
</p>

<p align="center">
  <strong>v1.1.0</strong> &nbsp;·&nbsp;
  <a href="https://reasol-edu.github.io/edubell/">Manual de usuario</a> &nbsp;·&nbsp;
  <a href="CHANGELOG.md">Cambios</a> &nbsp;·&nbsp;
  <a href="https://github.com/reasol-edu/edubell/releases">Descargas</a>
</p>

<p align="center">
  <img src="https://img.shields.io/badge/ESP32--S3-LVGL%209.6-blue" alt="ESP32-S3, LVGL 9.6">
  <img src="https://img.shields.io/badge/PlatformIO-pioarduino-orange" alt="PlatformIO pioarduino">
  <img src="https://img.shields.io/badge/licencia-GPL--3.0-blue" alt="Licencia GPL-3.0">
</p>

---

EduBell hace sonar el timbre de un centro educativo **solo y a la hora exacta**. Se instala junto al timbre, se maneja con su pantalla táctil de 7" (o desde un navegador) y no necesita ordenador, nube ni cuentas. Una salida GPIO controla un relé que activa el timbre.

<p align="center">
  <img src="docs/manual/img/main.png" alt="Pantalla principal" width="48%">
  <img src="docs/manual/img/settings.png" alt="Configuración" width="48%">
</p>

## Qué hace

- **Programas semanales**: para cada día de la semana, a qué horas suena el timbre y de qué tipo («corto», «largo»…). Varios programas (ordinario, exámenes, jornada reducida…), uno en vigor o **ninguno**.
- **Pantalla principal** con la fecha y la hora en grande, cuenta atrás al próximo timbre y una **línea de tiempo** del día que va marcando los timbres ejecutados y los pendientes.
- **Timbre inmediato** manteniendo pulsado un botón.
- **Alarmas** (confinamiento, evacuación…) con un patrón propio de timbre y pausa. Se disparan manteniendo pulsado su botón **5 s**, suspenden el programa y suenan hasta que se detienen.
- **Calendario escolar**: período lectivo y días no lectivos; fuera de ellos no suena nada.
- **Hora por NTP** con horario de verano automático, o a mano. Sin hora fiable no suena ningún timbre programado.
- **WiFi** con búsqueda de redes, IP automática (DHCP) o manual, y **acceso remoto** (`http://nombre.local`, con contraseña) para activar alarmas y **configurar** programas, timbres, alarmas, fecha y hora y centro desde un navegador.
- **Actualización remota**: el aparato consulta las releases de GitHub cuando se lo pides, descarga el binario de su placa y lo instala, verificando TLS, SHA-256, placa y modelo de datos. Se puede elegir versión, también una anterior compatible.
- Interfaz en **español e inglés**.

## Documentación

| Para… | Enlace |
|---|---|
| Usar el aparato | [Manual de usuario](https://reasol-edu.github.io/edubell/) · [PDF](https://reasol-edu.github.io/edubell/edubell-manual.pdf) |
| Instalarlo y conectar el relé | [Instalación](https://reasol-edu.github.io/edubell/11-instalacion.html) |
| Resolver problemas | [Preguntas frecuentes](https://reasol-edu.github.io/edubell/12-faq.html) |
| Actualizar el aparato | [Actualizaciones](https://reasol-edu.github.io/edubell/10-actualizaciones.html) |
| Ver qué ha cambiado | [CHANGELOG](CHANGELOG.md) |

## Hardware

| | |
|---|---|
| Placa | **Sunton ESP32-8048S070C**: ESP32-S3 N16R8 (16 MB flash, 8 MB PSRAM OPI), panel RGB 800×480 y táctil capacitivo GT911 |
| Relé | Módulo de 3,3 V con transistor u optoacoplador en el **GPIO17** (activo en alto), junto a GND y 3,3 V |
| Alimentación | USB-C, 5 V |

> **Cuidado:** el GPIO no puede mover un relé directamente. Si el timbre funciona a 230 V, el cableado de ese lado debe hacerlo personal cualificado. Más detalles en el [anexo de instalación](docs/manual/11-instalacion.md).

Pines, revisiones de la placa y tiempos del panel: [`include/board_pins.h`](include/board_pins.h).

## Compilar y grabar

Requiere [PlatformIO](https://platformio.org) (a menudo fuera del `PATH`: `~/.platformio/penv/bin/pio`). La plataforma pioarduino está **fijada** a una versión concreta (Arduino 3.3.8 / IDF 5.5) en `platformio.ini`.

```bash
pio run                # compila
pio run -t upload      # compila y graba (el USB-C va a un CH340)
pio device monitor     # salida serie a 115200 baudios
```

También puedes **grabar sin compilar** con los binarios de la [release](https://github.com/reasol-edu/edubell/releases): la imagen `completo` se escribe en `0x0` con
[esptool](https://github.com/espressif/esptool) y conserva la configuración guardada.

```bash
esptool --chip esp32s3 write-flash 0x0 edubell-completo_esp32-8048S070C_v1.1.0.bin
```

Las versiones siguientes se instalan **desde el propio aparato** (*Configuración › Actualizaciones*) o desde su web.

La configuración se guarda en `/config.json` (LittleFS) y se crea sola en el primer arranque.

```bash
pio test -e native     # tests de la lógica de actualización y de la IP manual (sin hardware)
```

## Cómo está hecho

```
src/
  main.cpp            arranque y bucle principal
  display.cpp         panel RGB (esp_lcd), táctil GT911 y LVGL
  bell.cpp            motor del relé: tarea propia, pulsos, timbre manual y patrón de alarma
  scheduler.cpp       qué timbres tocan hoy y cuándo disparan
  timeutil.cpp        zonas horarias (POSIX TZ), NTP y hora manual
  model.cpp           programas, tipos de timbre y alarmas (IDs estables)
  model_store.cpp     persistencia JSON en LittleFS
  netmgr.cpp          WiFi, mDNS y servidor web
  webapi.cpp          API REST de configuración y de actualización
  fw_update.cpp       actualización remota desde GitHub (tarea propia)
  ui_updates.cpp      pantalla «Actualizaciones»
  web_page.h          página web embebida
  ui_*.cpp            pantallas: principal, ajustes, programas, timbres/alarmas, WiFi
  i18n.cpp            traducciones (la cadena en español es la clave)
include/ip_logic.h          validación de la IP manual (con tests nativos en test/)
include/fw_update_logic.h   lógica pura de releases (con tests nativos en test/)
include/fw_env_marker.h    marcas de placa y modelo de datos dentro del binario
scripts/git_version.py     versión desde `git describe`
.github/workflows/         CI, publicación de releases y manual
tools/sim/            simulador de la interfaz en el PC
docs/manual/          manual de usuario (MkDocs Material)
```

Algunas decisiones de diseño:

- Los timbres, programas y alarmas se referencian por **ID estable**, nunca por posición.
- El relé lo gobierna una **tarea FreeRTOS** propia: los pulsos y las alarmas no dependen de la interfaz ni de operaciones lentas.
- El heap de LVGL va en **PSRAM** para no agotar la RAM interna.
- Escribir en flash desactiva la caché y desincroniza el panel RGB, así que el panel se **apaga y se recrea** alrededor de cada guardado (y no se guarda si no hay cambios).

### API REST

Todas las rutas exigen autenticación básica (`admin` y la contraseña del acceso remoto). Las `POST` exigen además la cabecera `X-EduBell`.

| Ruta | Método | Función |
|---|---|---|
| `/api/state` | GET | Estado, alarmas disponibles y versión |
| `/api/alarm`, `/api/alarm/stop` | POST | Activar (`?id=`) y detener una alarma |
| `/api/center`, `/api/datetime` | GET / POST | Centro educativo; fecha y hora |
| `/api/bells`, `/api/bell/save`, `/api/bell/delete`, `/api/bell/test` | GET / POST | Tipos de timbre y prueba |
| `/api/alarms`, `/api/alarm/save`, `/api/alarm/delete`, `/api/alarm/test`, `/api/alarm/test/stop` | GET / POST | Definición de alarmas y prueba de un ciclo |
| `/api/programs`, `/api/program/save`, `/api/program/delete`, `/api/program/activate` | GET / POST | Programas |

| `/api/fw/status`, `/api/fw/check`, `/api/fw/install` | GET / POST | Actualización remota (`?tag=` elige versión) |

La WiFi y el acceso remoto solo se configuran en el propio aparato.

## Capturas y manual

Las capturas del manual no se hacen en la placa: [`tools/sim`](tools/sim) compila la interfaz real y LVGL para el PC.

```bash
pip install -r docs/manual/requirements.txt Pillow
pio run              # una vez: descarga LVGL
make screenshots     # regenera docs/manual/img/*.png
make docs-serve      # vista previa del manual en http://127.0.0.1:8000
make docs-pdf        # manual en PDF (necesita pandoc, Node.js y Chrome)
```

Cada push a `main` que toque `docs/` publica el manual (web y PDF) en GitHub Pages ([`docs.yml`](.github/workflows/docs.yml)), y cada release adjunta el PDF.

## Publicar una versión

1. Sube `EDUBELL_VERSION` en [`include/version.h`](include/version.h) y añade su sección `## [X.Y.Z] - fecha` a [`CHANGELOG.md`](CHANGELOG.md).
2. Si cambia el formato de `/config.json`, sube también `DATA_MODEL_VERSION` y migra en `cfg_load()`.
3. Commit, `git tag -a vX.Y.Z -m "EduBell X.Y.Z"` y `git push origin main vX.Y.Z`.

La Action [`build_release.yml`](.github/workflows/build_release.yml) comprueba que etiqueta, `version.h` y CHANGELOG coinciden, pasa los tests, compila y crea la release con los binarios (`edubell_<entorno>_<etiqueta>.bin` para la actualización remota y la imagen `completo`) y las notas tomadas del CHANGELOG. La [CI](.github/workflows/ci.yml) hace lo mismo sin publicar en cada push.

## Limitaciones y seguridad

- Sin RTC: tras un corte de luz hay que esperar al NTP o poner la hora a mano; mientras tanto no suena ningún timbre programado.
- El acceso remoto usa HTTP sin cifrar y está pensado solo para la red local. Las contraseñas se guardan sin cifrar en el aparato.
- Al guardar cambios y al instalar una actualización la pantalla se apaga un instante.
- La actualización remota necesita ~45 KB de RAM interna libre (y un bloque contiguo de 20 KB) para el apretón TLS; si no hay, lo indica y basta reiniciar.

## Licencia y créditos

EduBell se distribuye bajo la **GNU General Public License v3.0** (ver [`LICENSE`](LICENSE)). Créditos y licencias de terceros (LVGL, ArduinoJson, Open Sans…) en [`NOTICE.md`](NOTICE.md).

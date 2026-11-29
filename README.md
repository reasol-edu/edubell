<p align="center">
  <img src="docs/manual/assets/logo.svg" alt="EduBell" width="88">
</p>

<h1 align="center">EduBell</h1>

<p align="center">
  Gestor de timbres para centros educativos con pantalla táctil
</p>

<p align="center">
  <strong>v1.0.0</strong> &nbsp;·&nbsp;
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
- **WiFi** con búsqueda de redes y **acceso remoto** (`http://nombre.local`, con contraseña) para activar alarmas y **configurar** programas, timbres, alarmas, fecha y hora y centro desde un navegador.
- Interfaz en **español e inglés**.

## Documentación

| Para… | Enlace |
|---|---|
| Usar el aparato | [Manual de usuario](https://reasol-edu.github.io/edubell/) |
| Instalarlo y conectar el relé | [Instalación](https://reasol-edu.github.io/edubell/10-instalacion.html) |
| Resolver problemas | [Preguntas frecuentes](https://reasol-edu.github.io/edubell/11-faq.html) |
| Ver qué ha cambiado | [CHANGELOG](CHANGELOG.md) |

## Hardware

| | |
|---|---|
| Placa | **Sunton ESP32-8048S070C**: ESP32-S3 N16R8 (16 MB flash, 8 MB PSRAM OPI), panel RGB 800×480 y táctil capacitivo GT911 |
| Relé | Módulo de 3,3 V con transistor u optoacoplador en el **GPIO17** (activo en alto), junto a GND y 3,3 V |
| Alimentación | USB-C, 5 V |

> **Cuidado:** el GPIO no puede mover un relé directamente. Si el timbre funciona a 230 V, el cableado de ese lado debe hacerlo personal cualificado. Más detalles en el [anexo de instalación](docs/manual/10-instalacion.md).

Pines, revisiones de la placa y tiempos del panel: [`include/board_pins.h`](include/board_pins.h).

## Compilar y grabar

Requiere [PlatformIO](https://platformio.org) (a menudo fuera del `PATH`: `~/.platformio/penv/bin/pio`).

```bash
pio run                # compila
pio run -t upload      # compila y graba (el USB-C va a un CH340)
pio device monitor     # salida serie a 115200 baudios
```

También puedes **grabar sin compilar** con los binarios de la [release](https://github.com/reasol-edu/edubell/releases): la imagen `completo` se escribe en `0x0` con
[esptool](https://github.com/espressif/esptool) y conserva la configuración guardada.

```bash
esptool --chip esp32s3 write-flash 0x0 edubell-v1.0.0-completo.bin
```

La configuración se guarda en `/config.json` (LittleFS) y se crea sola en el primer arranque.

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
  webapi.cpp          API REST de configuración
  web_page.h          página web embebida
  ui_*.cpp            pantallas: principal, ajustes, programas, timbres/alarmas, WiFi
  i18n.cpp            traducciones (la cadena en español es la clave)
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
| `/api/bells`, `/api/bell/save`, `/api/bell/delete` | GET / POST | Tipos de timbre |
| `/api/alarms`, `/api/alarm/save`, `/api/alarm/delete` | GET / POST | Definición de alarmas |
| `/api/programs`, `/api/program/save`, `/api/program/delete`, `/api/program/activate` | GET / POST | Programas |

La WiFi y el acceso remoto solo se configuran en el propio aparato.

## Capturas y manual

Las capturas del manual no se hacen en la placa: [`tools/sim`](tools/sim) compila la interfaz real y LVGL para el PC.

```bash
pip install -r docs/manual/requirements.txt Pillow
pio run              # una vez: descarga LVGL
make screenshots     # regenera docs/manual/img/*.png
make docs-serve      # vista previa del manual en http://127.0.0.1:8000
```

Cada push a `main` que toque `docs/` publica el manual en GitHub Pages ([`docs.yml`](.github/workflows/docs.yml)).

## Limitaciones y seguridad

- Sin RTC: tras un corte de luz hay que esperar al NTP o poner la hora a mano; mientras tanto no suena ningún timbre programado.
- El acceso remoto usa HTTP sin cifrar y está pensado solo para la red local. Las contraseñas se guardan sin cifrar en el aparato.
- Al guardar cambios la pantalla se apaga un instante.

## Licencia y créditos

EduBell se distribuye bajo la **GNU General Public License v3.0** (ver [`LICENSE`](LICENSE)). Créditos y licencias de terceros (LVGL, ArduinoJson, Open Sans…) en [`NOTICE.md`](NOTICE.md).

# Registro de cambios

Todos los cambios relevantes del proyecto. El formato sigue [Keep a Changelog](https://keepachangelog.com/es-ES/1.1.0/)
y las versiones, [SemVer](https://semver.org/lang/es/).

## [Unreleased]

## [1.2.0] - 2026-12-22

### Added

- **Importar días no lectivos desde un CSV** en la pestaña *Centro* de la web: añade a la lista las fechas (DD/MM/AAAA) de la columna «Fecha» e ignora las demás.
- **Vaciar la lista de días no lectivos** de una vez desde la pestaña *Centro* de la web, por ejemplo antes de importar el calendario de un curso nuevo.

## [1.1.1] - 2026-12-14

### Changed

- **Orden de los servidores de hora**: primero `pool.ntp.org`, después el servidor local de los centros de la Junta de Andalucía (`c0`) y por último `time.google.com`. Donde el NTP externo esté bloqueado, la hora tarda unos 15 s más en obtenerse.

## [1.1.0] - 2026-12-14

### Added

- **Prueba de alarmas**: botón en el editor de cada alarma que hace sonar **un solo ciclo** del patrón, con opción de detenerlo. No cuenta como alarma activa ni suspende el programa, y se corta si llega un timbre programado o se dispara una alarma.
- **Pruebas desde el navegador**: botones para probar cada tipo de timbre y cada alarma (`/api/bell/test`, `/api/alarm/test`), con los valores que haya en el formulario aunque no se hayan guardado.
- **Latido en los botones de alarma**: mientras se mantienen pulsados, el color late de rojo a ámbar una vez por segundo, al compás de la cuenta atrás.
- **Configuración IP manual**: dirección, máscara de subred, puerta de enlace y DNS en *Configuración › WiFi › Configuración IP*, con teclado numérico y comprobación de los datos antes de aplicarlos. Por defecto se sigue usando DHCP. Al olvidar la red o conectarse a otra se vuelve a DHCP.

### Fixed

- Al soltar un botón de alarma y volver a pulsarlo, la cuenta atrás podía tardar un segundo en aparecer.

## [1.0.1] - 2026-12-14

### Fixed

- **Hora en la red de los centros de la Junta de Andalucía**: si el cortafuegos bloquea el NTP externo, el aparato no se ponía en hora y no sonaban los timbres programados. Ahora se prueba primero el servidor NTP local (`c0`) y, si no existe o no responde, `pool.ntp.org` y `time.google.com`. No hay que configurar nada. Aún no se ha probado en la red de un centro.

## [1.0.0] - 2026-11-30

Primera versión estable, probada en la placa Sunton ESP32-8048S070C (ESP32-S3 N16R8, panel RGB 800×480 y táctil GT911).

### Added

- Gestor de timbres con LVGL 9.6: una salida GPIO (GPIO17, activa en alto) controla un relé que activa el timbre del centro.
- **Pantalla principal**: nombre del centro, fecha con día de la semana y hora en grande, cuenta atrás al próximo timbre, línea de tiempo del día (ejecutados, pendientes y siguiente en colores distintos) y aviso del motivo cuando no hay timbres (día no lectivo, fuera del período lectivo, sin programa u hora sin configurar).
- **Timbre inmediato** que suena mientras se mantiene pulsado (con corte de seguridad a los 20 s).
- **Alarmas** con patrón de timbre y pausa que se repite sin parar y suspende el programa. Se disparan manteniendo pulsado su botón 5 s (con cuenta atrás en el texto), se detienen con confirmación y muestran un icono de campana que sigue al relé.
- **Programas**: varios programas semanales con timbres por día de la semana, selector de hora con ruedas, propuesta automática de la hora siguiente, copia de un día a otros y opción «Ninguno» para no activar ninguno.
- **Tipos de timbre** con nombre y duración (de 0,1 a 60 s) y botón de prueba.
- **Fecha y hora**: zona horaria en desplegable (por defecto Europa/Madrid) con horario de verano automático, sincronización NTP opcional y ajuste manual.
- **Centro educativo**: nombre, inicio y fin del período lectivo (día y mes), días no lectivos e idioma (español e inglés).
- **WiFi**: búsqueda de redes, contraseña opcional, dirección MAC, IP, máscara, puerta de enlace, DNS y potencia de señal, con reconexión automática.
- **Acceso remoto**: contraseña y nombre mDNS (`nombre.local`) para acceder desde la red local con un navegador.
- **Configuración desde el navegador** de programas, timbres, alarmas, fecha y hora y centro, y activación y parada de alarmas (API REST en `src/webapi.cpp`). Exige contraseña y una cabecera anti-CSRF en las operaciones que modifican datos.
- **Actualización remota**: el aparato consulta las releases de GitHub (solo cuando se le pide), muestra las versiones publicadas y descarga e instala el binario de su placa. Se puede elegir versión, también una anterior compatible. Disponible en la pantalla (*Configuración › Actualizaciones*) y en la web de acceso remoto (pestaña *Actualizaciones*, `/api/fw/*`).
- Verificaciones de la descarga: TLS con raíces de confianza embebidas, SHA-256 contra el que publica GitHub, marca de placa dentro del binario (rechaza el de otra placa) y marca del modelo de datos (impide bajar a una versión que no sabría leer la configuración guardada).
- Teclado en pantalla con ñ y vocales con tilde, y fuente TTF incrustada con soporte de acentos.
- Configuración persistente en un JSON en LittleFS, con escritura atómica y sin tocar la flash si no hay cambios.
- Versión del firmware tomada de `git describe` (`scripts/git_version.py`) y mostrada en la pantalla, en el arranque y en la web.
- GitHub Actions: **CI** (tests nativos y compilación de cada entorno, con informe de tamaño) y **publicación de releases** al subir una etiqueta `v*`, con comprobación de que etiqueta, `include/version.h` y `CHANGELOG.md` coinciden, binarios `edubell_<entorno>_<etiqueta>.bin` y notas tomadas del CHANGELOG. Basadas en las del proyecto DeyeRT. La plataforma pioarduino está fijada a una versión concreta.
- Tests nativos (`pio test -e native`) de la lógica de actualización: versiones, selección del binario, lista de releases, marcas de placa y modelo, SHA-256.
- Simulador de la interfaz en el PC (`tools/sim`) para generar capturas sin placa.
- Manual de usuario (`docs/manual/`) con MkDocs Material, publicado en GitHub Pages por la Action `docs.yml`, y en **PDF** (pandoc + Paged.js, `make docs-pdf`), que se publica junto a la web y se adjunta a cada release.
- Licencia **GNU GPL v3** (`LICENSE`).

### Security

- Los timbres programados no suenan mientras no haya una hora fiable (NTP o manual), porque la placa no tiene RTC.
- El relé arranca en reposo y lo gobierna una tarea propia, independiente de la interfaz.
- La contraseña es obligatoria para activar el acceso remoto, que solo funciona en la red local y sin cifrar (HTTP).
- La actualización descarga la imagen entera a PSRAM y la verifica antes de tocar la flash; si algo falla, no se modifica el firmware instalado. Se rechaza mientras hay una alarma activa.

### Notes

- Las contraseñas de la WiFi y del acceso remoto se guardan sin cifrar en la memoria del aparato.
- Al guardar cambios y al instalar una actualización la pantalla se apaga un instante: la escritura en flash desincroniza el panel RGB y se recrea después.
- La actualización remota necesita ~45 KB de RAM interna libre (y un bloque contiguo de 20 KB) para el apretón TLS; para dejarla, LVGL usa un solo búfer de dibujo. Aún no se ha probado con una release real en la placa.
- Los créditos de terceros están en [`NOTICE.md`](NOTICE.md).

[Unreleased]: https://github.com/reasol-edu/edubell/compare/v1.2.0...HEAD
[1.2.0]: https://github.com/reasol-edu/edubell/compare/v1.1.1...v1.2.0
[1.1.1]: https://github.com/reasol-edu/edubell/compare/v1.1.0...v1.1.1
[1.1.0]: https://github.com/reasol-edu/edubell/compare/v1.0.1...v1.1.0
[1.0.1]: https://github.com/reasol-edu/edubell/compare/v1.0.0...v1.0.1
[1.0.0]: https://github.com/reasol-edu/edubell/releases/tag/v1.0.0

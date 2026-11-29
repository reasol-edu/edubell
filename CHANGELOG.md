# Registro de cambios

Todos los cambios relevantes del proyecto. El formato sigue [Keep a Changelog](https://keepachangelog.com/es-ES/1.1.0/)
y las versiones, [SemVer](https://semver.org/lang/es/).

## [Sin publicar]

## [1.0.0] - 2026-11-30

Primera versión estable, probada en la placa Sunton ESP32-8048S070C (ESP32-S3 N16R8, panel RGB 800×480 y táctil GT911).

### Añadido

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
- Teclado en pantalla con ñ y vocales con tilde, y fuente TTF incrustada con soporte de acentos.
- Configuración persistente en un JSON en LittleFS, con escritura atómica y sin tocar la flash si no hay cambios.
- Simulador de la interfaz en el PC (`tools/sim`) para generar capturas sin placa.
- Manual de usuario (`docs/manual/`) con MkDocs Material, publicado en GitHub Pages por la Action `docs.yml`.

### Seguridad

- Los timbres programados no suenan mientras no haya una hora fiable (NTP o manual), porque la placa no tiene RTC.
- El relé arranca en reposo y lo gobierna una tarea propia, independiente de la interfaz.
- La contraseña es obligatoria para activar el acceso remoto, que solo funciona en la red local y sin cifrar (HTTP).

### Notas

- Las contraseñas de la WiFi y del acceso remoto se guardan sin cifrar en la memoria del aparato.
- Al guardar cambios la pantalla se apaga un instante: la escritura en flash desincroniza el panel RGB y se recrea después.
- No se incluye licencia del proyecto todavía; los créditos de terceros están en [`NOTICE.md`](NOTICE.md).

[Sin publicar]: https://github.com/reasol-edu/edubell/compare/v1.0.0...HEAD
[1.0.0]: https://github.com/reasol-edu/edubell/releases/tag/v1.0.0

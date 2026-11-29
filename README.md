# EduBell

Gestor de timbres para centros educativos con la **Sunton ESP32-8048S070C** (ESP32-S3, pantalla táctil de 7" 800×480) y **LVGL 9.6**. Una salida GPIO controla un relé que activa el timbre del centro.

- Programas semanales con varios tipos de timbre y de alarma.
- Pantalla principal con línea de tiempo del día, cuenta atrás, timbre inmediato y alarmas.
- Hora por NTP con horario de verano automático y WiFi.
- Acceso remoto (mDNS + contraseña) con web para activar alarmas y configurar programas, timbres, alarmas, fecha/hora y centro (API REST en `src/webapi.cpp`).
- Interfaz en español e inglés.

## Documentación

El **manual de usuario** está en [`docs/manual/`](docs/manual/index.md) y se publica con GitHub Pages (workflow [`docs.yml`](.github/workflows/docs.yml)).

```bash
pip install -r docs/manual/requirements.txt Pillow
pio run              # una vez: descarga LVGL
make screenshots     # capturas con el simulador del PC (tools/sim), sin placa
make docs-serve      # previsualización en http://127.0.0.1:8000
```

Para activar Pages: en GitHub, *Settings › Pages › Source: GitHub Actions*.

## Firmware

```bash
pio run -t upload
pio device monitor
```

Pines, relé y revisiones de placa: [`include/board_pins.h`](include/board_pins.h).

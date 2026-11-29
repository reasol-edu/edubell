# Anexo: instalación y conexión del timbre

Este capítulo es para quien instala el aparato.

## Material

- **Sunton ESP32-8048S070C**: placa con pantalla táctil de 7" (800×480), ESP32-S3 con 16 MB de flash y 8 MB de PSRAM.
- Un **módulo de relé** de 3,3 V con optoacoplador o transistor.
- Alimentación USB-C de 5 V.

## Conexión del relé

La salida que activa el timbre es el **GPIO17**, disponible en los conectores de 4 pines de la placa (junto a GND y 3,3 V).

| Placa | Módulo de relé |
|---|---|
| IO17 | IN |
| GND | GND |
| 3,3 V | VCC (si es de 3,3 V) |

El relé trabaja **activo en nivel alto**: IO17 a 1 = timbre sonando. Se puede cambiar en `include/board_pins.h` (`RELAY_ACTIVE_LEVEL`, `PIN_RELAY`).

!!! danger "Cuidado con la tensión del timbre"
    El GPIO de la placa **no puede mover un relé directamente**: usa un módulo con transistor u optoacoplador. Si el timbre funciona a **230 V**, el cableado del lado del timbre lo debe hacer **personal cualificado**. El contacto del relé se conecta **en serie con el timbre**, como un pulsador (contactos COM y NO).

Al encender, la salida arranca en reposo, así que el timbre no suena al reiniciar.

## Compilar y cargar el firmware

El proyecto usa **PlatformIO** con la plataforma *pioarduino* y **LVGL 9.6**.

```bash
pio run               # compilar
pio run -t upload     # compilar y grabar
pio device monitor    # ver la salida serie (115200 baudios)
```

El USB-C de la placa va a un chip CH340 (puerto serie). La configuración se guarda en un fichero JSON en la memoria interna (LittleFS) y se crea sola en el primer arranque.

## Si los colores salen cambiados

Según la revisión de la placa, el rojo y el azul pueden salir intercambiados. Está resuelto en `include/board_pins.h`: añade `-DBOARD_RGB_SUNTON` en `build_flags` de `platformio.ini` para usar el otro mapeo.

## Regenerar este manual

Las capturas de este manual **no se hacen en la placa**: se generan con un simulador que ejecuta la interfaz real en el PC.

```bash
pip install -r docs/manual/requirements.txt Pillow
pio run                 # una vez, para descargar LVGL
make screenshots        # regenera docs/manual/img/*.png
make docs-serve         # previsualiza en http://127.0.0.1:8000
```

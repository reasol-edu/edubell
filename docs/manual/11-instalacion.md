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

## Grabar el firmware

### Sin compilar (recomendado)

Descarga de la [página de versiones](https://github.com/reasol-edu/edubell/releases) la imagen completa `edubell-completo_esp32-8048S070C_vX.Y.Z.bin` y grábala con [esptool](https://github.com/espressif/esptool):

```bash
esptool --chip esp32s3 write-flash 0x0 edubell-completo_esp32-8048S070C_v1.0.0.bin
```

La imagen `completo` incluye el cargador, la tabla de particiones y la aplicación, y **conserva la configuración guardada**. Para actualizar solo la aplicación, graba `edubell_esp32-8048S070C_vX.Y.Z.bin` en `0x10000`. Las versiones siguientes se pueden instalar [desde el propio aparato](10-actualizaciones.md).

### Compilando

El proyecto usa **PlatformIO** con la plataforma *pioarduino* y **LVGL 9.6**.

```bash
pio run               # compilar
pio run -t upload     # compilar y grabar
pio device monitor    # ver la salida serie (115200 baudios)
```

El USB-C de la placa va a un chip CH340 (puerto serie). La configuración se guarda en un fichero JSON en la memoria interna (LittleFS) y se crea sola en el primer arranque. La versión se muestra al final de la pantalla de configuración y en el arranque por el puerto serie.

## Si los colores salen cambiados

Según la revisión de la placa, el rojo y el azul pueden salir intercambiados. Está resuelto en `include/board_pins.h`: añade `-DBOARD_RGB_SUNTON` en `build_flags` de `platformio.ini` para usar el otro mapeo.

## Si la imagen parpadea o tiene rayas

La frecuencia de refresco del panel se ajusta en `include/board_pins.h` (`LCD_PCLK_HZ`, por defecto 20 MHz, unos 43 fotogramas por segundo). Si ves **rayas o ruido**, prueba `16000000`. Un valor demasiado bajo (12,5 MHz, el de otros proyectos) puede provocar **parpadeo**.

## Regenerar este manual

Las capturas de este manual **no se hacen en la placa**: se generan con un simulador que ejecuta la interfaz real en el PC.

```bash
pip install -r docs/manual/requirements.txt Pillow
pio run                 # una vez, para descargar LVGL
make screenshots        # regenera docs/manual/img/*.png
make docs-serve         # previsualiza en http://127.0.0.1:8000
make docs-pdf           # genera el PDF (necesita pandoc, Node.js y Chrome)
```

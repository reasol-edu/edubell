#pragma once
// Pines de la Sunton ESP32-8048S070C.
// Fuente: rzeldent/platformio-espressif32-sunton (esp32-8048S070C.json) y
// esquemático ESP32-8048S070-MCU-V1.1 (conectores P2..P5).
// Nota: existen revisiones de placa (v1.1 / v1.3) con el mapeo R/B intercambiado.
// En una prueba en placa real, con el mapeo del JSON de Sunton los colores salían
// con R/B invertidos, así que por defecto se usa el mapeo de Arduino_GFX. Define
// BOARD_RGB_SUNTON para volver al otro.
// Frecuencia de refresco = PCLK / (htotal * vtotal). Con 12,5 MHz y los márgenes del JSON de
// Sunton (htotal 1056, vtotal 525) eran solo ~22 Hz: el LCD (inversión por fotograma) parpadea,
// sobre todo en fondos oscuros uniformes. Además 12,5 MHz no divide exacto los 160 MHz del PLL
// (divisor fraccionario = jitter). 20 MHz sí (160/8) y con márgenes mínimos da ~43 Hz.
// ST7262: htotal 862..1200, vtotal 510..650. Si aparecen rayas, prueba 16000000 (160/10, ~35 Hz).
#define LCD_PCLK_HZ 20000000
#define LCD_HSYNC_PW 30
#define LCD_HSYNC_BP 16
#define LCD_HSYNC_FP 40
#define LCD_VSYNC_PW 13
#define LCD_VSYNC_BP 10
#define LCD_VSYNC_FP 22
#define LCD_BOUNCE_LINES 20       // líneas del bounce buffer (800*N px; N divide a 480)

// ---- Panel RGB (ST7262, 16 bits RGB565) ----
#define PIN_LCD_HSYNC 39
#define PIN_LCD_VSYNC 40
#define PIN_LCD_DE    41
#define PIN_LCD_PCLK  42
#define PIN_LCD_BL    2

#ifdef BOARD_RGB_SUNTON
// {B0..B4, G0..G5, R0..R4}  (orden de data_gpio_nums: bit0 = B0)
#define LCD_DATA_PINS { 14, 21, 47, 48, 45,   9, 46, 3, 8, 16, 1,   15, 7, 6, 5, 4 }
#else
#define LCD_DATA_PINS { 15, 7, 6, 5, 4,   9, 46, 3, 8, 16, 1,   14, 21, 47, 48, 45 }
#endif

#define LCD_H_RES 800
#define LCD_V_RES 480

// ---- Touch GT911 (I2C) ----
#define PIN_TOUCH_SDA 19
#define PIN_TOUCH_SCL 20
#define PIN_TOUCH_RST 38
#define PIN_TOUCH_INT 18

// ---- Relé del timbre ----
// GPIO17: libre en los conectores P3/P4/P5 (IO17/IO18; IO18 es INT del touch).
// Es un pin sin función de strapping. Se fuerza a inactivo lo primero en setup().
#ifndef PIN_RELAY
#define PIN_RELAY 17
#endif
#ifndef RELAY_ACTIVE_LEVEL
#define RELAY_ACTIVE_LEVEL HIGH
#endif

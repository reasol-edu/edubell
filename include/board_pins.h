#pragma once
// Pines de la Sunton ESP32-8048S070C.
// Fuente: rzeldent/platformio-espressif32-sunton (esp32-8048S070C.json) y
// esquemático ESP32-8048S070-MCU-V1.1 (conectores P2..P5).
// Nota: existen revisiones de placa (v1.1 / v1.3) con el mapeo R/B intercambiado.
// Si en pantalla el rojo y el azul salen cambiados, define BOARD_RGB_SWAP_RB.

// ---- Panel RGB (ST7262, 16 bits RGB565) ----
#define PIN_LCD_HSYNC 39
#define PIN_LCD_VSYNC 40
#define PIN_LCD_DE    41
#define PIN_LCD_PCLK  42
#define PIN_LCD_BL    2

#ifndef BOARD_RGB_SWAP_RB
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

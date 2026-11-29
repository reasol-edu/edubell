#include <Arduino.h>
#include <Wire.h>
#include <lvgl.h>
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_rgb.h"
#include "board_pins.h"
#include "display.h"

static esp_lcd_panel_handle_t s_panel = nullptr;
static lv_display_t *s_disp = nullptr;

// ---------------------------------------------------------------- panel
static void panel_init() {
  esp_lcd_rgb_panel_config_t cfg = {};
  cfg.clk_src = LCD_CLK_SRC_DEFAULT;
  cfg.timings.pclk_hz = 12500000;
  cfg.timings.h_res = LCD_H_RES;
  cfg.timings.v_res = LCD_V_RES;
  cfg.timings.hsync_pulse_width = 30;
  cfg.timings.hsync_back_porch = 16;
  cfg.timings.hsync_front_porch = 210;
  cfg.timings.vsync_pulse_width = 13;
  cfg.timings.vsync_back_porch = 10;
  cfg.timings.vsync_front_porch = 22;
  cfg.timings.flags.hsync_idle_low = 1;
  cfg.timings.flags.vsync_idle_low = 1;
  cfg.timings.flags.de_idle_high = 0;
  cfg.timings.flags.pclk_active_neg = 1;
  cfg.timings.flags.pclk_idle_high = 0;
  cfg.data_width = 16;
  cfg.bits_per_pixel = 16;
  cfg.num_fbs = 1;
  // Bounce buffer: el DMA lee de SRAM y no compite con la PSRAM
  // (evita desplazamientos de imagen cuando hay escrituras en flash/WiFi).
  cfg.bounce_buffer_size_px = LCD_H_RES * 10;
  cfg.hsync_gpio_num = PIN_LCD_HSYNC;
  cfg.vsync_gpio_num = PIN_LCD_VSYNC;
  cfg.de_gpio_num = PIN_LCD_DE;
  cfg.pclk_gpio_num = PIN_LCD_PCLK;
  cfg.disp_gpio_num = -1;
  const int pins[16] = LCD_DATA_PINS;
  for (int i = 0; i < 16; i++) cfg.data_gpio_nums[i] = pins[i];
  cfg.flags.fb_in_psram = 1;
  cfg.flags.bb_invalidate_cache = 0;

  ESP_ERROR_CHECK(esp_lcd_new_rgb_panel(&cfg, &s_panel));
  ESP_ERROR_CHECK(esp_lcd_panel_reset(s_panel));
  ESP_ERROR_CHECK(esp_lcd_panel_init(s_panel));
}

void display_set_backlight(uint8_t percent) {
  if (percent > 100) percent = 100;
  ledcWrite(PIN_LCD_BL, (uint32_t)percent * 255 / 100);
}

// ---------------------------------------------------------------- touch GT911
#define GT911_REG_STATUS 0x814E
#define GT911_REG_POINT1 0x8150
static uint8_t s_gt_addr = 0x5D;
static bool s_touch_ok = false;

static bool gt_read(uint16_t reg, uint8_t *buf, size_t len) {
  Wire.beginTransmission(s_gt_addr);
  Wire.write(reg >> 8);
  Wire.write(reg & 0xFF);
  if (Wire.endTransmission(false) != 0) return false;
  if (Wire.requestFrom((int)s_gt_addr, (int)len) != (int)len) return false;
  for (size_t i = 0; i < len; i++) buf[i] = Wire.read();
  return true;
}

static void gt_write8(uint16_t reg, uint8_t v) {
  Wire.beginTransmission(s_gt_addr);
  Wire.write(reg >> 8);
  Wire.write(reg & 0xFF);
  Wire.write(v);
  Wire.endTransmission();
}

static bool probe(uint8_t a) {
  Wire.beginTransmission(a);
  return Wire.endTransmission() == 0;
}

static void touch_init() {
  // Secuencia de reset con INT alto => dirección 0x5D.
  pinMode(PIN_TOUCH_INT, OUTPUT);
  pinMode(PIN_TOUCH_RST, OUTPUT);
  digitalWrite(PIN_TOUCH_INT, HIGH);
  digitalWrite(PIN_TOUCH_RST, LOW);
  delay(10);
  digitalWrite(PIN_TOUCH_RST, HIGH);
  delay(10);
  pinMode(PIN_TOUCH_INT, INPUT);
  delay(50);
  Wire.begin(PIN_TOUCH_SDA, PIN_TOUCH_SCL, 400000);
  Wire.setTimeOut(20);
  if (probe(0x5D)) s_gt_addr = 0x5D;
  else if (probe(0x14)) s_gt_addr = 0x14;
  else { Serial.println("[touch] GT911 no encontrado"); return; }
  s_touch_ok = true;
  Serial.printf("[touch] GT911 en 0x%02X\n", s_gt_addr);
}

static void touch_read_cb(lv_indev_t *, lv_indev_data_t *data) {
  // El GT911 sólo marca "dato nuevo" (bit 7) ~cada 10 ms. Si no hay dato nuevo se
  // mantiene el estado anterior; si no, las pulsaciones largas (timbre, alarmas) se cortarían.
  static int16_t lx = 0, ly = 0;
  static bool pressed = false;
  static uint8_t errs = 0;
  if (s_touch_ok) {
    uint8_t st = 0;
    if (!gt_read(GT911_REG_STATUS, &st, 1)) {
      if (++errs >= 5) pressed = false;  // I2C caído: no dejar un dedo "pegado"
    } else if (errs = 0, (st & 0x80)) {
      uint8_t n = st & 0x0F;
      if (n > 0 && n <= 5) {
        uint8_t p[8];
        if (gt_read(GT911_REG_POINT1, p, 8)) {
          lx = constrain(p[1] | (p[2] << 8), 0, LCD_H_RES - 1);
          ly = constrain(p[3] | (p[4] << 8), 0, LCD_V_RES - 1);
          pressed = true;
        }
      } else {
        pressed = false;
      }
      gt_write8(GT911_REG_STATUS, 0);
    }
  }
  data->point.x = lx;
  data->point.y = ly;
  data->state = pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
}

// ---------------------------------------------------------------- LVGL
static void flush_cb(lv_display_t *disp, const lv_area_t *a, uint8_t *px) {
  esp_lcd_panel_draw_bitmap(s_panel, a->x1, a->y1, a->x2 + 1, a->y2 + 1, px);
  lv_display_flush_ready(disp);
}

void display_init() {
  ledcAttach(PIN_LCD_BL, 5000, 8);
  display_set_backlight(0);
  panel_init();
  touch_init();

  lv_init();
  lv_tick_set_cb([]() -> uint32_t { return millis(); });

  s_disp = lv_display_create(LCD_H_RES, LCD_V_RES);
  lv_display_set_color_format(s_disp, LV_COLOR_FORMAT_RGB565);
  lv_display_set_flush_cb(s_disp, flush_cb);
  const size_t lines = 30;
  const size_t bytes = LCD_H_RES * lines * 2;
  void *b1 = heap_caps_malloc(bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  void *b2 = heap_caps_malloc(bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  lv_display_set_buffers(s_disp, b1, b2, bytes, LV_DISPLAY_RENDER_MODE_PARTIAL);

  lv_indev_t *in = lv_indev_create();
  lv_indev_set_type(in, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(in, touch_read_cb);

  display_set_backlight(100);
}

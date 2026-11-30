#include <Arduino.h>
#include <Wire.h>
#include <lvgl.h>
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_rgb.h"
#include "board_pins.h"
#include "display.h"

static esp_lcd_panel_handle_t s_panel = nullptr;
static uint8_t s_bl = 100;   // último brillo pedido (se restaura tras una escritura en flash)
static lv_display_t *s_disp = nullptr;

// ---------------------------------------------------------------- panel
static esp_err_t panel_init() {
  esp_lcd_rgb_panel_config_t cfg = {};
  cfg.clk_src = LCD_CLK_SRC_DEFAULT;
  cfg.timings.pclk_hz = LCD_PCLK_HZ;
  cfg.timings.h_res = LCD_H_RES;
  cfg.timings.v_res = LCD_V_RES;
  cfg.timings.hsync_pulse_width = LCD_HSYNC_PW;
  cfg.timings.hsync_back_porch = LCD_HSYNC_BP;
  cfg.timings.hsync_front_porch = LCD_HSYNC_FP;
  cfg.timings.vsync_pulse_width = LCD_VSYNC_PW;
  cfg.timings.vsync_back_porch = LCD_VSYNC_BP;
  cfg.timings.vsync_front_porch = LCD_VSYNC_FP;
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
  cfg.bounce_buffer_size_px = LCD_H_RES * LCD_BOUNCE_LINES;
  cfg.dma_burst_size = 64;
  cfg.hsync_gpio_num = PIN_LCD_HSYNC;
  cfg.vsync_gpio_num = PIN_LCD_VSYNC;
  cfg.de_gpio_num = PIN_LCD_DE;
  cfg.pclk_gpio_num = PIN_LCD_PCLK;
  cfg.disp_gpio_num = -1;
  const int pins[16] = LCD_DATA_PINS;
  for (int i = 0; i < 16; i++) cfg.data_gpio_nums[i] = pins[i];
  cfg.flags.fb_in_psram = 1;
  cfg.flags.bb_invalidate_cache = 0;

  esp_err_t e = esp_lcd_new_rgb_panel(&cfg, &s_panel);
  if (e == ESP_OK) e = esp_lcd_panel_reset(s_panel);
  if (e == ESP_OK) e = esp_lcd_panel_init(s_panel);
  if (e != ESP_OK && s_panel) { esp_lcd_panel_del(s_panel); s_panel = nullptr; }
  return e;
}

void display_set_backlight(uint8_t percent) {
  if (percent > 100) percent = 100;
  if (percent > 0) s_bl = percent;
  ledcWrite(PIN_LCD_BL, (uint32_t)percent * 255 / 100);
}

static bool s_ready = false;

bool display_suspend() {
  if (!s_ready || !s_panel) return false;
  ledcWrite(PIN_LCD_BL, 0);
  esp_lcd_panel_del(s_panel);
  s_panel = nullptr;
  return true;
}

void display_resume(bool wasSuspended) {
  if (!wasSuspended) return;
  esp_err_t e = ESP_FAIL;
  for (int i = 0; i < 3 && e != ESP_OK; i++) {
    e = panel_init();
    if (e != ESP_OK) delay(50);
  }
  if (e != ESP_OK) {   // sin memoria para recrear el panel: reinicio limpio en lugar de quedarse sin pantalla
    Serial.printf("[display] no se pudo recrear el panel (%d): reiniciando\n", (int)e);
    delay(100);
    ESP.restart();
  }
  // Repintar todo (el framebuffer nuevo está vacío) y encender cuando ya se haya dibujado.
  lv_obj_invalidate(lv_screen_active());
  lv_obj_invalidate(lv_layer_top());
  lv_timer_t *t = lv_timer_create([](lv_timer_t *) { display_set_backlight(s_bl); }, 350, nullptr);
  lv_timer_set_repeat_count(t, 1);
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

// Reset del GT911: el nivel de INT durante el flanco de subida de RST fija la
// dirección I2C (INT bajo => 0x5D, INT alto => 0x14).
static void gt_reset(bool intHigh) {
  pinMode(PIN_TOUCH_INT, OUTPUT);
  pinMode(PIN_TOUCH_RST, OUTPUT);
  digitalWrite(PIN_TOUCH_INT, LOW);
  digitalWrite(PIN_TOUCH_RST, LOW);
  delay(11);
  digitalWrite(PIN_TOUCH_INT, intHigh ? HIGH : LOW);
  delayMicroseconds(200);
  digitalWrite(PIN_TOUCH_RST, HIGH);
  delay(6);
  pinMode(PIN_TOUCH_INT, OUTPUT);
  digitalWrite(PIN_TOUCH_INT, LOW);
  delay(55);
  pinMode(PIN_TOUCH_INT, INPUT);
  delay(50);
}

static bool touch_try_init() {
  Wire.begin(PIN_TOUCH_SDA, PIN_TOUCH_SCL, 400000);
  Wire.setTimeOut(20);
  const bool seq[2] = {false, true};
  for (int i = 0; i < 2; i++) {
    gt_reset(seq[i]);
    static const uint8_t addrs[2] = {0x5D, 0x14};
    for (uint8_t a : addrs) {
      if (!probe(a)) continue;
      s_gt_addr = a;
      uint8_t id[4] = {0};
      gt_read(0x8140, id, 4);
      Serial.printf("[touch] GT911 en 0x%02X, id=%c%c%c%c\n", a, id[0] ? id[0] : '?', id[1] ? id[1] : '?',
                    id[2] ? id[2] : '?', id[3] ? id[3] : '?');
      s_touch_ok = true;
      return true;
    }
  }
  // Diagnóstico: escáner del bus
  Serial.printf("[touch] GT911 no responde (SDA=%d SCL=%d RST=%d INT=%d). Escaneando I2C:", PIN_TOUCH_SDA,
                PIN_TOUCH_SCL, PIN_TOUCH_RST, PIN_TOUCH_INT);
  int n = 0;
  for (uint8_t a = 1; a < 127; a++)
    if (probe(a)) { Serial.printf(" 0x%02X", a); n++; }
  Serial.println(n ? "" : " (nada)");
  return false;
}

static void touch_init() { touch_try_init(); }

static void touch_read_cb(lv_indev_t *, lv_indev_data_t *data) {
  // El GT911 sólo marca "dato nuevo" (bit 7) ~cada 10 ms. Si no hay dato nuevo se
  // mantiene el estado anterior; si no, las pulsaciones largas (timbre, alarmas) se cortarían.
  static int16_t lx = 0, ly = 0;
  static bool pressed = false;
  static uint8_t errs = 0;
  static uint32_t lastTry = 0;
  if (!s_touch_ok && millis() - lastTry > 3000) {
    lastTry = millis();
    touch_try_init();
  }
  if (s_touch_ok) {
    uint8_t st = 0;
    if (!gt_read(GT911_REG_STATUS, &st, 1)) {
      if (++errs >= 5) pressed = false;  // I2C caído: no dejar un dedo "pegado"
    } else if (errs = 0, (st & 0x80)) {
      uint8_t n = st & 0x0F;
      if (n > 0 && n <= 5) {
        uint8_t p[8];
        if (gt_read(GT911_REG_POINT1, p, 8)) {
          lx = constrain(p[0] | (p[1] << 8), 0, LCD_H_RES - 1);
          ly = constrain(p[2] | (p[3] << 8), 0, LCD_V_RES - 1);
          if (!pressed) Serial.printf("[touch] x=%d y=%d\n", lx, ly);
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
  if (s_panel) esp_lcd_panel_draw_bitmap(s_panel, a->x1, a->y1, a->x2 + 1, a->y2 + 1, px);
  lv_display_flush_ready(disp);
}

void display_init() {
  ledcAttach(PIN_LCD_BL, 5000, 8);
  display_set_backlight(0);
  ESP_ERROR_CHECK(panel_init());
  touch_init();

  lv_init();
  lv_tick_set_cb([]() -> uint32_t { return millis(); });

  s_disp = lv_display_create(LCD_H_RES, LCD_V_RES);
  lv_display_set_color_format(s_disp, LV_COLOR_FORMAT_RGB565);
  lv_display_set_flush_cb(s_disp, flush_cb);
  const size_t lines = 20;
  const size_t bytes = LCD_H_RES * lines * 2;
  // UN solo búfer de dibujo: el flush es síncrono (memcpy al framebuffer), así que no hace falta el segundo y
  // se liberan 32 KB de RAM interna, que la actualización remota necesita para el apretón TLS.
  void *b1 = heap_caps_malloc(bytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  lv_display_set_buffers(s_disp, b1, nullptr, bytes, LV_DISPLAY_RENDER_MODE_PARTIAL);

  lv_indev_t *in = lv_indev_create();
  lv_indev_set_type(in, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(in, touch_read_cb);

  display_set_backlight(100);
  s_ready = true;
}

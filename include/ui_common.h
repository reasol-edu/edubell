#pragma once
#include <lvgl.h>
#include <functional>
#include "i18n.h"
#include "model.h"

namespace ui {

// Paleta
constexpr uint32_t C_BG = 0x0E1621;
constexpr uint32_t C_CARD = 0x182433;
constexpr uint32_t C_CARD2 = 0x223348;
constexpr uint32_t C_TEXT = 0xE8EEF5;
constexpr uint32_t C_MUTED = 0x8FA3B8;
constexpr uint32_t C_ACCENT = 0x3B82F6;
constexpr uint32_t C_OK = 0x2E9E6B;
constexpr uint32_t C_WARN = 0xF59E0B;
constexpr uint32_t C_DANGER = 0xD64545;
constexpr uint32_t C_DONE = 0x34475C;

extern const lv_font_t *f16, *f20, *f24, *f32, *f48, *f128;

void init();  // fuentes y tema

// Eventos con lambdas (la memoria se libera al borrar el objeto)
void on(lv_obj_t *o, lv_event_code_t code, std::function<void(lv_event_t *)> fn);
inline void click(lv_obj_t *o, std::function<void()> fn) {
  on(o, LV_EVENT_CLICKED, [fn](lv_event_t *) { fn(); });
}

// Widgets
lv_obj_t *label(lv_obj_t *parent, const char *text, const lv_font_t *font = nullptr, uint32_t color = C_TEXT);
lv_obj_t *button(lv_obj_t *parent, const char *text, int w, int h, uint32_t color, std::function<void()> fn);
lv_obj_t *row(lv_obj_t *parent, int h = LV_SIZE_CONTENT);   // flex fila transparente
lv_obj_t *col(lv_obj_t *parent);                            // flex columna transparente
lv_obj_t *card(lv_obj_t *parent);
void set_button_text(lv_obj_t *btn, const char *text);
// Fila de ajuste: título a la izquierda y botón con el valor a la derecha. Devuelve el botón.
lv_obj_t *field(lv_obj_t *parent, const char *title, const char *value, std::function<void()> fn, int btnW = 300);
// Fila de ajuste con interruptor. Devuelve el switch.
lv_obj_t *toggle(lv_obj_t *parent, const char *title, bool on, std::function<void(bool)> fn);
lv_obj_t *dropdown_field(lv_obj_t *parent, const char *title, const String &options, int sel,
                         std::function<void(int)> fn, int w = 300);
lv_obj_t *section(lv_obj_t *parent, const char *title);   // título de sección

// Pantallas
// Crea una pantalla con cabecera (volver + título). `content` es el área desplazable.
lv_obj_t *page(const char *title, std::function<void()> onBack, lv_obj_t **content,
               lv_obj_t **headerRight = nullptr);
// Carga la pantalla; si deleteOld, borra la anterior (de forma diferida).
void load(lv_obj_t *scr, bool deleteOld = true);
// Pantalla principal: nunca se borra desde load().
void set_main_screen(lv_obj_t *scr);

// Diálogos
void toast(const char *msg);
void confirm(const char *title, const char *msg, std::function<void()> yes, const char *yesLabel = nullptr,
             bool danger = true);
void pick_time(const char *title, int minute, std::function<void(int)> cb);
void pick_date(const char *title, int d, int m, std::function<void(int, int)> cb);
void pick_datetime(const char *title, const struct tm &init, std::function<void(const struct tm &)> cb);
void pick_duration(const char *title, uint32_t ms, uint32_t mn, uint32_t mx, std::function<void(uint32_t)> cb);
void pick_text(const char *title, const String &init, bool password, int maxlen, std::function<void(String)> cb,
               bool allowEmpty = true);
// Dirección IPv4 con teclado numérico; solo acepta direcciones bien escritas.
void pick_ip(const char *title, const String &init, std::function<void(String)> cb);
lv_obj_t *modal_open(int w, int h, const char *title);  // panel de contenido (columna flex)
void modal_close();

}  // namespace ui

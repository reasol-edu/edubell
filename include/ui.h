#pragma once
#include <lvgl.h>

namespace ui {
void start();           // tema + pantalla principal
void tick();            // llamar cada vuelta de loop() (barato)

// pantalla principal
void main_show();
void main_invalidate(); // reconstruir (p.ej. cambio de idioma) al volver

// configuración
void page_settings();
void page_center();
void page_datetime();
void page_wifi();
void page_remote();
void page_bells();
void page_alarms();
void page_programs();
void page_updates();
}  // namespace ui

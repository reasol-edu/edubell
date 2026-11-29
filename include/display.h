#pragma once
// Inicializa panel RGB, touch GT911 y LVGL (llamar una vez desde setup()).
void display_init();
void display_set_backlight(uint8_t percent);
// Escribir en flash desactiva la caché y el panel RGB (que lee de PSRAM por DMA) pierde el
// sincronismo: la imagen queda desplazada. Se envuelve la escritura así:
//   bool s = display_suspend();  ...escribir en flash...  display_resume(s);
// suspend apaga la retroiluminación y destruye el panel; resume lo recrea, repinta y enciende.
bool display_suspend();
void display_resume(bool wasSuspended);

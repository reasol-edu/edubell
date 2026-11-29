#pragma once
// Inicializa panel RGB, touch GT911 y LVGL (llamar una vez desde setup()).
void display_init();
void display_set_backlight(uint8_t percent);
// Reinicia el DMA del panel RGB (recupera la imagen tras una escritura en flash).
void display_resync();

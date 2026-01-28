#pragma once

#include "fonts.h"
#include <stdio.h>

// converter RGB888 para RGB565
#define RGB565(r, g, b) (((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3))

// Cores
#define COLOR_WHITE RGB565(255, 255, 255)
#define COLOR_BLACK RGB565(0, 0, 0)
#define COLOR_RED   RGB565(255, 0, 0)
#define COLOR_GREEN RGB565(0, 255, 0)

// Desenha um único pixel no frame
void draw_pixel(uint8_t *buffer, int w, int h, int x, int y, uint16_t color);

// Desenha um caractere
void draw_char(uint8_t *buffer, int w, int h, int x, int y, char c, uint16_t color, uint16_t bg_color);

void draw_char_scaled(
    uint8_t *buffer, int w, int h,
    int x, int y, char c,
    uint16_t color, uint16_t bg_color,
    int scale
);

// Escreve uma String completa
void draw_string(uint8_t *buffer, int w, int h, int x, int y, const char *str, uint16_t color, uint16_t bg_color, int scale);

// Desenha um retângulo
void draw_rect(uint8_t *buffer, int w, int h, int x, int y, int rw, int rh, uint16_t color);
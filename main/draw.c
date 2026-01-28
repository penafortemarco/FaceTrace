/*
 * draw.c
 *
 *  Created on: 14 de jan. de 2026
 *      Author: caio felipe
 */


#include "draw.h"
#include <stdio.h>
#include <stdbool.h>

// converter RGB888 para RGB565
#define RGB565(r, g, b) (((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3))

// Cores
#define COLOR_WHITE RGB565(255, 255, 255)
#define COLOR_BLACK RGB565(0, 0, 0)
#define COLOR_RED   RGB565(255, 0, 0)
#define COLOR_GREEN RGB565(0, 255, 0)

// Desenha um único pixel no frame
void draw_pixel(uint8_t *buffer, int w, int h, int x, int y, uint16_t color) {
    if (x < 0 || x >= w || y < 0 || y >= h) return; // Proteção de borda

    // Calcula o índice no array
    int index = (y * w + x) * 2;

    buffer[index] = (color >> 8) & 0xFF;
    buffer[index + 1] = color & 0xFF;
}

// Desenha um caractere
void draw_char(uint8_t *buffer, int w, int h, int x, int y, char c, uint16_t color, uint16_t bg_color) {
    // Se o caractere não existir na fonte, usa espaço
    if (c > 127) c = 32;

    // Loop pelas 8 linhas da fonte
    for (int row = 0; row < 8; row++) {
        uint8_t line = font8x8_basic[(int)c][row];
        // Loop pelos 8 bits (colunas)
        for (int col = 0; col < 8; col++) {
            if (line & (1 << col)) {
                draw_pixel(buffer, w, h, x + col, y + row, color);
            } 
            else if (bg_color != 0xFFFF) { // 0xFFFF = Transparente
                draw_pixel(buffer, w, h, x + col, y + row, bg_color);
            }
        }
    }
}

void draw_char_scaled(
    uint8_t *buffer, int w, int h,
    int x, int y,
    char c,
    uint16_t color,
    uint16_t bg_color,
    int scale
) {
    if (c > 127) c = 32;
    if (scale <= 0) return;

    for (int row = 0; row < 8; row++) {
        uint8_t line = font8x8_basic[(int)c][row];

        for (int col = 0; col < 8; col++) {
            uint16_t px = (line & (1 << col)) ? color : bg_color;
            if (px == 0xFFFF) continue; // transparent

            // scale block
            for (int sy = 0; sy < scale; sy++) {
                for (int sx = 0; sx < scale; sx++) {
                    draw_pixel(
                        buffer, w, h,
                        x + col * scale + sx,
                        y + row * scale + sy,
                        px
                    );
                }
            }
        }
    }
}


// Escreve uma String completa
void draw_string(uint8_t *buffer, int w, int h, int x, int y, const char *str, uint16_t color, uint16_t bg_color, int scale) {
    while (*str) {
        draw_char_scaled(buffer, w, h, x, y, *str, color, bg_color, 2);
        x += 8 * scale;
        str++;
    }
}

// Desenha um retângulo
void draw_rect(uint8_t *buffer, int w, int h, int x, int y, int rw, int rh, uint16_t color) {
    for (int i = x; i < x + rw; i++) {
        draw_pixel(buffer, w, h, i, y, color);          // Topo
        draw_pixel(buffer, w, h, i, y + rh - 1, color); // Fundo
    }
    for (int j = y; j < y + rh; j++) {
        draw_pixel(buffer, w, h, x, j, color);          // Esquerda
        draw_pixel(buffer, w, h, x + rw - 1, j, color); // Direita
    }
}


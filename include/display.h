#pragma once

#include <Arduino.h>

#define LCD_WIDTH 800
#define LCD_HEIGHT 480

#define LCD_BACKLIGHT 2

// Pines de sincronizacion
#define LCD_HSYNC 39
#define LCD_VSYNC 40
#define LCD_DE 41
#define LCD_PCLK 42

// Canal rojo
#define LCD_R0 14
#define LCD_R1 21
#define LCD_R2 47
#define LCD_R3 48
#define LCD_R4 45

// Canal verde
#define LCD_G0 9
#define LCD_G1 46
#define LCD_G2 3
#define LCD_G3 8
#define LCD_G4 16
#define LCD_G5 1

// Canal azul
#define LCD_B0 15
#define LCD_B1 7
#define LCD_B2 6
#define LCD_B3 5
#define LCD_B4 4

// Inicializacion de pantalla
void display_init();

// Rellenar pantalla
void display_fill(uint16_t color);

// Dibujar una region de la pantalla
void display_draw_bitmap(
    int x1,
    int y1,
    int x2,
    int y2,
    const void *data);
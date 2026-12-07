#pragma once

#include <Arduino.h>

#define TOUCH_SDA 19
#define TOUCH_SCL 20
#define TOUCH_RST 38

#define TOUCH_MAX_POINTS 5

// Informacion de cada dedo
struct TouchPoint
{
    uint8_t id;
    uint16_t x;
    uint16_t y;
    uint16_t size;
};

// Estado completo del panel tactil
struct TouchState
{
    uint8_t count;
    TouchPoint points[TOUCH_MAX_POINTS];
};

// Inicializacion
bool touch_init();

// Lectura multitactil
bool touch_read_multi(TouchState &state);

// Lectura de un solo dedo
bool touch_read(uint16_t &x, uint16_t &y);
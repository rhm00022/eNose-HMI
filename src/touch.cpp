#include "touch.h"
#include <Wire.h>

static uint8_t touchAddress = 0x5D;
static bool touchReady = false;

static TouchState lastState = {};

// =====================================================
// LEER REGISTRO I2C
// =====================================================

static bool readRegister(
    uint16_t reg,
    uint8_t *data,
    size_t length)
{
    Wire.beginTransmission(touchAddress);

    Wire.write((uint8_t)(reg >> 8));
    Wire.write((uint8_t)(reg & 0xFF));

    if (Wire.endTransmission(false) != 0)
        return false;

    if (Wire.requestFrom(touchAddress, length) != length)
        return false;

    for (size_t i = 0; i < length; i++)
    {
        data[i] = Wire.read();
    }

    return true;
}

// =====================================================
// ESCRIBIR REGISTRO I2C
// =====================================================

static bool writeRegister(uint16_t reg, uint8_t value)
{
    Wire.beginTransmission(touchAddress);

    Wire.write((uint8_t)(reg >> 8));
    Wire.write((uint8_t)(reg & 0xFF));
    Wire.write(value);

    return Wire.endTransmission() == 0;
}

// =====================================================
// INICIALIZACION DEL GT911
// =====================================================

bool touch_init()
{
    touchReady = false;
    lastState = {};

    pinMode(TOUCH_RST, OUTPUT);

    digitalWrite(TOUCH_RST, LOW);
    delay(20);

    digitalWrite(TOUCH_RST, HIGH);
    delay(150);

    Wire.setBufferSize(128);

    Wire.begin(
        TOUCH_SDA,
        TOUCH_SCL,
        100000);

    const uint8_t addresses[] = {
        0x5D,
        0x14};

    for (uint8_t address : addresses)
    {
        touchAddress = address;

        uint8_t id[4] = {};

        if (readRegister(0x8140, id, 4))
        {
            if (id[0] == '9' &&
                id[1] == '1' &&
                id[2] == '1')
            {
                touchReady = true;

                Serial.printf(
                    "GT911 detectado en 0x%02X\n",
                    touchAddress);

                writeRegister(0x814E, 0);

                Serial.println(
                    "Controlador multitactil inicializado");

                return true;
            }
        }
    }

    Serial.println("ERROR: GT911 no detectado");

    return false;
}

// =====================================================
// LECTURA MULTITACTIL
// =====================================================

bool touch_read_multi(TouchState &state)
{
    state = lastState;

    if (!touchReady)
        return false;

    uint8_t status = 0;

    if (!readRegister(0x814E, &status, 1))
        return false;

    // Comprobar si existen datos nuevos
    if (!(status & 0x80))
        return false;

    uint8_t count = status & 0x0F;

    // Comprobar numero de puntos
    if (count > TOUCH_MAX_POINTS)
    {
        writeRegister(0x814E, 0);
        return false;
    }

    TouchState newState = {};

    newState.count = count;

    // Si hay dedos sobre la pantalla
    if (count > 0)
    {
        uint8_t data[TOUCH_MAX_POINTS * 8] = {};

        size_t length = count * 8;

        if (!readRegister(0x814F, data, length))
            return false;

        for (uint8_t i = 0; i < count; i++)
        {
            uint8_t offset = i * 8;

            newState.points[i].id =
                data[offset] & 0x0F;

            newState.points[i].x =
                data[offset + 1] |
                (data[offset + 2] << 8);

            newState.points[i].y =
                data[offset + 3] |
                (data[offset + 4] << 8);

            newState.points[i].size =
                data[offset + 5] |
                (data[offset + 6] << 8);
        }
    }

    // Confirmar lectura
    if (!writeRegister(0x814E, 0))
        return false;

    lastState = newState;
    state = lastState;

    return true;
}

// =====================================================
// LECTURA DE UN SOLO DEDO
// =====================================================

bool touch_read(uint16_t &x, uint16_t &y)
{
    TouchState state = {};

    touch_read_multi(state);

    if (state.count == 0)
        return false;

    x = state.points[0].x;
    y = state.points[0].y;

    return true;
}
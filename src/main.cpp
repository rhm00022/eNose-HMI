#include <Arduino.h>
#include <lvgl.h>
#include "esp_heap_caps.h"

#include "display.h"
#include "touch.h"
#include "ui/ui.h"

// =====================================================
// CONFIGURACION DE LVGL
// =====================================================

#define BUFFER_LINES 40

#define BUFFER_SIZE \
    (LCD_WIDTH * BUFFER_LINES * sizeof(uint16_t))

static lv_display_t *lvDisplay = nullptr;
static lv_indev_t *lvTouch = nullptr;

static uint8_t *buffer1 = nullptr;

static bool touchAvailable = false;

// =====================================================
// RELOJ INTERNO DE LVGL
// =====================================================

static uint32_t reloj_lvgl()
{
    return millis();
}

// =====================================================
// ACTUALIZACION DE PANTALLA
// =====================================================

static void display_flush_cb(
    lv_display_t *disp,
    const lv_area_t *area,
    uint8_t *px_map)
{
    display_draw_bitmap(
        area->x1,
        area->y1,
        area->x2 + 1,
        area->y2 + 1,
        px_map);

    // Notificar a LVGL que ha terminado
    // la copia al framebuffer
    lv_display_flush_ready(disp);
}

// =====================================================
// LECTURA DEL PANEL TACTIL
// =====================================================

static void touch_read_cb(
    lv_indev_t *indev,
    lv_indev_data_t *data)
{
    uint16_t x = 0;
    uint16_t y = 0;

    if (touchAvailable && touch_read(x, y))
    {
        data->state = LV_INDEV_STATE_PRESSED;

        data->point.x = constrain(
            x,
            0,
            LCD_WIDTH - 1);

        data->point.y = constrain(
            y,
            0,
            LCD_HEIGHT - 1);
    }
    else
    {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}

// =====================================================
// INICIALIZACION DE LVGL
// =====================================================

static void inicializar_lvgl()
{
    // Inicializar LVGL
    lv_init();

    // Configurar reloj
    lv_tick_set_cb(reloj_lvgl);

    // Crear pantalla LVGL
    lvDisplay = lv_display_create(
        LCD_WIDTH,
        LCD_HEIGHT);

    if (lvDisplay == nullptr)
    {
        Serial.println("ERROR: No se pudo crear display");

        while (true)
        {
            delay(1000);
        }
    }

    // Formato de color RGB565
    lv_display_set_color_format(
        lvDisplay,
        LV_COLOR_FORMAT_RGB565);

    // Reservar buffer en RAM interna
    buffer1 = static_cast<uint8_t *>(
        heap_caps_malloc(
            BUFFER_SIZE,
            MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));

    if (buffer1 == nullptr)
    {
        Serial.println("ERROR: No se pudo crear buffer LVGL");

        while (true)
        {
            delay(1000);
        }
    }

    // Configurar buffer de renderizado parcial
    lv_display_set_buffers(
        lvDisplay,
        buffer1,
        nullptr,
        BUFFER_SIZE,
        LV_DISPLAY_RENDER_MODE_PARTIAL);

    // Registrar funcion de dibujo
    lv_display_set_flush_cb(
        lvDisplay,
        display_flush_cb);

    // Establecer pantalla predeterminada
    lv_display_set_default(lvDisplay);

    Serial.println("Display LVGL inicializado");

    // Registrar dispositivo tactil
    if (touchAvailable)
    {
        lvTouch = lv_indev_create();

        if (lvTouch != nullptr)
        {
            lv_indev_set_type(
                lvTouch,
                LV_INDEV_TYPE_POINTER);

            lv_indev_set_read_cb(
                lvTouch,
                touch_read_cb);

            lv_indev_set_display(
                lvTouch,
                lvDisplay);

            Serial.println("Tactil LVGL inicializado");
        }
    }

    Serial.printf(
        "Buffer LVGL: %u bytes\n",
        (unsigned int)BUFFER_SIZE);
}

// =====================================================
// SETUP
// =====================================================

void setup()
{
    Serial.begin(115200);

    delay(500);

    Serial.println();
    Serial.println("==============================");
    Serial.println("HMI ESP32 - CONTROLADOR PROPIO");
    Serial.println("==============================");

    // Inicializar pantalla fisica
    display_init();

    // Inicializar controlador tactil GT911
    touchAvailable = touch_init();

    if (touchAvailable)
    {
        Serial.println("GT911 disponible");
    }
    else
    {
        Serial.println("ERROR: GT911 no disponible");
    }

    // Inicializar LVGL
    inicializar_lvgl();

    // Inicializar interfaz EEZ Studio
    ui_init();

    Serial.println("Interfaz EEZ Studio inicializada");

    // Informacion de memoria
    Serial.printf(
        "RAM libre: %u bytes\n",
        ESP.getFreeHeap());

    Serial.printf(
        "PSRAM libre: %u bytes\n",
        ESP.getFreePsram());

    Serial.println("Sistema preparado");
}

// =====================================================
// LOOP
// =====================================================

void loop()
{
    // Procesar eventos de LVGL
    lv_timer_handler();

    // Actualizar interfaz EEZ Studio
    ui_tick();

    delay(5);
}
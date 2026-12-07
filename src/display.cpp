#include "display.h"

#include "esp_lcd_panel_rgb.h"
#include "esp_lcd_panel_ops.h"
#include "esp_heap_caps.h"
#include "esp_err.h"

static esp_lcd_panel_handle_t panel = nullptr;

// =====================================================
// INICIALIZACION DE PANTALLA
// =====================================================

void display_init()
{
    // Retroiluminacion sin PWM
    pinMode(LCD_BACKLIGHT, OUTPUT);
    digitalWrite(LCD_BACKLIGHT, LOW);

    esp_lcd_rgb_panel_config_t config = {};

    // Reloj compatible con ESP-IDF 4.4
    config.clk_src = LCD_CLK_SRC_PLL160M;

    // Resolucion y temporizacion
    config.timings.pclk_hz = 16000000;

    config.timings.h_res = LCD_WIDTH;
    config.timings.v_res = LCD_HEIGHT;

    config.timings.hsync_pulse_width = 30;
    config.timings.hsync_back_porch = 16;
    config.timings.hsync_front_porch = 210;

    config.timings.vsync_pulse_width = 13;
    config.timings.vsync_back_porch = 10;
    config.timings.vsync_front_porch = 22;

    config.timings.flags.pclk_active_neg = 1;

    // Formato RGB565
    config.data_width = 16;

    // Alineacion de memoria
    config.sram_trans_align = 4;
    config.psram_trans_align = 64;

    // Pines de sincronizacion
    config.hsync_gpio_num = LCD_HSYNC;
    config.vsync_gpio_num = LCD_VSYNC;
    config.de_gpio_num = LCD_DE;
    config.pclk_gpio_num = LCD_PCLK;
    config.disp_gpio_num = -1;

    // Pines RGB565
    const int rgbPins[16] = {
        LCD_B0,
        LCD_B1,
        LCD_B2,
        LCD_B3,
        LCD_B4,

        LCD_G0,
        LCD_G1,
        LCD_G2,
        LCD_G3,
        LCD_G4,
        LCD_G5,

        LCD_R0,
        LCD_R1,
        LCD_R2,
        LCD_R3,
        LCD_R4};

    for (int i = 0; i < 16; i++)
    {
        config.data_gpio_nums[i] = rgbPins[i];
    }

    // Framebuffer en PSRAM
    config.flags.fb_in_psram = 1;

    // Refresco continuo
    config.flags.relax_on_idle = 0;

    // Crear controlador RGB
    ESP_ERROR_CHECK(
        esp_lcd_new_rgb_panel(
            &config,
            &panel));

    // Reiniciar pantalla
    ESP_ERROR_CHECK(
        esp_lcd_panel_reset(panel));

    // Inicializar pantalla
    ESP_ERROR_CHECK(
        esp_lcd_panel_init(panel));

    // Inicializar fondo negro
    display_fill(0x0000);

    // Activar retroiluminacion sin PWM
    digitalWrite(LCD_BACKLIGHT, HIGH);

    Serial.println("Pantalla LCD inicializada");
}

// =====================================================
// DIBUJAR REGION DE PANTALLA
// =====================================================

void display_draw_bitmap(
    int x1,
    int y1,
    int x2,
    int y2,
    const void *data)
{
    if (panel == nullptr || data == nullptr)
    {
        return;
    }

    ESP_ERROR_CHECK(
        esp_lcd_panel_draw_bitmap(
            panel,
            x1,
            y1,
            x2,
            y2,
            data));
}

// =====================================================
// RELLENAR PANTALLA
// =====================================================

void display_fill(uint16_t color)
{
    if (panel == nullptr)
    {
        return;
    }

    size_t totalPixels = LCD_WIDTH * LCD_HEIGHT;

    uint16_t *buffer = static_cast<uint16_t *>(
        heap_caps_malloc(
            totalPixels * sizeof(uint16_t),
            MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));

    if (buffer == nullptr)
    {
        Serial.println("ERROR: No se pudo reservar memoria");
        return;
    }

    for (size_t i = 0; i < totalPixels; i++)
    {
        buffer[i] = color;
    }

    display_draw_bitmap(
        0,
        0,
        LCD_WIDTH,
        LCD_HEIGHT,
        buffer);

    heap_caps_free(buffer);
}
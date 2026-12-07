#include <Arduino.h>
#include <lvgl.h>

#include "ui/actions.h"
#include "ui/screens.h"

// Estado del sistema
static bool sistema_encendido = false;

// Actualizar elementos graficos
static void actualizar_estado()
{
    if (sistema_encendido)
    {
        // Actualizar texto
        lv_label_set_text(
            objects.texto_estado,
            "Estado: ENCENDIDO");

        // Indicador verde
        lv_obj_set_style_bg_color(
            objects.estado,
            lv_color_hex(0x22C55E),
            LV_PART_MAIN);

        // Texto de funcionamiento
        lv_label_set_text(
            objects.label_funcionamiento,
            "El sistema esta funcionando");
    }
    else
    {
        // Actualizar texto
        lv_label_set_text(
            objects.texto_estado,
            "Estado: APAGADO");

        // Indicador rojo
        lv_obj_set_style_bg_color(
            objects.estado,
            lv_color_hex(0xEF4444),
            LV_PART_MAIN);

        // Texto de funcionamiento
        lv_label_set_text(
            objects.label_funcionamiento,
            "El sistema esta detenido");
    }
}

// Accion del boton ENCENDER
extern "C" void action_encender_sistema(lv_event_t *e)
{
    (void)e;

    sistema_encendido = true;

    actualizar_estado();

    Serial.println("Sistema ENCENDIDO");
}

// Accion del boton APAGAR
extern "C" void action_apagar_sistema(lv_event_t *e)
{
    (void)e;

    sistema_encendido = false;

    actualizar_estado();

    Serial.println("Sistema APAGADO");
}
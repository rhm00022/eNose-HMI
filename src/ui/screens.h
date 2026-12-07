#ifndef EEZ_LVGL_UI_SCREENS_H
#define EEZ_LVGL_UI_SCREENS_H

#include <lvgl.h>

#ifdef __cplusplus
extern "C"
{
#endif

    // Screens

    enum ScreensEnum
    {
        _SCREEN_ID_FIRST = 1,
        SCREEN_ID_MAIN = 1,
        _SCREEN_ID_LAST = 1
    };

    typedef struct _objects_t
    {
        lv_obj_t *main;
        lv_obj_t *fondo_app;
        lv_obj_t *on;
        lv_obj_t *off;
        lv_obj_t *obj0;
        lv_obj_t *texto_primer_hmi;
        lv_obj_t *texto_estado;
        lv_obj_t *estado;
        lv_obj_t *label_funcionamiento;
    } objects_t;

    extern objects_t objects;

    void create_screen_main();
    void tick_screen_main();

    void tick_screen_by_id(enum ScreensEnum screenId);
    void tick_screen(int screen_index);

    void create_screens();

#ifdef __cplusplus
}
#endif

#endif /*EEZ_LVGL_UI_SCREENS_H*/
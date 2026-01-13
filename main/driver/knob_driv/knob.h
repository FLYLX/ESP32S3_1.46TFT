#ifndef _KNOB_H
#define _KNOB_H

#ifdef __cplusplus
extern "C"
{
#endif

#include "lvgl.h"
#include "bidi_switch_knob.h"
#include "lv_demo_music_main.h"  

void lv_knob_music_register(void);
void lv_knob_music_unregister(void);
void lv_knob_clock_register(void);
void lv_knob_clock_unregister(void);
void lv_knob_menu_register(void);
void lv_knob_menu_unregister(void);
void lv_knob_setting_register(void);
void lv_knob_setting_unregister(void);

#ifdef __cplusplus
}
#endif

#endif
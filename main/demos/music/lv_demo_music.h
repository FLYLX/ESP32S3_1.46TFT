/**
 * @file lv_demo_music.h
 *
 */

#ifndef LV_DEMO_MUSIC_H
#define LV_DEMO_MUSIC_H

#ifdef __cplusplus
extern "C" {
#endif

/*********************
 *      INCLUDES
 *********************/
#include "../lv_demos.h"

#if LV_USE_DEMO_MUSIC

/*********************
 *      DEFINES
 *********************/

#if LV_DEMO_MUSIC_LARGE
#  define LV_DEMO_MUSIC_HANDLE_SIZE  40
#else
#  define LV_DEMO_MUSIC_HANDLE_SIZE  20
#endif

#define LV_GRID_WIFI 0

/* Music state tracking macros */
#define LV_DEMO_MUSIC_CURRENT_PLAYING()   lv_demo_music_get_current_playing()
#define LV_DEMO_MUSIC_CURRENT_SELECTED()  lv_demo_music_get_current_selected()
/**********************
 *      TYPEDEFS
 **********************/

/**********************
 * GLOBAL PROTOTYPES
 **********************/

lv_obj_t * lv_demo_music(void);
void lv_demo_music_close(void);

const char * _lv_demo_music_get_title(uint32_t track_id);
const char * _lv_demo_music_get_artist(uint32_t track_id);
const char * _lv_demo_music_get_genre(uint32_t track_id);
uint32_t _lv_demo_music_get_track_length(uint32_t track_id);
lv_obj_t * lv_demo_music_get_screen(void);

/* Music state management functions */
uint32_t lv_demo_music_get_current_playing(void);
uint32_t lv_demo_music_get_current_selected(void);
void lv_demo_music_set_current_selected(uint32_t id);
void lv_demo_music_set_current_playing(uint32_t id);
void lv_demo_music_init(void);
/**********************
 *      MACROS
 **********************/

#endif /*LV_USE_DEMO_MUSIC*/

#ifdef __cplusplus
} /* extern "C" */
#endif

#endif /*LV_DEMO_MUSIC_H*/

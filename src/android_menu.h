#ifndef FNAF_ANDROID_MENU_H
#define FNAF_ANDROID_MENU_H
#include "game.h"
int android_menu_phase(int phase);
int android_menu_warning_ready(void);
void android_menu_night_card(int night);
int android_menu_night_card_ready(int night);
void android_menu_loading_clock(void);
void android_menu_draw_controls(const Game *g);
void android_menu_draw_extras_status(const Game *g);
int android_menu_prepare(const Game *game, unsigned clock_ms);
enum { MENU_CONFIRM_MS = 100 };
typedef struct {
    int contact, phase, target, x, y, cancelled, pending;
    unsigned action, queued_at;
} MenuTouch;
int android_menu_touchable(int phase);
void android_menu_touch_update(Game *g, MenuTouch *touch, int id, int x, int y, unsigned now);
void android_menu_queue_confirm(const Game *g, MenuTouch *touch, unsigned now);
#endif

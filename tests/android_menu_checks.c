#include "game.h"
#include "android_menu.h"
#include "gpu_renderer.h"
#include "game_view.h"
#include "scene_engine.h"
#include "scare_animation.h"
#include "touch_input.h"
#include "camera_map.h"
#include "game_events.h"
#include "generated_controls.h"
extern int capture_commands[96][7], capture_count, capture_focus_handle;
extern unsigned char capture_demanded[8192];
static Game g;
static void fresh(void) {
    GameSave s;
    game_defaults(&s);
    game_init(&g, &s, 123);
    game_input(&g, IN_OK, 0, 0);
    g.sound_count = 0;
}
static void tap_menu(Game *g, int x, int y) {
    MenuTouch touch = {.contact = -1, .phase = -1};
    android_menu_touch_update(g, &touch, 0, x, y, 0);
    android_menu_touch_update(g, &touch, -1, 0, 0, 20);
    android_menu_touch_update(g, &touch, -1, 0, 0, 20 + MENU_CONFIRM_MS);
}
static void prepare(void) {
    g.phase_ms = 1200;
    gpu_queue_reset(0);
    android_menu_prepare(&g, 2000);
}
static int count(int handle) {
    int n = 0;
    for (int i = 0; i < capture_count; ++i)
        if (capture_commands[i][0] == handle)
            ++n;
    return n;
}
static int placed(int handle, int x, int y) {
    for (int i = 0; i < capture_count; ++i)
        if (capture_commands[i][0] == handle && capture_commands[i][1] == x &&
            capture_commands[i][2] == y)
            return 1;
    return 0;
}
#define CHECK(c, n)                                                                                \
    do {                                                                                           \
        if (!(c))                                                                                  \
            return 300 + (n);                                                                      \
    } while (0)
int run_android_checks(void) {
    fresh();
    prepare();
    CHECK(placed(341, 132, 284) && placed(444, 132, 344), 1);
    CHECK(count(172) == 1 && count(385) == 1 && count(401) == 1, 2);
    CHECK(!count(446) && !count(445) && !count(432), 3);
    MenuTouch touch = {.contact = -1, .phase = -1};
    android_menu_touch_update(&g, &touch, 3, 160, 306, 100);
    android_menu_touch_update(&g, &touch, 3, 840, 425, 120);
    android_menu_touch_update(&g, &touch, -1, 0, 0, 140);
    android_menu_touch_update(&g, &touch, -1, 0, 0, 400);
    CHECK(g.phase == G_TITLE && !touch.pending, 197);
    android_menu_touch_update(&g, &touch, 3, 160, 306, 420);
    android_menu_touch_update(&g, &touch, -1, 0, 0, 440);
    CHECK(g.phase == G_TITLE && touch.pending, 198);
    android_menu_touch_update(&g, &touch, -1, 0, 0, 440 + MENU_CONFIRM_MS);
    prepare();
    CHECK(g.phase == G_CONFIRM_NEW && count(7006) == 1, 4);
    g.sound_count = 0;
    tap_menu(&g, 147, 426);
    CHECK(g.phase == G_NEWSPAPER && !g.sound_count, 131);
    game_touch(&g, 480, 270, 1);
    game_input(&g, IN_OK, 0, 0);
    CHECK(g.phase == G_NEWSPAPER && g.cinematic_tapped && g.phase_ms == 0, 184);
    for (unsigned ms = 20; ms < NEWSPAPER_DURATION_MS - CINEMATIC_NUDGE_MS; ms += 20)
        game_tick(&g, 20);
    CHECK(g.phase == G_NEWSPAPER && !g.sound_count, 172);
    game_tick(&g, 20);
    CHECK(g.phase == G_INTRO && g.night == 1 && g.sound_count &&
              g.sounds[0].id == -1 && g.sounds[0].channel == 0 &&
              g.sounds[g.sound_count - 1].id == 11,
          5);
    prepare();
    CHECK(placed(306, 409, 204) && placed(302, 399, 254), 6);
    unsigned intro_time = g.phase_ms;
    game_touch(&g, 480, 270, 1);
    game_input(&g, IN_OK, 0, 0);
    CHECK(g.phase == G_INTRO && g.phase_ms == intro_time, 7);
    while (g.phase == G_INTRO)
        game_tick(&g, 20);
    CHECK(g.phase == G_PLAY, 185);
    for (int i = 0; i < 50; ++i)
        game_tick(&g, 20);
    CHECK(g.power == 998, 8);
    fresh();
    tap_menu(&g, 840, 425);
    CHECK(g.phase == G_OPTIONS, 9);
    prepare();
    CHECK(capture_count > 0 && capture_commands[0][6], 195);
    tap_menu(&g, 280, 245);
    CHECK(!g.save.options.perspective, 10);
    prepare();
    CHECK(capture_count > 0 && !capture_commands[0][6], 196);
    tap_menu(&g, 550, 486);
    CHECK(g.phase == G_VITA_OPTIONS, 205);
    tap_menu(&g, 220, 119);
    CHECK(g.save.options.panorama_soft && !g.save.options.perspective, 206);
    tap_menu(&g, 220, 219);
    CHECK(g.phase == G_CONTROL_OPTIONS, 207);
    tap_menu(&g, 833, 486);
    CHECK(g.phase == G_VITA_OPTIONS && g.selection == VITA_CONTROLS, 208);
    tap_menu(&g, 220, 319);
    CHECK(g.diagnostics, 209);
    tap_menu(&g, 220, 319);
    tap_menu(&g, 833, 486);
    CHECK(g.phase == G_OPTIONS && !g.diagnostics, 210);
    tap_menu(&g, 660, 125);
    CHECK(g.save.options.language == 1, 11);
    tap_menu(&g, 875, 487);
    CHECK(g.phase == G_TITLE, 12);
    tap_menu(&g, 840, 425);
    tap_menu(&g, 180, 487);
    CHECK(g.phase == G_AUDIO_OPTIONS, 13);
    tap_menu(&g, 280, 125);
    CHECK(!g.save.options.music, 14);
    tap_menu(&g, 660, 125);
    CHECK(g.save.options.volume == 90, 15);
    tap_menu(&g, 875, 487);
    CHECK(g.phase == G_OPTIONS, 16);
    game_input(&g, IN_BACK, 0, 0);
    tap_menu(&g, 840, 485);
    CHECK(g.phase == G_EXTRAS, 17);
    prepare();
    CHECK(count(408) == 5, 204);
    tap_menu(&g, 480, 80);
    CHECK(g.selection == 4 && !g.save.options.plush[1], 18);
    tap_menu(&g, 120, 486);
    CHECK(g.save.options.plush[1], 19);
    tap_menu(&g, 875, 487);
    CHECK(g.phase == G_TITLE, 20);
    g.save.unlocked = 7;
    g.save.stars = 7;
    prepare();
    CHECK(count(446) == 1 && count(445) == 1 && count(432) == 3 && placed(7007, 48, 500), 21);
    tap_menu(&g, 217, 426);
    CHECK(g.phase == G_INTRO && g.night == 6, 22);
    prepare();
    CHECK(count(335) == 1 && !count(302), 23);
    fresh();
    g.save.unlocked = 7;
    tap_menu(&g, 248, 486);
    CHECK(g.phase == G_CUSTOM, 24);
    int ai = g.save.custom[0];
    tap_menu(&g, 223, 374);
    CHECK(g.save.custom[0] == ai + 1, 25);
    tap_menu(&g, 480, 486);
    CHECK(g.phase == G_INTRO && g.night == 7, 26);
    fresh();
    g.save.next_night = 5;
    game_input(&g, IN_OK, 0, 0);
    CHECK(g.phase == G_CONFIRM_NEW, 27);
    tap_menu(&g, 149, 366);
    CHECK(g.phase == G_TITLE && g.save.next_night == 5 && g.selection == 1, 28);
    g.selection = 0;
    game_input(&g, IN_OK, 0, 0);
    tap_menu(&g, 147, 426);
    CHECK(g.phase == G_NEWSPAPER && g.save.next_night == 1, 29);
    fresh();
    g.save.next_night = 5;
    g.save.unlocked = 7;
    g.save.stars = 7;
    g.selection = 1;
    g.phase_ms = 500;
    gpu_queue_reset(0);
    android_menu_prepare(&g, 0);
    int first_frame[96], first_frame_count = capture_count;
    CHECK(first_frame_count > 1, 164);
    for (int i = 0; i < first_frame_count; ++i)
        first_frame[i] = capture_commands[i][0];
    g.phase = G_WARNING;
    prepare();
    CHECK(placed(24, 321, 189) && capture_count == 1 && capture_focus_handle == 194, 30);
    for (int i = 0; i < first_frame_count; ++i)
        CHECK(capture_demanded[first_frame[i]], 165);
    g.phase_ms = WARNING_DURATION_MS - 20;
    gpu_queue_reset(0);
    CHECK(android_menu_prepare(&g, 0) && capture_count == 2 && count(24) && count(194), 166);
    extern int capture_missing_handle;
    capture_missing_handle = 341;
    g.phase_ms = WARNING_FADE_OUT_START_MS;
    gpu_queue_reset(0);
    CHECK(!android_menu_prepare(&g, 0) && capture_count == 1 && count(24), 167);
    capture_missing_handle = -1;
    g.phase_ms = WARNING_FADE_MS / 2;
    gpu_queue_reset(0);
    CHECK(android_menu_prepare(&g, 0) && capture_count == 2 &&
              ((unsigned)capture_commands[1][5] >> 24) == 128,
          173);
    g.phase_ms = 0;
    capture_missing_handle = 194;
    CHECK(game_view_loading(&g), 179);
    gpu_queue_reset(0);
    CHECK(!android_menu_prepare(&g, 0) && !count(24) && capture_demanded[24] &&
              capture_demanded[194],
          180);
    capture_missing_handle = -1;
    gpu_queue_reset(0);
    CHECK(!game_view_loading(&g) && android_menu_prepare(&g, 0) && count(24) && count(194) &&
              ((unsigned)capture_commands[1][5] >> 24) == 255,
          181);
    fresh();
    g.save.next_night = 5;
    g.selection = 1;
    game_input(&g, IN_OK, 0, 0);
    CHECK(g.phase == G_INTRO && g.night == 5 && g.sounds[g.sound_count - 1].id == 11, 174);
    return 0;
}
static void night(void) {
    fresh();
    game_start(&g, 1);
    game_view_prepare(&g, 0, 0, 0);
    while (g.phase == G_INTRO)
        game_tick(&g, 20);
    g.sound_count = 0;
}
static void view(void) {
    game_view_prepare(&g, 2000, 22000, 0);
}
static int captions(int y) {
    int n = 0;
    for (int i = 0; i < capture_count; ++i)
        if (capture_commands[i][0] >= 1024 && capture_commands[i][0] < 7000 &&
            capture_commands[i][2] == y)
            ++n;
    return n;
}
int run_presentation_checks(void) {
    night();
    view();
    CHECK(placed(201, 28, 475) && placed(146, 136, 470) && placed(146, 150, 470), 31);
    CHECK(placed(212, 90, 494) && placed(252, 852, 23) && placed(253, 870, 23), 32);
    CHECK(captions(20) == 1 && !captions(446), 33);
    g.monitor = 1;
    g.camera_scan = 0;
    view();
    int handle = scene_art(51, game_camera_animation(&g), 0);
    CHECK(placed(handle, 0, 2), 34);
    CHECK(placed(scene_art(87, 12, 0), 624, 221), 35);
    g.camera_scan = 320000;
    view();
    CHECK(placed(handle, -240, 2) && placed(scene_art(87, 12, 0), 624, 221), 36);
    g.camera = 5;
    view();
    CHECK(placed(scene_art(51, game_camera_animation(&g), 0), 0, 2), 37);
    g.camera = 0;
    game_touch(&g, 737, 469, 1);
    CHECK(g.camera == 3 && g.monitor && g.camera_cut_ms == CAMERA_CUT_MS, 38);
    game_touch(&g, 737, 470, 1);
    CHECK(g.camera == 4 && g.monitor, 39);
    g.sound_count = 0;
    game_touch(&g, 737, 484, 1);
    CHECK(g.camera == 4 && !g.sound_count, 40);
    game_touch(&g, 400, 500, 1);
    CHECK(!g.monitor, 41);
    g.monitor = 1;
    g.monitor_ms = 0;
    g.camera = 2;
    view();
    CHECK(!captions(407), 42);
    g.save.options.language = 8;
    view();
    CHECK(captions(407) == 1 && captions(20) == 1, 43);
    g.save.options.forced = 0;
    view();
    CHECK(!captions(407), 44);
    g.phase = G_WIN;
    g.phase_ms = WIN_ROLL_START_MS / 2;
    view();
    CHECK(count(350) && count(352) && count(194) && !count(351), 203);
    g.phase_ms = WIN_CHEER_MS;
    view();
    CHECK(placed(351, 420, 224) && placed(352, 483, 224), 45);
    g.phase = G_DEAD;
    g.phase_ms = 0;
    game_input(&g, IN_OK, 0, 0);
    view();
    CHECK(g.phase == G_DEAD && count(scene_art(9, 0, 2000 / 22)) && !count(471), 199);
    g.phase_ms = DEAD_STATIC_MS + DEAD_REVEAL_MS;
    view();
    CHECK(placed(471, 784, 497), 46);
    night();
    g.monitor = 1;
    const int expected_labels[] = {54, 72, 73, 74, 76, 50, 79, 75, 71, 78, 77};
    for (int i = 0; i < 11; ++i) {
        g.camera = i;
        view();
        CHECK(placed(expected_labels[i], i == 2 ? 625 : 624, 221), 47);
    }
    game_touch(&g, 737, 454, 0);
    CHECK(g.camera == 3, 48);
    game_touch(&g, 737, 484, 0);
    CHECK(g.camera == 4, 49);
    game_touch(&g, 400, 532, 1);
    CHECK(!g.monitor, 50);
    game_touch(&g, 400, 532, 0);
    CHECK(!g.monitor, 51);
    game_touch(&g, 400, 532, 1);
    CHECK(!g.monitor && g.monitor_ms == 1, 52);
    night();
    game_touch(&g, 388, 182, 1);
    CHECK(g.sound_count == 1 && g.sounds[0].id == 36 && g.sounds[0].channel == 7, 53);
    game_touch(&g, 388, 182, 0);
    CHECK(g.sound_count == 1, 54);
    game_touch(&g, 500, 182, 1);
    CHECK(g.sound_count == 1, 55);
    g.pan = 0;
    game_touch(&g, 508, 182, 1);
    CHECK(g.sound_count == 2, 56);
    g.pan = 320;
    game_touch(&g, 268, 183, 1);
    CHECK(g.sound_count == 3, 57);
    g.monitor = 1;
    game_touch(&g, 268, 183, 1);
    CHECK(g.sound_count == 3, 58);
    extern int capture_missing_handle, capture_missing_secondary, capture_resident_count;
    for (int k = 0; k < 4; ++k) {
        g.phase = G_SCARE;
        g.killer = k;
        g.phase_ms = 400;
        const ScareAnimation *a = scare_animation(k);
        capture_resident_count = 0;
        view();
        int f = scare_frame(k, g.phase_ms);
        CHECK(capture_demanded[a->frames[0]] && capture_focus_handle == a->frames[f], 59);
        capture_missing_handle = a->frames[f];
        CHECK(!game_view_loading(&g), 60);
        view();
        CHECK(count(a->frames[f - 1]) && !count(591), 155);
        capture_missing_handle = a->frames[0];
        g.phase_ms = 0;
        view();
        CHECK(!game_view_loading(&g) && count(a->frames[1]) && !count(591), 217);
        capture_missing_secondary = a->frames[1];
        view();
        CHECK(game_view_loading(&g) && capture_focus_handle == a->frames[0], 156);
        capture_missing_handle = -1;
        capture_missing_secondary = -1;
    }
    night();
    TouchArea area = {20, 30, 1939, 1117};
    for (int display = 0; display < 3; ++display) {
        g.save.options.display = display;
        g.monitor = 1;
        g.monitor_ms = 0;
        for (int c = 0; c < 11; ++c) {
            int x = camera_map[c].x * 3 / 4, y = 2 + camera_map[c].y * 3 / 4;
            int px = display == 2 ? 117 + x * 726 / 960 : x,
                py = display == 1 ? (y - 2) * 544 / 540 : y, tx, ty;
            CHECK(touch_to_game(area, 20 + px * 2, 30 + py * 2, display, &tx, &ty), 61);
            game_touch(&g, tx, ty, 0);
            CHECK(g.camera == c && g.monitor, 62);
        }
        int px = display == 2 ? 117 + 400 * 726 / 960 : 400,
            py = display == 1 ? (532 - 2) * 544 / 540 : 532, tx, ty;
        CHECK(touch_to_game(area, 20 + px * 2, 30 + py * 2, display, &tx, &ty), 63);
        game_touch(&g, tx, ty, 1);
        CHECK(!g.monitor, 64);
        game_touch(&g, tx, ty, 0);
        CHECK(!g.monitor, 65);
    }
    night();
    g.monitor = 1;
    g.camera = 3;
    g.camera_flicker = 10;
    view();
    CHECK(count(37) == 1 && !count(19), 66);
    int warped_feed = 0, warped_map = 0;
    int map_handle = scene_art(74, 0, 0);
    for (int i = 0; i < capture_count; ++i) {
        warped_feed |= capture_commands[i][0] == 37 && capture_commands[i][6];
        warped_map |= capture_commands[i][0] == map_handle && capture_commands[i][6];
    }
    CHECK(warped_feed && count(map_handle) && !warped_map, 130);
    g.save.options.perspective = 0;
    view();
    for (int i = 0; i < capture_count; ++i)
        CHECK(capture_commands[i][0] != 37 || !capture_commands[i][6], 131);
    g.camera_flicker = 1;
    view();
    CHECK(count(19) == 1 && !count(37), 67);
    g.position[1] = 77;
    view();
    CHECK(count(41) == 1 && !count(19), 68);
    g.camera_flicker = 10;
    view();
    CHECK(count(37) == 1 && !count(41), 69);
    capture_resident_count = 0;
    view();
    CHECK(capture_resident_count > 16 + CONTROL_TEXTURE_COUNT && capture_demanded[615] &&
              capture_demanded[scene_art(50, 0, 1)], 70);
    capture_missing_handle = 41;
    view();
    int noise = scene_art(9, 0, 2000 / 22), opaque = 0;
    for (int i = 0; i < capture_count; ++i)
        if (capture_commands[i][0] == noise && capture_commands[i][5] == (int)0xffffffffu)
            opaque = 1;
    CHECK(!opaque && count(37) == 1 && !game_view_loading(&g), 71);
    capture_missing_handle = -1;
    g.phase = G_PLAY;
    g.camera = 4;
    g.night = 4;
    g.position[1] = 78;
    capture_resident_count = 0;
    view();
    CHECK(capture_resident_count > 16 + CONTROL_TEXTURE_COUNT &&
              capture_demanded[scene_art(87, camera_map[4].label, 0)], 72);
    night();
    view();
    CHECK(!count(109) && !count(47), 73);
    game_set_date(&g, 10, 31);
    view();
    CHECK(count(109) == 1 && count(106) == 1 && count(47) == 1, 74);
    g.phase = G_OUTAGE;
    view();
    CHECK(count(449) == 1 && count(454) == 1 && count(452) == 1, 75);
    night();
    g.golden = 1;
    view();
    CHECK(!count(573), 76);
    g.golden = 2;
    view();
    CHECK(placed(573, 172, 165), 77);
    g.monitor = 1;
    g.camera = 4;
    g.golden = 1;
    view();
    CHECK(count(scene_art(51, 74, 0)) == 1 && !count(573), 78);
    night();
    g.hallucination_left = 500;
    g.hallucination_roll = 1;
    view();
    CHECK(count(525) == 1, 79);
    g.elapsed = 24;
    view();
    CHECK(placed(5, 325, 290), 80);
    g.elapsed = 67;
    view();
    CHECK(placed(5, 132, 105), 81);
    g.hallucination_roll = 0;
    view();
    CHECK(!count(525) && !count(5) && !count(7), 82);
    g.phase = G_CREEPY_START;
    g.phase_ms = 9000;
    view();
    CHECK(placed(211, 207, 2) && !count(192), 83);
    g.phase_ms = 9500;
    view();
    CHECK(count(192) == 2 && placed(192, 378, 143), 84);
    g.phase = G_CREEPY_END;
    view();
    CHECK(count(548) == 1 && !count(591), 85);
    capture_missing_handle = 548;
    CHECK(game_view_loading(&g), 86);
    capture_missing_handle = -1;
    CHECK(!game_view_loading(&g), 87);
    night();
    g.monitor = 1;
    g.camera = 10;
    view();
    CHECK(capture_resident_count >= CONTROL_TEXTURE_COUNT, 88);
    capture_missing_handle = control_textures[0];
    CHECK(game_view_loading(&g), 89);
    g.elapsed = 20;
    CHECK(!game_view_loading(&g), 159);
    g.elapsed = 0;
    capture_missing_handle = -1;
    CHECK(!game_view_loading(&g), 90);
    for (int k = 0; k < 4; ++k) {
        int opening = scare_animation(k)->frames[0];
        CHECK(capture_demanded[opening], 157);
        capture_missing_handle = opening;
        CHECK(game_view_loading(&g), 158);
    }
    for (int a = 12; a <= 15; ++a) {
        int light_overlay = scene_art(134, a, 0);
        CHECK(capture_demanded[light_overlay], 151);
        capture_missing_handle = light_overlay;
        CHECK(game_view_loading(&g), 152);
    }
    capture_missing_handle = -1;
    for (int side = 0; side < 2; ++side) {
        night();
        g.pan = side ? OFFICE_PAN_MAX : 0;
        g.position[side + 1] = 99 + side;
        game_input(&g, IN_R, 0, 0);
        game_input(&g, IN_LIGHT, 0, 0);
        view();
        CHECK(g.door[side] && g.door_ms[side] && game_light_visible(&g, side), 153);
        CHECK(count(scene_art(134, side ? 15 : 14, 0)) == 1, 154);
    }
    night();
    for (int i = 0; i < 4; ++i)
        g.save.options.plush[i] = 1;
    view();
    CHECK(placed(477, 330, 185) && placed(495, 281, 264) && placed(524, 518, 291) &&
              placed(496, 423, 285),
          91);
    g.pan = 0;
    view();
    CHECK(placed(477, 450, 185) && placed(495, 401, 264), 92);
    g.phase = G_OUTAGE;
    view();
    CHECK(count(583) == 1 && count(579) == 1 && count(584) == 1 && count(585) == 1, 93);
    night();
    g.phase = G_OUTAGE;
    g.outage_stage = 2;
    view();
    CHECK(!capture_count && !count(591), 94);
    const ScareAnimation *outage = scare_animation(SCARE_POWER_OUT);
    g.phase = G_SCARE;
    g.killer = SCARE_POWER_OUT;
    g.phase_ms = 0;
    capture_resident_count = 0;
    capture_missing_handle = 388;
    view();
    CHECK(!capture_count && game_view_loading(&g) && capture_focus_handle == 388, 95);
    capture_missing_handle = 325;
    view();
    CHECK(placed(388, 398, 527) && !game_view_loading(&g), 96);
    capture_missing_handle = -1;
    view();
    CHECK(placed(388, 398, 527) && capture_count == 1 && !count(591) && !count(344), 97);
    g.phase_ms = 560;
    view();
    CHECK(placed(outage->frames[20], 0, 2) && capture_count == 1, 98);
    g.phase = G_OUTAGE;
    g.outage_stage = 1;
    capture_resident_count = 0;
    view();
    CHECK(count(396) == 1 && !count(591) && capture_resident_count == 23, 99);
    night();
    g.monitor = 1;
    view();
    for (int c = 0; c < 11; ++c)
        for (int f = 0; f < 2; ++f)
            CHECK(capture_demanded[scene_art(camera_map[c].object, 12, f)], 100);
    for (int f = 0; f < 11; ++f)
        CHECK(capture_demanded[scene_art(69, 0, f)], 101);
    g.elapsed = 600;
    view();
    CHECK(count(scene_art(75, 12, 1)) == 1 && count(scene_art(75, 12, 0)) == 0, 102);
    g.elapsed = 0;
    view();
    CHECK(count(scene_art(75, 12, 0)) == 1, 103);
    g.elapsed = 600;
    game_select_camera(&g, 10);
    view();
    CHECK(count(scene_art(84, 12, 0)) == 1 && g.camera_selected_ms == 600, 110);
    g.monitor_ms = 151;
    view();
    CHECK(count(591) == 1 && !count(90) && count(48) == 1 && count(49) == 1, 104);
    CHECK(placed(48, 64, 250) && placed(49, 64, 250), 105);
    g.monitor = 0;
    g.monitor_ms = 151;
    view();
    CHECK(count(591) == 1 && count(62) == 1 && count(49) == 1, 106);
    g.monitor = 1;
    g.monitor_ms = 0;
    game_view_prepare(&g, 1920, 22000, 0);
    int previous = scene_art(9, 0, 1920 / 22), wanted = scene_art(9, 0, 2000 / 22);
    capture_missing_handle = wanted;
    view();
    CHECK(count(previous) == 1 && !count(wanted) && capture_demanded[wanted] &&
              capture_demanded[previous],
          107);
    capture_missing_handle = -1;
    night();
    CHECK(game_touch(&g, 40, 190, 0) == IN_LEFT &&
              game_touch(&g, 920, 190, 0) == IN_RIGHT,
          125);
    g.pan = 0;
    game_touch(&g, 40, 319, 1);
    CHECK(g.light[0] && g.sound_count == 1 && g.sounds[0].id == 1, 108);
    g.sound_count = 0;
    game_touch(&g, 40, 350, 0);
    CHECK(g.light[0] && !g.sound_count, 136);
    g.pan = OFFICE_PAN_MAX;
    game_touch(&g, 920, 350, 1);
    CHECK(g.light[1] && !g.light[0] && g.sound_count == 1 && g.sounds[0].id == 1, 109);
    night();
    g.monitor = 1;
    for (int i = 0; i < 4; ++i)
        g.save.options.plush[i] = 1;
    view();
    const int office_ready[] = {45,  46,  53,  55,  56,  68,  70,  132, 212, 213, 214, 455, 456,
                                201, 200, 204, 477, 495, 524, 496, 583, 579, 584, 585, 395, 396};
    for (unsigned i = 0; i < sizeof(office_ready) / sizeof(*office_ready); ++i)
        CHECK(capture_demanded[office_ready[i]], 111);
    capture_missing_handle = 212;
    CHECK(game_view_loading(&g), 112);
    capture_missing_handle = -1;
    g.monitor = 0;
    view();
    CHECK(count(201) == 1 && count(477) == 1 && count(495) == 1 && count(524) == 1 &&
              count(496) == 1 && count(45) == 1 && count(56) == 1,
          113);
    g.phase = G_OUTAGE;
    g.pan = 0;
    view();
    CHECK(count(395) == 1 && !count(591) && !count(201) && !game_view_loading(&g), 114);
    g.outage_stage = 1;
    capture_missing_handle = 396;
    view();
    CHECK(count(395) == 1 && !count(396) && game_view_loading(&g), 115);
    capture_missing_handle = -1;
    view();
    CHECK(count(396) == 1 && !count(395) && !game_view_loading(&g), 116);
    g.phase = G_PAUSE;
    g.return_phase = G_OUTAGE;
    g.outage_stage = 0;
    view();
    CHECK(count(395) == 1 && !count(591) && !count(201), 117);
    g.phase = G_OUTAGE;
    g.outage_stage = 2;
    view();
    CHECK(!capture_count && !game_view_loading(&g), 118);
    extern unsigned char capture_warmed[8192], capture_prefetched[8192];
    night();
    g.monitor = 1;
    g.camera = 3;
    g.position[1] = 77;
    g.camera_flicker = 10;
    capture_missing_handle = 37;
    view();
    CHECK(count(41) == 1 && !count(37) && capture_focus_handle == 37, 119);
    capture_missing_handle = -1;
    game_select_camera(&g, 10);
    int cold = scene_art(51, game_camera_animation(&g), 0);
    capture_missing_handle = cold;
    view();
    opaque = 0;
    for (int i = 0; i < capture_count; ++i)
        if (capture_commands[i][0] == noise && capture_commands[i][5] == (int)0xffffffffu)
            opaque = 1;
    CHECK(!opaque && count(607) && !count(41) && count(scene_art(87, camera_map[10].label, 0)) &&
              capture_focus_handle == cold, 120);
    g.elapsed = 12000;
    g.camera_cut_ms = 0;
    view();
    for (int i = 0; i < capture_count; ++i)
        if (capture_commands[i][0] == noise)
            CHECK((unsigned)capture_commands[i][5] != 0xffffffffu, 186);
    CHECK(capture_focus_handle == cold && !count(41), 187);
    capture_missing_handle = -1;
    view();
    CHECK(count(cold) && !count(607) && count(scene_art(87, camera_map[10].label, 0)), 200);
    g.camera = 0;
    g.position[0] = 122;
    view();
    Game probe = g;
    probe.camera = 10;
    CHECK(capture_demanded[scene_art(51, game_camera_animation(&probe), 0)] &&
              capture_demanded[344] && capture_demanded[345],
          121);
    night();
    int stage = scene_art(51, game_camera_animation(&g), 0);
    probe = g;
    probe.camera = 1;
    int dining = scene_art(51, game_camera_animation(&probe), 0);
    g.phase = G_INTRO;
    g.phase_ms = NIGHT_CARD_DURATION_MS;
    capture_missing_handle = dining;
    game_view_prepare(&g, 2000, 0, 0);
    CHECK(capture_demanded[dining] && game_view_loading(&g) &&
              capture_count == 1 && placed(482, 898, 494), 211);
    capture_missing_handle = 608;
    game_view_prepare(&g, 2200, 0, 0);
    CHECK(capture_demanded[608] && game_view_loading(&g) &&
              capture_count == 1 && placed(482, 898, 494), 215);
    game_view_prepare(&g, 7000, 0, 0);
    CHECK(!game_view_loading(&g), 214);
    capture_missing_handle = -1;
    game_view_prepare(&g, 7200, 0, 0);
    CHECK(!game_view_loading(&g), 216);
    g.phase = G_PLAY;
    g.monitor = 1;
    g.elapsed = 200;
    view();
    CHECK(count(stage) && !count(dining), 212);
    game_select_camera(&g, 1);
    view();
    CHECK(count(dining) && !count(stage) && count(607), 213);
    game_select_camera(&g, 0);
    view();
    CHECK(count(stage) && !count(dining) && count(608) && !count(607), 218);
    night();
    g.door[0] = g.door[1] = 1;
    g.door_ms[0] = g.door_ms[1] = 76;
    view();
    CHECK(!count(88) && count(105) == 1 && !count(136) && count(137) == 1, 122);
    int opaque_doors = 0;
    for (int i = 0; i < capture_count; ++i)
        if ((capture_commands[i][0] == 105 || capture_commands[i][0] == 137) &&
            capture_commands[i][5] == (int)0xffffffffu)
            ++opaque_doors;
    CHECK(opaque_doors == 2, 123);
    night();
    g.night = 3;
    game_view_prepare(&g, 2000, 0, 1);
    CHECK(capture_count == 1 && placed(482, 898, 494), 126);
    g.phase = G_NEWSPAPER;
    capture_missing_handle = 574;
    CHECK(game_view_loading(&g), 168);
    capture_missing_handle = 194;
    CHECK(game_view_loading(&g), 182);
    view();
    CHECK(!count(574) && capture_demanded[574] && capture_demanded[194], 183);
    capture_missing_handle = -1;
    view();
    CHECK(!game_view_loading(&g) && count(574) && count(194) &&
              ((unsigned)capture_commands[capture_count - 1][5] >> 24) == 255,
          169);
    g.phase_ms = NEWSPAPER_DURATION_MS - NEWSPAPER_FADE_MS / 2;
    view();
    CHECK(count(574) && count(194) &&
              ((unsigned)capture_commands[capture_count - 1][5] >> 24) == 127,
          175);
    g.phase = G_INTRO;
    g.phase_ms = 80;
    capture_missing_handle = 332;
    CHECK(game_view_loading(&g), 170);
    view();
    CHECK(count(482) && !count(306) && capture_demanded[332], 188);
    capture_missing_handle = 608;
    CHECK(!game_view_loading(&g), 176);
    view();
    CHECK(count(306) && count(332) && capture_warmed[608] && !count(608), 177);
    capture_missing_handle = -1;
    view();
    CHECK(!game_view_loading(&g) && count(306) && count(332) && placed(608, 0, 117) &&
              !count(482),
          171);
    g.phase_ms = NIGHT_CARD_DURATION_MS;
    view();
    CHECK(capture_count == 1 && placed(482, 898, 494), 178);
    g.phase = G_PLAY;
    g.monitor = 1;
    g.save.options.radar = 1;
    view();
    CHECK(count(339) == 1 && count(57) == 1 && count(343) == 1 && count(300) == 1, 127);
    CHECK(placed(339, 760, 248) && placed(57, 760, 260) &&
              placed(343, 760, 272) && placed(300, 721, 361), 128);
    g.elapsed = 800;
    view();
    CHECK(count(9) && capture_demanded[189], 189);
    g.elapsed = 850;
    view();
    CHECK(count(189) && capture_demanded[9], 190);
    g.fox = 4;
    view();
    CHECK(!placed(300, 721, 361) && placed(300, 760, 448), 129);
    game_touch(&g, 480, 20, 1);
    CHECK(g.phase == G_PLAY, 132);
    game_touch(&g, 400, 532, 1);
    CHECK(!g.monitor, 133);
    int monitor_bar = scene_art(113, 0, 0);
    view();
    CHECK(!count(monitor_bar), 191);
    g.monitor_ms = 0;
    view();
    CHECK(!count(monitor_bar), 192);
    game_input(&g, 0, 0, 0);
    view();
    CHECK(count(monitor_bar), 193);
    game_input(&g, IN_L, IN_L, 0);
    g.monitor_ms = 0;
    view();
    CHECK(!count(monitor_bar), 201);
    game_input(&g, 0, 0, 0);
    view();
    CHECK(count(monitor_bar), 202);
    g.phase = G_ENDING;
    g.phase_ms = ENDING_HOLD_MS + ENDING_FADE_MS / 2;
    game_touch(&g, 480, 270, 1);
    view();
    CHECK(g.phase == G_ENDING && count(194), 194);
    night();
    g.save.options.control_layout = CONTROL_CUSTOM;
    g.save.options.control_buttons[CONTROL_MONITOR] = BUTTON_NONE;
    g.save.options.control_buttons[CONTROL_DOOR] = BUTTON_NONE;
    g.save.options.control_buttons[CONTROL_LIGHT] = BUTTON_NONE;
    g.pan = 0;
    game_touch(&g, 40, 250, 1);
    game_touch(&g, 40, 319, 1);
    CHECK(g.door[0] && g.light[0], 134);
    game_touch(&g, 400, 532, 1);
    CHECK(g.monitor, 135);
    view();
    for (int i = 0; i < 8; ++i) {
        const int ids[] = {18, 20, 12, 13, 14, 15, 16, 17};
        CHECK(capture_demanded[ids[i]], 124);
    }
    night();
    game_input(&g, IN_PAUSE, 0, 0);
    game_touch(&g, 850, 344, 1);
    CHECK(g.phase == G_PAUSE && !g.pause_action && !g.quit, 137);
    game_touch(&g, 130, 344, 1);
    CHECK(g.phase == G_PAUSE && g.pause_action == PAUSE_EXIT && !g.quit, 138);
    game_touch(&g, 130, 248, 0);
    CHECK(!g.quit, 139);
    game_touch(&g, 130, 200, 1);
    CHECK(g.phase == G_PAUSE && !g.pause_action && !g.quit, 140);
    night();
    g.monitor = 1;
    g.camera = 3;
    g.fox = 4;
    g.fox_ms = 240;
    g.camera_cut_ms = CAMERA_CUT_MS;
    view();
    int running = scene_art(51, 51, 9);
    CHECK(count(running) == 1 && capture_demanded[scene_art(51, 51, 10)] &&
              capture_warmed[scene_art(51, 51, 27)],
          141);
    CHECK(count(120) == 4 && count(607) == 1 && capture_demanded[615], 142);
    g.camera_cut_ms = CAMERA_CUT_MS - 25;
    view();
    CHECK(placed(608, 0, 117) && !count(607), 143);
    int glitch_index = -1, button_index = -1;
    int current_button = scene_art(camera_map[g.camera].object, 12, 0);
    for (int i = 0; i < capture_count; ++i) {
        if (capture_commands[i][0] == 608) {
            glitch_index = i;
            CHECK(capture_commands[i][3] == 960 && capture_commands[i][4] == 275 &&
                      capture_commands[i][5] == (int)0xffffffffu && !capture_commands[i][6],
                  144);
        }
        if (capture_commands[i][0] == current_button)
            button_index = i;
    }
    CHECK(glitch_index >= 0 && button_index > glitch_index, 145);
    g.camera_cut_ms = 1;
    view();
    CHECK(count(615) == 1 && !count(608), 146);
    g.camera_cut_ms = 0;
    view();
    CHECK(!count(615), 147);
    night();
    g.monitor = 1;
    g.camera = 1;
    g.position[1] = g.position[2] = 76;
    g.branch[0] = g.branch[1] = 1;
    view();
    CHECK(count(507) == 1 && !count(500), 148);
    g.elapsed = 1200;
    view();
    CHECK(count(507) == 1 && !count(500), 149);
    g.position[2] = 83;
    view();
    CHECK(count(500) == 1 && !count(507), 150);
    night();
    g.night = 5;
    g.elapsed = 20;
    g.camera = 7;
    g.position[0] = g.position[2] = 81;
    g.camera_twitch = 24;
    g.fox = 1;
    g.jam[0] = 1;
    int chica = scene_art(51, 38, 0);
    int freddy = scene_art(51, 64, 0);
    capture_missing_handle = chica;
    view();
    CHECK(capture_warmed[chica] && capture_demanded[scare_animation(3)->frames[1]] &&
              capture_warmed[scare_animation(3)->frames[2]] &&
              capture_prefetched[scene_art(51, 51, 27)] &&
              !capture_warmed[scene_art(51, 51, 27)],
          160);
    g.monitor = 1;
    g.monitor_ms = 80;
    view();
    CHECK(capture_focus_handle == chica, 161);
    capture_missing_handle = -1;
    g.monitor_ms = 0;
    g.elapsed = 1800;
    g.monitor_opened_ms = 1700;
    view();
    CHECK(count(chica) == 1 && !count(freddy) && capture_demanded[120] &&
              count(scene_art(50, 0, 0)) == 1,
          162);
    g.phase = G_OUTAGE;
    CHECK(game_touch(&g, 40, 240, 0) == IN_LEFT && game_touch(&g, 902, 240, 0) == IN_RIGHT,
          163);
    return 0;
}

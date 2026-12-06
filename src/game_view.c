#include "game_view.h"
#include "gpu_renderer.h"
#include "scene_engine.h"
#include "android_menu.h"
#include "scare_animation.h"
#include "generated_game_text.h"
#include "camera_map.h"
#include "game_events.h"
#include "generated_controls.h"
#include "monitor_animation.h"
#include "perspective_mesh.h"
#include "camera_noise.h"
#include "asset_stream.h"
#include <stdio.h>
#include <string.h>
static unsigned clock_time;
static int last_camera_feed[11];
static unsigned known_camera_feeds;
static unsigned night_preload_progress;
static int night_preload_pending;
static int previous_view_phase = -1;
enum { PAUSE_X = 105, PAUSE_Y = 200, PAUSE_ROW = 48, PAUSE_HIT_WIDTH = 230 };
enum { FOX_RUN_ANIMATION = 51, FOX_RUN_FPS = 39, FOX_LOOKAHEAD = 8 };
enum { CAMERA_CUT_OBJECT = 53, MAP_DOT_OBJECT = 130,
       NIGHT_PRELOAD_STALL_MS = 5000 };
enum { NORMAL_SCARE_COUNT = 4, SCARE_OPENING_FRAMES = 2, SCARE_LOOKAHEAD = 4 };
static void image(int handle, float x, float y, float w, float h, unsigned color, int perspective) {
    gpu_queue_image(handle, x, y, w, h, color, perspective);
}
static void screen(int handle, unsigned color) {
    image(handle, 0, 2, 960, 540, color, 0);
}
static void art(int object, int animation, int frame, float x, float y, float pan, float scale,
                int perspective) {
    int handle = scene_art(object, animation, frame);
    const ImageDef *im = scene_image(handle);
    if (!im)
        return;
    image(handle, (x - pan - im->hotspot_x * scale) * .75f, 2 + (y - im->hotspot_y * scale) * .75f,
          im->width * scale * .75f, im->height * scale * .75f, 0xffffffffu, perspective);
}
static void forced(const Game *g, const char *key, int step) {
    if (!g->save.options.forced)
        return;
    if (*key == '/')
        ++key;
    for (unsigned i = 0; i < sizeof(forced_cues) / sizeof(*forced_cues); ++i) {
        const ForcedCue *c = &forced_cues[i];
        const char *actual = c->key;
        if (*actual == '/')
            ++actual;
        if (c->enabled && c->language == g->save.options.language && c->step == step &&
            !strcmp(actual, key)) {
            float center = g->phase == G_NEWSPAPER ? 480 : g->phase == G_ENDING ? 480 : 415.5f;
            float top = g->phase == G_NEWSPAPER ? 452 : g->phase == G_ENDING ? 20 : 407;
            unsigned w = (unsigned)c->width, h = (unsigned)c->height;
            (void)gpu_texture_dimensions(c->handle, &w, &h);
            image(c->handle, center - w / 2.0f, top, (float)w, (float)h, 0xffffffffu, 0);
            return;
        }
    }
}
static void phone_subtitle(const Game *g, unsigned ms) {
    if (!g->save.options.subtitles || !game_phone_can_mute(g) || g->night > 4)
        return;
    for (unsigned i = 0; i < sizeof(subtitle_cues) / sizeof(*subtitle_cues); ++i) {
        const SubtitleCue *c = &subtitle_cues[i];
        if (c->language == g->save.options.language && c->track == g->night &&
            ms >= (unsigned)c->time && ms < (unsigned)c->end) {
            unsigned w = (unsigned)c->width, h = (unsigned)c->height;
            (void)gpu_texture_dimensions(c->handle, &w, &h);
            image(c->handle, (960 - w) / 2, 20, (float)w, (float)h, 0xffffffffu, 0);
            return;
        }
    }
}
static void sprite_at(int handle, float x, float y) {
    const ImageDef *im = scene_image(handle);
    if (im)
        image(handle, (x - im->hotspot_x) * .75f, 2 + (y - im->hotspot_y) * .75f, im->width * .75f,
              im->height * .75f, 0xffffffffu, 0);
}
static int number_width(int value, const int *digits) {
    int width = 0;
    do {
        const ImageDef *im = scene_image(digits[value % 10]);
        if (im)
            width += im->width;
        value /= 10;
    } while (value);
    return width;
}
static void number_at(int value, const int *digits, int right, int bottom) {
    do {
        int handle = digits[value % 10];
        const ImageDef *im = scene_image(handle);
        if (im) {
            right -= im->width;
            image(handle, right * .75f, 2 + (bottom - im->height) * .75f, im->width * .75f,
                  im->height * .75f, 0xffffffffu, 0);
        }
        value /= 10;
    } while (value);
}
static void hud(const Game *g) {
    static const int power_digits[] = {52, 81, 82, 84, 85, 86, 87, 123, 128, 146};
    static const int clock_digits[] = {249, 252, 253, 254, 255, 256, 257, 258, 259, 260};
    static const int night_digits[] = {589, 588, 595, 596, 597, 598, 599, 600, 601, 602};
    static const int usage_images[] = {212, 213, 214, 456, 455};
    int value = g->power / 10, right = 182 + number_width(value, power_digits);
    art(89, 0, 0, 106, 638, 0, 1, 0);
    number_at(value, power_digits, right, 646);
    sprite_at(204, right + 3, 645);
    art(88, 0, 0, 74, 674, 0, 1, 0);
    const ImageDef *usage = scene_image(usage_images[g->usage < 1   ? 0
                                                     : g->usage > 5 ? 4
                                                                    : g->usage - 1]);
    if (usage)
        image(usage_images[g->usage < 1   ? 0
                           : g->usage > 5 ? 4
                                          : g->usage - 1],
              90, 494.75f, usage->width * .75f, usage->height * .75f, 0xffffffffu, 0);
    number_at(g->phase == G_WIN ? 5 : g->hour ? g->hour : 12, clock_digits, 1185, 59);
    art(106, 0, 0, 1198, 31, 0, 1, 0);
    art(115, 0, 0, 754, 74, 0, 1, 0);
    number_at(g->night, night_digits, 1237, 89);
    if (!g->monitor_ms && !g->monitor_button_held)
        art(113, 0, 0, 554, 668, 0, 1, 0);
    if (game_phone_can_mute(g))
        art(119, 0, 0, 87, 37, 0, 1, 0);
}
static void hint_animation(int object, int animation) {
    int n = scene_art_count(object, animation);
    for (int f = 0; f < n; ++f)
        gpu_queue_prefetch(scene_art(object, animation, f));
}
static int scare_opening_pending(const ScareAnimation *a, int killer) {
    int count = a && killer != SCARE_POWER_OUT ? SCARE_OPENING_FRAMES : 1;
    int pending = 0;
    for (int i = 0; i < count; ++i) {
        int handle = a ? a->frames[i] : 573;
        if (gpu_texture_ready(handle))
            return 0;
        pending |= !gpu_texture_failed(handle);
    }
    return pending;
}
int game_view_loading(const Game *g) {
    if (g->phase == G_WARNING)
        return !android_menu_warning_ready();
    if (g->phase == G_NEWSPAPER)
        return !gpu_texture_ready(574) || !gpu_texture_ready(194);
    if (g->phase == G_INTRO) {
        if (g->phase_ms < NIGHT_CARD_DURATION_MS)
            return !android_menu_night_card_ready(g->night);
        return night_preload_pending &&
               clock_time - night_preload_progress < NIGHT_PRELOAD_STALL_MS;
    }
    if (g->phase == G_CREEPY_START)
        return !gpu_texture_ready(211) || !gpu_texture_ready(192);
    if (g->phase == G_CREEPY_END)
        return !gpu_texture_ready(548);
    if (g->phase == G_PLAY && !g->elapsed) {
        if (!gpu_texture_ready(591) ||
            (!g->monitor && game_camera_view(g) != 6 &&
             !gpu_texture_ready(scene_art(51, game_camera_animation(g), 0))))
            return 1;
        for (int i = 0; i < CONTROL_TEXTURE_COUNT; ++i)
            if (!gpu_texture_ready(control_textures[i]))
                return 1;
        for (int k = 0; k < NORMAL_SCARE_COUNT; ++k)
            for (int f = 0; f < SCARE_OPENING_FRAMES; ++f) {
                int handle = scare_animation(k)->frames[f];
                if (!gpu_texture_ready(handle) && !gpu_texture_failed(handle))
                    return 1;
            }
    }
    if (g->phase == G_OUTAGE && g->outage_stage < 2)
        return !gpu_texture_ready(395) || !gpu_texture_ready(396);
    if (g->phase == G_SCARE) {
        const ScareAnimation *a = scare_animation(g->killer);
        return scare_opening_pending(a, g->killer);
    }
    return 0;
}
static void keep_night_texture(int handle, int *pending) {
    gpu_queue_resident(handle);
    if (pending && handle >= 0 && !gpu_texture_ready(handle) && !gpu_texture_failed(handle))
        ++*pending;
}
static void keep_scare_openings(int *pending) {
    for (int k = 0; k < NORMAL_SCARE_COUNT; ++k)
        for (int f = 0; f < SCARE_OPENING_FRAMES; ++f) {
            int handle = scare_animation(k)->frames[f];
            gpu_mark_streamed_texture(handle);
            keep_night_texture(handle, pending);
        }
}
static void warm_scares(const Game *g) {
    const int threats[] = {
        g->position[0] == 80 || g->position[0] == 81 || g->position[0] == 122,
        g->position[1] == 99 || g->jam[0],
        g->position[2] == 100 || g->jam[1],
        g->fox >= 1,
    };
    int imminent = -1;
    if (g->side_attack_armed)
        imminent = (g->side_attack_armed & 1) ? 1 : 2;
    else if (g->fox >= 3)
        imminent = 3;
    else if (g->position[0] == 122)
        imminent = 0;
    for (int k = 0; k < NORMAL_SCARE_COUNT; ++k) {
        const ScareAnimation *a = scare_animation(k);
        int count = k == imminent ? a->count : (a->count < 3 ? a->count : 3);
        for (int f = SCARE_OPENING_FRAMES; f < count; ++f) {
            gpu_mark_streamed_texture(a->frames[f]);
            if (k == imminent && f <= SCARE_LOOKAHEAD)
                gpu_queue_resident(a->frames[f]);
            else if (threats[k] && !g->monitor && f <= SCARE_LOOKAHEAD)
                gpu_queue_warm(a->frames[f]);
            else
                gpu_queue_prefetch(a->frames[f]);
        }
    }
}
static void warm_night(const Game *g) {
    /* Warm current-night starting views during the advertisement/night intro.
     * These are low-priority hints; the renderer never evicts to satisfy one. */
    gpu_queue_prefetch(591);
    hint_animation(59, 0);
    hint_animation(123, 0);
    hint_animation(124, 0);
    gpu_queue_prefetch(548);
    if (g->halloween) {
        hint_animation(125, 0);
        hint_animation(125, 12);
        hint_animation(131, 0);
        hint_animation(131, 12);
        hint_animation(126, 0);
        hint_animation(126, 12);
    }
    for (int o = 60; o <= 61; ++o) {
        hint_animation(o, 0);
        hint_animation(o, 13);
        gpu_queue_prefetch(scene_art(o, 12, 1));
    }
    const int buttons[] = {62, 66};
    for (int i = 0; i < 2; ++i) {
        hint_animation(buttons[i], 0);
        for (int a = 12; a <= 14; ++a)
            hint_animation(buttons[i], a);
    }
    for (int a = 12; a <= 15; ++a)
        hint_animation(134, a);
    hint_animation(69, 0);
    hint_animation(9, 0);
    hint_animation(74, 0);
}
static void plushies(const Game *g, int dark) {
    for (int i = 0; i < 4; ++i)
        if (g->save.options.plush[i])
            art(plush_places[i].object, dark ? 12 : 0, 0, plush_places[i].x, plush_places[i].y,
                g->pan, 1, game_panorama(&g->save.options));
}
static void art_animation(int object, int animation, unsigned ms, unsigned fps, float anchor_x,
                          float anchor_y, float pan, int perspective, int blend) {
    unsigned count = (unsigned)scene_art_count(object, animation);
    if (!count)
        return;
    SpriteTween f = sprite_tween(ms, count, fps);
    int first = scene_art(object, animation, f.frame), next = scene_art(object, animation, f.next);
    const ImageDef *a = scene_image(first), *b = scene_image(next);
    if (!a || !b)
        return;
    float t = f.fraction,
          x = (anchor_x - pan - (a->hotspot_x + (b->hotspot_x - a->hotspot_x) * t)) * .75f;
    float y = 2 + (anchor_y - (a->hotspot_y + (b->hotspot_y - a->hotspot_y) * t)) * .75f;
    float w = (a->width + (b->width - a->width) * t) * .75f,
          h = (a->height + (b->height - a->height) * t) * .75f;
    image(!blend && t >= .5f ? next : first, x, y, w, h, 0xffffffffu, perspective);
    if (blend && first != next && t > 0)
        image(next, x, y, w, h, ((unsigned)(t * 255) << 24) | 0xffffffu, perspective);
}
static int last_camera_noise = -1;
static void camera_noise(unsigned ms, unsigned color) {
    int wanted = scene_art(9, 0, ms / 22);
    if (gpu_texture_ready(wanted))
        last_camera_noise = wanted;
    int visible =
        last_camera_noise >= 0 && gpu_texture_ready(last_camera_noise) ? last_camera_noise : wanted;
    screen(visible, color);
}
static void camera_cut(unsigned remaining) {
    if (!remaining)
        return;
    int frame = (int)((CAMERA_CUT_MS - remaining) * CAMERA_CUT_FPS / 1000);
    int handle = scene_art(CAMERA_CUT_OBJECT, 0, frame);
    const ImageDef *im = scene_image(handle);
    /* whiteGlitch.Active is stretched horizontally across the feed in room event 28. */
    if (im)
        image(handle, 0, 2 - im->hotspot_y * .75f, 960, im->height * .75f, 0xffffffffu, 0);
}
static void keep_camera_overlays(int *pending) {
    for (int f = 0; f < CAMERA_CUT_FRAMES; ++f)
        keep_night_texture(scene_art(CAMERA_CUT_OBJECT, 0, f), pending);
    keep_night_texture(scene_art(74, 0, 0), pending);
    keep_night_texture(scene_art(86, 0, 0), pending);
    keep_night_texture(120, pending);
    for (int f = 0; f < 2; ++f) {
        keep_night_texture(scene_art(50, 0, f), pending);
        keep_night_texture(scene_art(MAP_DOT_OBJECT, 0, f), pending);
    }
    for (int c = 0; c < 11; ++c) {
        keep_night_texture(scene_art(87, camera_map[c].label, 0), pending);
        keep_night_texture(scene_art(camera_map[c].object, 0, 0), pending);
        for (int f = 0; f < scene_art_count(camera_map[c].object, 12); ++f)
            keep_night_texture(scene_art(camera_map[c].object, 12, f), pending);
    }
}
static int prepare_camera_feeds(const Game *g, int preload, int can_load) {
    /* Start with the nearest D-pad choices, then cover rooms picked by touch. */
    static const int directions[4][2] = {{0, 1}, {-1, 0}, {1, 0}, {0, -1}};
    enum { DIRECTIONS = 4, CAMERAS = 11 };
    unsigned seen = preload ? 0 : 1u << g->camera;
    int pending = 0;
    Game probe = *g;
    for (int i = 0; i < DIRECTIONS + CAMERAS; ++i) {
        probe.camera = i < DIRECTIONS
                           ? camera_map_move(g->camera, directions[i][0], directions[i][1])
                           : i - DIRECTIONS;
        unsigned bit = 1u << probe.camera;
        if ((seen & bit) || game_camera_view(&probe) == 6)
            continue;
        seen |= bit;
        int handle = scene_art(51, game_camera_animation(&probe), 0);
        if (handle != 591)
            gpu_mark_streamed_texture(handle);
        if (gpu_texture_ready(handle)) {
            last_camera_feed[probe.camera] = handle;
            known_camera_feeds |= bit;
        } else if (handle >= 0 && !gpu_texture_failed(handle)) {
            if (preload) {
                gpu_queue_resident(handle);
                ++pending;
            } else if (can_load) {
                gpu_queue_warm(handle);
                can_load = 0;
            }
        }
        /* Keep one full-size picture per room while its next variant loads. */
        if ((known_camera_feeds & bit) && gpu_texture_ready(last_camera_feed[probe.camera]))
            gpu_queue_resident(last_camera_feed[probe.camera]);
    }
    return pending;
}
static int fox_run_frame(unsigned ms) {
    int count = scene_art_count(51, FOX_RUN_ANIMATION);
    int frame = (int)(ms * FOX_RUN_FPS / 1000);
    return frame < count ? frame : count - 1;
}
static void warm_fox_run(int frame, int lookahead, int running) {
    int count = scene_art_count(51, FOX_RUN_ANIMATION);
    for (int f = frame; f < count; ++f) {
        int handle = scene_art(51, FOX_RUN_ANIMATION, f);
        if (f - frame < lookahead)
            gpu_queue_resident(handle);
        else if (running)
            gpu_queue_warm(handle);
        else
            gpu_queue_prefetch(handle);
    }
}
static int fox_run_image(int frame) {
    for (int f = frame; f >= 0; --f) {
        int handle = scene_art(51, FOX_RUN_ANIMATION, f);
        if (gpu_texture_ready(handle))
            return handle;
    }
    return -1;
}
static void room(const Game *g) {
    int p = game_panorama(&g->save.options), pan = g->pan;
    art(51, 0, 0, 0, 0, pan, 1, p);
    art(59, 0, (int)(clock_time / 17), 0, 0, pan, 1, p);
    for (int side = 0; side < 2; ++side) {
        int lit = game_light_visible(g, side);
        if (lit)
            art(134, side ? (g->position[2] == 100 ? 15 : 13) : (g->position[1] == 99 ? 14 : 12), 0,
                0, 0, pan, 1, p);
        int anim = g->door_ms[side] ? (g->door[side] ? 12 : 14) : (g->door[side] ? 13 : 0);
        if (g->door_ms[side])
            art_animation(60 + side, anim, g->door_ms[side], DOOR_FPS, side ? 1270 : 72,
                          -1, pan, p, 0);
        else
            art(60 + side, anim, 0, side ? 1270 : 72, -1, pan, 1, p);
        int button = g->door[side] ? (g->light[side] ? 14 : 12) : (g->light[side] ? 13 : 0);
        art(side ? 66 : 62, button, 0, side ? 1546 : 48, side ? 400 : 390, pan, 1, p);
    }
    plushies(g, 0);
    if (g->halloween) {
        art(125, 0, 0, 0, 0, pan, 1, p);
        art(131, 0, 0, 1599, 0, pan, 1, p);
        art(126, 0, (int)(g->elapsed * 15 / 1000), 734, 485, pan, 1, p);
    }
    if (g->golden == 2)
        art(124, 0, 0, 660, 478, pan, 1, p);
}
static void outage_room(const Game *g, unsigned ms) {
    const ScareAnimation *outage = scare_animation(SCARE_POWER_OUT);
    for (int f = 0; f < outage->count; ++f)
        gpu_queue_resident(outage->frames[f]);
    if (!gpu_texture_ready(outage->frames[0]))
        gpu_queue_focus(outage->frames[0]);
    if (g->outage_stage >= 2)
        return;
    gpu_queue_resident(395);
    gpu_queue_resident(396);
    int anim = g->outage_stage == 1 && (ms / 150) % 2 ? 47 : 46;
    if (!gpu_texture_ready(scene_art(51, anim, 0))) {
        if (gpu_texture_ready(395))
            anim = 46;
        else if (gpu_texture_ready(396))
            anim = 47;
        else {
            const ImageDef *im = scene_image(591);
            gpu_queue_resident(591);
            if (im)
                image(591, -g->pan * .75f, 2, im->width * .75f, im->height * .75f, 0xff302018u,
                      game_panorama(&g->save.options));
            return;
        }
    }
    art(51, anim, 0, 0, 0, g->pan, 1, game_panorama(&g->save.options));
    plushies(g, 1);
    if (g->halloween) {
        art(125, 12, 0, 0, 0, g->pan, 1, game_panorama(&g->save.options));
        art(131, 12, 0, 1599, 0, g->pan, 1, game_panorama(&g->save.options));
        art(126, 12, 0, 734, 485, g->pan, 1, game_panorama(&g->save.options));
    }
}
enum { RADAR_PORTRAIT_OBJECT = 136, RADAR_FIRST_PORTRAIT = 12 };
static void radar_map(const Game *g) {
    /* Android's mapPortrait has four 32x16 frames, stacked beside the room button. */
    const int positions[] = {g->position[0], g->position[1], g->position[2],
                             g->fox < 4 ? 85 : 77};
    for (int c = 0; c < 11; ++c) {
        int count = 0;
        for (int actor = 0; actor < 4; ++actor)
            count += positions[actor] == camera_map[c].object;
        float x = camera_map[c].x + 31;
        float y = camera_map[c].y - count * 8;
        for (int actor = 0; actor < 4; ++actor)
            if (positions[actor] == camera_map[c].object) {
                art(RADAR_PORTRAIT_OBJECT, RADAR_FIRST_PORTRAIT + actor, 0, x, y, 0, 1, 0);
                y += 16;
            }
    }
}
static void draw_scare(const Game *g) {
    const ScareAnimation *a = scare_animation(g->killer);
    if (!a) {
        screen(573, 0xffffffffu);
        return;
    }

    int f = scare_frame(g->killer, g->phase_ms);
    int first = a->frames[0];
    for (int i = 0; i < a->count; ++i) {
        if (g->killer != SCARE_POWER_OUT)
            gpu_mark_streamed_texture(a->frames[i]);
        gpu_queue_warm(a->frames[i]);
    }
    gpu_queue_resident(first);
    for (int i = 1; i <= SCARE_LOOKAHEAD; ++i) {
        int next = f + i;
        if (!a->loop && next >= a->count)
            break;
        gpu_queue_resident(a->frames[next % a->count]);
    }
    int opening_pending = scare_opening_pending(a, g->killer);
    gpu_queue_focus(opening_pending && !gpu_texture_failed(first) ? first : a->frames[f]);
    int visible = f;
    while (visible >= 0 && !gpu_texture_ready(a->frames[visible]))
        --visible;
    if (visible < 0 && g->killer != SCARE_POWER_OUT && gpu_texture_ready(a->frames[1]))
        visible = 1;
    if (opening_pending || visible < 0) {
        if (g->killer != SCARE_POWER_OUT)
            room(g);
        return;
    }

    int handle = a->frames[visible];
    if (g->killer == SCARE_POWER_OUT) {
        sprite_at(handle, 0, 0);
    } else {
        const ImageDef *im = scene_image(handle);
        if (g->killer == 3) {
            image(298, 0, 2, 1200, 540, 0xffffffffu, 0);
            if (im)
                image(handle, -im->hotspot_x * .75f, 2 - im->hotspot_y * .75f,
                      im->width * .75f, im->height * .75f, 0xffffffffu, 0);
        } else
            image(handle, -120, 2, im ? im->width * .75f : 1200, 540, 0xffffffffu, 0);
    }
}
static int night_loading;
int game_view_prepare(const Game *g, unsigned ms, unsigned phone_ms, int preparing_night) {
    clock_time = ms;
    night_loading = preparing_night;
    gpu_queue_reset(g->save.options.display);
    int phase = g->phase;
    int fading_win = phase == G_WIN && g->phase_ms < WIN_ROLL_START_MS;
    int title_ready = 0;
    int pending = 0;
    int *startup_pending = phase == G_INTRO ? &pending : NULL;
    if (phase == G_INTRO && previous_view_phase != G_INTRO) {
        known_camera_feeds = 0;
        night_preload_pending = 0;
        night_preload_progress = ms;
    }
    previous_view_phase = phase;
    if (phase == G_TITLE || phase == G_CONFIRM_NEW) {
        gpu_queue_warm(574);
        gpu_queue_warm(194);
    }
    if (phase == G_TITLE) {
        gpu_queue_warm(591);
        for (int i = 0; i < CONTROL_TEXTURE_COUNT; ++i)
            gpu_queue_warm(control_textures[i]);
    }
    if (phase == G_PLAY || phase == G_NEWSPAPER || phase == G_INTRO ||
        phase == G_PAUSE || phase == G_HELP ||
        (game_options_phase(phase) && g->options_parent == G_PAUSE)) {
        if (preparing_night || phase == G_NEWSPAPER || phase == G_INTRO)
            keep_night_texture(591, startup_pending);
        for (int i = 0; i < CONTROL_TEXTURE_COUNT; ++i)
            keep_night_texture(control_textures[i], startup_pending);
        if (g->return_phase != G_OUTAGE) {
            keep_scare_openings(startup_pending);
            for (unsigned i = 0; i < sizeof(camera_noise_images) / sizeof(*camera_noise_images);
                 ++i)
                keep_night_texture(camera_noise_images[i], startup_pending);
            keep_camera_overlays(startup_pending);
            keep_night_texture(scene_art(173, 0, 0), startup_pending);
        }
    }
    if (phase == G_INTRO || phase == G_PLAY)
        warm_scares(g);
    if (phase == G_PLAY && g->hour == 5) {
        gpu_queue_prefetch(350);
        gpu_queue_prefetch(351);
        gpu_queue_prefetch(352);
    }
    if (g->save.options.radar && (phase == G_INTRO || phase == G_PLAY))
        for (int i = 0; i < 4; ++i)
            keep_night_texture(scene_art(RADAR_PORTRAIT_OBJECT, RADAR_FIRST_PORTRAIT + i, 0),
                               startup_pending);
    if (phase == G_PLAY && g->fox >= 1 && g->fox < 4)
        warm_fox_run(0, g->fox >= 2 ? 3 : 0, 0);
    if (phase == G_INTRO) {
        pending += prepare_camera_feeds(g, 1, 1);
        if (g->phase_ms < NIGHT_CARD_DURATION_MS || pending < night_preload_pending)
            night_preload_progress = ms;
        night_preload_pending = pending;
    }
    if (phase == G_PLAY && (!g->monitor || g->monitor_ms)) {
        int audio_only = game_camera_view(g) == 6;
        int next_feed = scene_art(51, game_camera_animation(g), 0);
        int ready = audio_only || gpu_texture_ready(next_feed);
        if (!audio_only) {
            if (next_feed != 591)
                gpu_mark_streamed_texture(next_feed);
            if (g->monitor || !g->elapsed)
                gpu_queue_focus(next_feed);
            else if (ready)
                gpu_queue_resident(next_feed);
            else
                gpu_queue_warm(next_feed);
        }
        prepare_camera_feeds(g, 0, ready);
    }
    if (phase == G_NEWSPAPER || phase == G_INTRO || (phase == G_PLAY && !gpu_texture_ready(591)))
        warm_night(g);
    if (preparing_night)
        android_menu_loading_clock();
    else if (android_menu_phase(phase))
        title_ready = android_menu_prepare(g, ms);
    else if (phase == G_NEWSPAPER) {
        gpu_queue_focus(574);
        gpu_queue_focus(194);
        if (!game_view_loading(g)) {
            screen(574, 0xffffffffu);
            forced(g, "/13-ad", (g->phase_ms / 1000) % 8);
            const unsigned fade_out = NEWSPAPER_DURATION_MS - NEWSPAPER_FADE_MS -
                                      CINEMATIC_NUDGE_MS * (unsigned)g->cinematic_tapped;
            unsigned alpha = g->phase_ms < NEWSPAPER_FADE_MS
                                 ? 255 - g->phase_ms * 255 / NEWSPAPER_FADE_MS
                             : g->phase_ms > fade_out
                                 ? (g->phase_ms - fade_out) * 255 / NEWSPAPER_FADE_MS
                                 : 0;
            if (alpha)
                screen(194, (alpha << 24) | 0xffffffu);
        }
    } else if (phase == G_PLAY || phase == G_PAUSE || fading_win ||
               (phase == G_OPTIONS && g->options_parent == G_PAUSE) || phase == G_HELP) {
        if (((phase == G_PAUSE || phase == G_HELP) && g->return_phase == G_OUTAGE) ||
            (fading_win && g->power <= 0))
            outage_room(g, ms);
        else {
            if (g->monitor && !g->monitor_ms) {
                int feeds[3], feed_count = game_camera_feeds(g, feeds);
                unsigned feed_ms = g->elapsed - g->camera_selected_ms;
                int a = feeds[(feed_ms / 1100) % (unsigned)feed_count];
                int variants[3], variant_count = game_camera_variants(g, variants);
                int audio_only = game_camera_view(g) == 6;
                if (!audio_only)
                    for (int v = 0; v < variant_count; ++v) {
                        int handle = scene_art(51, variants[v], 0);
                        if (handle != 591)
                            gpu_mark_streamed_texture(handle);
                        gpu_queue_prefetch(handle);
                    }
                int displayed = -1;
                unsigned screen_age = g->elapsed - g->monitor_opened_ms;
                if (!audio_only) {
                    int running = g->fox == 4 && game_camera_view(g) == 3;
                    int f = running ? fox_run_frame(g->fox_ms) : 0;
                    int background = scene_art(51, a, f);
                    if (!running && background != 591)
                        gpu_mark_streamed_texture(background);
                    if (running) {
                        warm_fox_run(f + 1, FOX_LOOKAHEAD, 1);
                        displayed = fox_run_image(f);
                    } else if (gpu_texture_ready(background))
                        displayed = background;
                    for (int i = 0; feed_count > 1 && i < feed_count; ++i)
                        if (feeds[i] != a) {
                            int handle = scene_art(51, feeds[i], 0);
                            if (handle != 591)
                                gpu_mark_streamed_texture(handle);
                            gpu_queue_prefetch(handle);
                            if (displayed < 0 && gpu_texture_ready(handle))
                                displayed = handle;
                        }
                    if (displayed < 0)
                        for (int v = 0; v < variant_count && displayed < 0; ++v) {
                            int handle = scene_art(51, variants[v], 0);
                            if (gpu_texture_ready(handle))
                                displayed = handle;
                        }
                    int anchor = scene_art(51, variants[0], 0);
                    if (displayed < 0 && !running && variant_count > 1 &&
                        !gpu_texture_failed(anchor)) {
                        /* Finish one stable read even if flicker swaps the chosen variant. */
                        gpu_queue_focus(anchor);
                        gpu_queue_warm(background);
                    } else {
                        gpu_queue_focus(background);
                    }
                    unsigned camera_bit = 1u << g->camera;
                    if (displayed >= 0) {
                        last_camera_feed[g->camera] = displayed;
                        known_camera_feeds |= camera_bit;
                    } else if ((known_camera_feeds & camera_bit) &&
                               !(game_camera_view(g) == 42 &&
                                 g->position[2] == game_camera_waypoint(g)) &&
                               gpu_texture_ready(last_camera_feed[g->camera])) {
                        displayed = last_camera_feed[g->camera];
                    }
                    if (displayed >= 0) {
                        const ImageDef *im = scene_image(displayed);
                        if (im)
                            image(displayed, (-game_camera_pan(g) - im->hotspot_x) * .75f,
                                  2 - im->hotspot_y * .75f, im->width * .75f, im->height * .75f,
                                  0xffffffffu, game_panorama(&g->save.options));
                    }
                }
                unsigned noise = g->static_ms ? 36 + 164 * g->static_ms / CAMERA_MOVE_STATIC_MS : 36;
                if (!audio_only && displayed < 0)
                    noise = 164;
                camera_noise(ms, (noise << 24) | 0xffffffu);
                /* Keep the office and camera-static animation warm while watching. */
                gpu_queue_prefetch(591);
                if (phase == G_PLAY)
                    prepare_camera_feeds(g, 0, audio_only || displayed >= 0);
                art(74, 0, 0, 848, 313, 0, 1, 0);
                camera_cut(g->camera_cut_ms);
                art(50, 0, (int)((g->elapsed - g->monitor_opened_ms) / 500), 92, 76, 0, 1, 0);
                image(120, 12, 14, 935.25f, 1.5f, 0xffffffffu, 0);
                image(120, 12, 528.5f, 935.25f, 1.5f, 0xffffffffu, 0);
                image(120, 12, 14, 1.5f, 516, 0xffffffffu, 0);
                image(120, 945.75f, 14, 1.5f, 516, 0xffffffffu, 0);
                for (int i = 0; i < 11; ++i)
                    art(camera_map[i].object, g->camera == i ? 12 : 0,
                        (int)((g->elapsed - g->camera_selected_ms) * 3u * 60 / 100000),
                        camera_map[i].x, camera_map[i].y, 0, 1, 0);
                art(87, camera_map[g->camera].label, 0, 832, 292, 0, 1, 0);
                if (g->camera == 9)
                    art(86, 0, 0, 384, 69, 0, 1, 0);
                /* Fusion speed 2 at 60 Hz advances one frame every 50 ticks. */
                art(MAP_DOT_OBJECT, 0, (int)((screen_age * 3 / 2500) % 2), 1028, 657, 0, 1, 0);
                if (g->fox == 0 && g->camera == 2)
                    forced(g, "/piratecove", 0);
                if (a == 23)
                    forced(g, "23", (clock_time / 3000) % 5);
                if (a >= 69 && a <= 72) {
                    const int steps[] = {9, 8, 7, 8};
                    char key[4];
                    key[0] = '7';
                    key[1] = (char)('0' + a - 70);
                    key[2] = 0;
                    if (a == 69) {
                        key[0] = '6';
                        key[1] = '9';
                    }
                    forced(g, key, (clock_time / 3000) % (unsigned)steps[a - 69]);
                }
                if (a == 68)
                    forced(g, "68", 0);
                if (a == 73)
                    forced(g, "73", 0);
                if (g->save.options.radar)
                    radar_map(g);
            } else
                room(g);
            if (g->monitor_ms)
                art_animation(g->monitor ? 69 : 73, 0, g->monitor_ms, 30, 0, 0, 0, 0, 1);
            hud(g);
            phone_subtitle(g, phone_ms);
            if (g->hallucination_left) {
                const int frames[] = {525, 5, 7, 5};
                for (int i = 0; i < 4; ++i)
                    gpu_queue_resident(frames[i]);
                gpu_queue_resident(194);
                if (g->hallucination_roll == 1 && gpu_texture_ready(525) && gpu_texture_ready(5) &&
                    gpu_texture_ready(7)) {
                    int f = (int)(g->elapsed * 45 / 1000) % 4;
                    screen(194, 0xffffffffu);
                    sprite_at(frames[f], f == 3 ? -257 : 0, f == 3 ? -246 : 0);
                }
            }
        }
        if (phase == G_PAUSE) {
            screen(194, 0xe0000000u);
            art(14, 0, 0, 100, 280 + g->selection * 64, 0, 1, 0);
        } else if (phase == G_HELP)
            screen(194, 0xf0000000u);
    } else if (phase == G_OUTAGE)
        outage_room(g, ms);
    else if (phase == G_CREEPY_START) {
        image(211, 207, 2, 569.25f, 540, 0xffffffffu, 0);
        gpu_queue_resident(192);
        if (g->phase_ms >= 9500) {
            sprite_at(192, 510, 192);
            sprite_at(192, 804, 196);
        }
    } else if (phase == G_CREEPY_END)
        screen(548, 0xffffffffu);
    else if (phase == G_SCARE)
        draw_scare(g);
    else if (phase == G_DEAD) {
        if (g->phase_ms < DEAD_STATIC_MS + DEAD_REVEAL_MS) {
            for (unsigned i = 0; i < sizeof(camera_noise_images) / sizeof(*camera_noise_images); ++i)
                gpu_queue_resident(camera_noise_images[i]);
            gpu_queue_warm(358);
            gpu_queue_warm(471);
        }
        if (g->phase_ms >= DEAD_STATIC_MS) {
            screen(358, 0xffffffffu);
            image(471, 784.5f, 497, 154.5f, 20.25f, 0xffffffffu, 0);
        }
        if (g->phase_ms < DEAD_STATIC_MS + DEAD_REVEAL_MS) {
            unsigned opacity = g->phase_ms <= DEAD_STATIC_MS ? 255 :
                (DEAD_STATIC_MS + DEAD_REVEAL_MS - g->phase_ms) * 255 / DEAD_REVEAL_MS;
            camera_noise(ms, (opacity << 24) | 0xffffffu);
        } else if (g->phase_ms > DEAD_DURATION_MS - DEAD_FADE_MS) {
            unsigned alpha = (g->phase_ms - (DEAD_DURATION_MS - DEAD_FADE_MS)) * 255 / DEAD_FADE_MS;
            screen(194, ((alpha < 255 ? alpha : 255) << 24) | 0xffffffu);
        }
    } else if (phase == G_ENDING) {
        unsigned fade_start = ENDING_HOLD_MS - CINEMATIC_NUDGE_MS * (unsigned)g->cinematic_tapped;
        screen(g->night == 5 ? 58 : g->night == 6 ? 39 : 126, 0xffffffffu);
        forced(g,
               g->night == 5   ? "/12-the end"
               : g->night == 6 ? "/14-the end 2"
                               : "/16-the end 3",
               (g->phase_ms / 3000) % (g->night == 7 ? 4 : 3));
        if (g->phase_ms > fade_start) {
            unsigned alpha = (g->phase_ms - fade_start) * 255 / ENDING_FADE_MS;
            screen(194, ((alpha < 255 ? alpha : 255) << 24) | 0xffffffu);
        }
    } else if (phase != G_WIN) {
        screen(scene_art(9, 0, ms / 100), 0x65ffffffu);
    }
    if (phase == G_WIN) {
        /* Scene 08 moves the 5 by (+8, -112) and sets the 6 relative to it. */
        float roll = g->phase_ms <= WIN_ROLL_START_MS ? 0.0f
                     : g->phase_ms >= WIN_CHEER_MS    ? 1.0f
                     : (g->phase_ms - WIN_ROLL_START_MS) / (float)WIN_ROLL_MS;
        if (fading_win)
            screen(194, ((g->phase_ms * 255 / WIN_ROLL_START_MS) << 24) | 0xffffffu);
        sprite_at(350, 544 + 8 * roll, 298 - 112 * roll);
        if (!fading_win) {
            sprite_at(351, 548 + 8 * roll, 408 - 112 * roll);
            image(194, 0, 2, 960, 223.5f, 0xffffffffu, 0);
            image(194, 0, 279.5f, 960, 262.5f, 0xffffffffu, 0);
        }
        sprite_at(352, 640, 296);
        if (g->phase_ms > WIN_DURATION_MS - ENDING_FADE_MS) {
            unsigned alpha = (g->phase_ms - (WIN_DURATION_MS - ENDING_FADE_MS)) *
                             255 / ENDING_FADE_MS;
            screen(194, ((alpha < 255 ? alpha : 255) << 24) | 0xffffffu);
        }
    }
    gpu_queue_prepare();
    return title_ready;
}
static void text(int x, int y, const char *s) {
    gpu_text(x, y, s, 0xffffffffu);
}
static void draw_texture_error(void) {
    int failed = asset_stream_failed_handle();
    if (failed >= 0) {
        char message[96];
        if (failed >= 7000)
            snprintf(message, sizeof(message), "Cannot read ui/%04d.rgba", failed);
        else if (failed >= 1024)
            snprintf(message, sizeof(message), "Cannot read subtitle data");
        else
            snprintf(message, sizeof(message), "Cannot read sprites/%04d.rgba", failed);
        text(150, 30, message);
    } else if (gpu_texture_errors()) {
        text(150, 30, "Texture memory error");
    }
}
void game_view_draw(const Game *g, unsigned fps, int save_error) {
    gpu_queue_draw();
    if (night_loading) {
        draw_texture_error();
        return;
    }
    char s[96];
    int p = g->phase;
    if (android_menu_phase(p)) {
        if (p == G_TITLE || p == G_CONFIRM_NEW) {
            text(704, 26, "Ported by nox");
            text(704, 50, "Update 9 (v1.0.9)");
        }
        if (p == G_EXTRAS)
            android_menu_draw_extras_status(g);
        if (p == G_OPTIONS || p == G_CONTROL_OPTIONS || p == G_VITA_OPTIONS)
            android_menu_draw_controls(g);
        if (g->diagnostics) {
            GpuStats st;
            gpu_get_stats(&st);
            snprintf(s, sizeof(s), "FPS %u PREP %u UP %u DRAW %u WAIT %u PRES %u MS", fps,
                     st.prepare_us / 1000, st.upload_us / 1000, st.draw_us / 1000,
                     st.sync_us / 1000, st.present_us / 1000);
            text(12, 527, s);
        }
        if (save_error)
            text(150, 8, "Save failed - check free space");
        draw_texture_error();
        return;
    }
    if (p == G_PAUSE) {
        if (g->pause_action) {
            text(PAUSE_X, 125, g->pause_action == PAUSE_EXIT ? "Exit application?" : "Return to title?");
            text(PAUSE_X, 149, "Your current night will be lost.");
            text(PAUSE_X, PAUSE_Y, "Cancel");
            text(PAUSE_X, PAUSE_Y + PAUSE_ROW,
                 g->pause_action == PAUSE_EXIT ? "Exit application" : "Return to title");
        } else {
            text(PAUSE_X, 125, "Paused");
            const char *items[] = {"Resume", "Options", "Return to title", "Exit application"};
            for (int i = 0; i < PAUSE_COUNT; ++i)
                text(PAUSE_X, PAUSE_Y + i * PAUSE_ROW, items[i]);
        }
    } else if (p == G_HELP) {
        const GameOptions *o = &g->save.options;
        int row = 58;
        for (int i = 0; i < CONTROL_ACTION_COUNT; ++i)
            if (game_control_binding(o, i) != BUTTON_NONE) {
                snprintf(s, sizeof(s), "%s: %s", game_control_action_name(i),
                         game_control_button_name(o, i));
                text(65, row, s);
                row += 32;
            }
        const char *help[] = {"D-pad: Camera direction / office left-right",
                              "Left stick: Look around office",
                              "Start: Pause    Select: Help",
                              "Touch: Hold the screen edges to look",
                              "Tap the panels, monitor bar or camera map"};
        for (int i = 0; i < 5; ++i)
            text(65, row + 20 + i * 32, help[i]);
    }
    if (g->diagnostics && p != G_SCARE) {
        GpuStats st;
        gpu_get_stats(&st);
        snprintf(s, sizeof(s), "FPS %u PREP %u UP %u DRAW %u WAIT %u PRES %u MS", fps,
                 st.prepare_us / 1000, st.upload_us / 1000, st.draw_us / 1000, st.sync_us / 1000,
                 st.present_us / 1000);
        text(12, 527, s);
        snprintf(s, sizeof(s), "CACHE %u MB  LOADS %u  PENDING %u  IO %u MS",
                 st.cache_bytes / 1048576, st.loads, st.pending, st.read_us / 1000);
        text(12, 8, s);
    }
    if (save_error)
        text(150, 8, "Save failed - check free space");
    draw_texture_error();
}
int game_touch(Game *g, int x, int y, int initial) {
    if (android_menu_phase(g->phase)) {
        if (initial && g->phase == G_WARNING)
            game_input(g, IN_OK, 0, 0);
        return 0;
    }
    if (g->phase == G_OUTAGE && g->outage_stage < 2)
        return x < 120 ? IN_LEFT : x > 840 ? IN_RIGHT : 0;
    if (g->phase == G_PLAY) {
        if (initial && x >= 20 && x < 112 && y >= 18 && y < 44 && game_phone_can_mute(g)) {
            game_input(g, IN_DIRECT_MUTE, 0, 0);
            return 0;
        }
        if (x >= 180 && x < 654 && y >= 480 && y < 542) {
            if (initial)
                game_input(g, IN_DIRECT_MONITOR, IN_TOUCH_MONITOR_HELD, 0);
            return IN_TOUCH_MONITOR_HELD;
        }
        if (g->monitor_ms)
            return 0;
        if (g->monitor) {
            game_select_camera(g, camera_map_hit(x, y));
            return 0;
        }

        float world_x = x / .75f + g->pan, view_y = (float)y;
        int perspective = game_panorama(&g->save.options);
        if (perspective)
            view_y = 272 + (view_y - 272) / office_height_scale((float)x, 480.0f, perspective);
        float world_y = (view_y - 2) / .75f;
        int side = game_office_side(g);
        if (side >= 0) {
            const ImageDef *panel = scene_image(scene_art(side ? 66 : 62, 0, 0));
            if (panel) {
                float left = (side ? 1546 : 48) - panel->hotspot_x;
                float top = (side ? 400 : 390) - panel->hotspot_y;
                if (world_x >= left - 12 && world_x < left + panel->width + 12 &&
                    world_y >= top - 8 && world_y < top + panel->height + 8) {
                    if (initial)
                        game_input(g, world_y >= top + panel->height * .5f ? IN_DIRECT_LIGHT
                                                                          : IN_DIRECT_DOOR,
                                   0, 0);
                    return 0;
                }
            }
        }
        /* APK honk.Active (117): anchor (678,240), 16x16 scaled to 50x50. */
        if (initial && world_x >= 653 && world_x < 703 && world_y >= 215 && world_y < 265)
            game_sound(g, 36, 7, 0, 100);
        if (x < 120)
            return IN_LEFT;
        if (x > 840)
            return IN_RIGHT;
        return 0;
    }
    if (!initial)
        return 0;
    if (g->phase == G_PAUSE) {
        int rows = g->pause_action ? 2 : PAUSE_COUNT;
        for (int i = 0; i < rows; ++i) {
            int top = PAUSE_Y + i * PAUSE_ROW;
            if (x >= PAUSE_X - 12 && x < PAUSE_X + PAUSE_HIT_WIDTH &&
                y >= top - 8 && y < top + 22) {
                g->selection = i;
                game_input(g, IN_OK, 0, 0);
                break;
            }
        }
    } else if (g->phase == G_NEWSPAPER || g->phase == G_ENDING || g->phase == G_HELP)
        game_input(g, IN_OK, 0, 0);
    return 0;
}

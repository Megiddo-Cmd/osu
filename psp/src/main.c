/* Native MVP entry point. The C# source is not executed on PSP; the Circle
 * behavior translated here cites the exact ppy/osu commit in osu_rules.c. */
#include <pspkernel.h>
#include <pspthreadman.h>
#include <stdio.h>
#include <string.h>
#include "beatmap.h"
#include "mode_input.h"
#include "osu_rules.h"
#include "psp_input.h"
#include "psp_ui.h"

PSP_MODULE_INFO("osu!lazer PSP Native MVP", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER);

static Beatmap g_beatmap;
static unsigned char g_judged[BEATMAP_MAX_CIRCLES];
static OsuHitWindows g_windows;
static char g_feedback[16];
static int g_hit_count;
static int g_miss_count;
static int g_loaded;
static int g_paused;
static int g_finished;
static SceInt64 g_start_usec;
static SceInt64 g_pause_usec;
static SceInt64 g_paused_total_usec;

static int load_first_beatmap(void)
{
    static const char *paths[] = {
        "Example.osu",
        "beatmap.osu",
        "ms0:/PSP/GAME/OSUPSP/Example.osu",
        "ms0:/PSP/GAME/OSUPSP/beatmap.osu"
    };
    unsigned int i;
    for (i = 0; i < sizeof(paths) / sizeof(paths[0]); ++i) {
        if (beatmap_load_osu(paths[i], &g_beatmap) == 0) return 1;
    }
    return 0;
}

static double chart_time_now(SceInt64 now)
{
    SceInt64 effective_now = g_paused ? g_pause_usec : now;
    return (double)(effective_now - g_start_usec - g_paused_total_usec) / 1000.0;
}

static int all_circles_judged(void)
{
    int i;
    for (i = 0; i < g_beatmap.circle_count; ++i)
        if (!g_judged[i]) return 0;
    return 1;
}

static void update_auto_misses(double chart_time_ms)
{
    int i;
    for (i = 0; i < g_beatmap.circle_count; ++i) {
        if (!g_judged[i] && chart_time_ms - g_beatmap.circles[i].time_ms > g_windows.meh_ms) {
            g_judged[i] = 1;
            ++g_miss_count;
            strncpy(g_feedback, "MISS", sizeof(g_feedback) - 1);
            g_feedback[sizeof(g_feedback) - 1] = '\0';
        }
    }
    if (all_circles_judged()) g_finished = 1;
}

static void handle_circle_press(const PspInputFrame *input, int click_pressed,
                                double chart_time_ms, double circle_radius)
{
    const double field_scale = 272.0 / 384.0;
    const double field_left = (480.0 - 512.0 * field_scale) / 2.0;
    double pointer_x = ((double)input->pointer_x - field_left) / field_scale;
    double pointer_y = (double)input->pointer_y / field_scale;
    int i;

    if (!click_pressed) return;
    for (i = 0; i < g_beatmap.circle_count; ++i) {
        const BeatmapCircle *circle = &g_beatmap.circles[i];
        double offset;
        OsuHitResult result;
        if (g_judged[i]) continue;
        if (!osu_hit_circle_contains(pointer_x, pointer_y,
                                     circle->x, circle->y, circle_radius))
            continue;
        offset = chart_time_ms - circle->time_ms;
        result = osu_hit_result_for(offset, &g_windows);
        if (result == OSU_HIT_NONE) continue;
        g_judged[i] = 1;
        if (result == OSU_HIT_MISS) ++g_miss_count;
        else ++g_hit_count;
        strncpy(g_feedback, osu_hit_result_name(result), sizeof(g_feedback) - 1);
        g_feedback[sizeof(g_feedback) - 1] = '\0';
        break;
    }
    if (all_circles_judged()) g_finished = 1;
}

int main(void)
{
    int running = 1;
    double preempt_ms = 1200.0;
    double fade_in_ms = 400.0;
    double circle_radius = 64.0;

    psp_input_init();
    psp_ui_init();
    g_loaded = load_first_beatmap();
    if (g_loaded) {
        osu_hit_windows_set_difficulty(g_beatmap.overall_difficulty, &g_windows);
        preempt_ms = osu_preempt_time_ms(g_beatmap.approach_rate);
        fade_in_ms = osu_fade_in_time_ms(preempt_ms);
        circle_radius = osu_circle_radius(g_beatmap.circle_size);
        g_start_usec = sceKernelGetSystemTimeWide();
        g_feedback[0] = '\0';
    }

    while (running) {
        PspInputFrame input = psp_input_poll();
        ModeInput standard_input = mode_input_map(&input, OSU_MODE_STANDARD, 4);
        SceInt64 now = sceKernelGetSystemTimeWide();
        double chart_time_ms = 0.0;

        if (input.pressed & PSP_BTN_CIRCLE) running = 0;
        if (!g_loaded) {
            psp_ui_begin_frame();
            psp_ui_render_message("NO MAP FOUND", "USE EXAMPLE OSU OR BEATMAP OSU");
            psp_ui_end_frame();
            continue;
        }

        if (input.pressed & PSP_BTN_START) {
            if (!g_paused) {
                g_paused = 1;
                g_pause_usec = now;
            } else {
                g_paused_total_usec += now - g_pause_usec;
                g_paused = 0;
            }
        }

        chart_time_ms = chart_time_now(now);
        if (!g_paused && !g_finished) {
            /* Upstream DrawableHitCircle checks automatic misses each update
               before later input can affect an already-judged object. */
            update_auto_misses(chart_time_ms);
            handle_circle_press(&input, (int)standard_input.standard_click,
                                chart_time_ms, circle_radius);
        }

        psp_ui_begin_frame();
        psp_ui_render_gameplay(&g_beatmap, g_judged, chart_time_ms,
                               preempt_ms, fade_in_ms, circle_radius,
                               input.pointer_x, input.pointer_y,
                               g_hit_count, g_miss_count, g_paused,
                               g_finished ? "RESULT" : g_feedback);
        psp_ui_end_frame();
    }

    psp_ui_shutdown();
    sceKernelExitGame();
    return 0;
}

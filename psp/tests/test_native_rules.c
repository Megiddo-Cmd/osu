#include "beatmap.h"
#include "mode_input.h"
#include "osu_rules.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void test_hit_windows(void)
{
    OsuHitWindows w;
    osu_hit_windows_set_difficulty(5.0, &w);
    assert(w.great_ms == 49.5);
    assert(w.ok_ms == 99.5);
    assert(w.meh_ms == 149.5);
    assert(w.miss_ms == 400.0);
    assert(osu_hit_result_for(49.5, &w) == OSU_HIT_GREAT);
    assert(osu_hit_result_for(-49.5, &w) == OSU_HIT_GREAT);
    assert(osu_hit_result_for(49.5001, &w) == OSU_HIT_OK);
    assert(osu_hit_result_for(99.5, &w) == OSU_HIT_OK);
    assert(osu_hit_result_for(99.5001, &w) == OSU_HIT_MEH);
    assert(osu_hit_result_for(149.5, &w) == OSU_HIT_MEH);
    assert(osu_hit_result_for(149.5001, &w) == OSU_HIT_MISS);
    assert(osu_hit_result_for(400.0, &w) == OSU_HIT_MISS);
    assert(osu_hit_result_for(400.0001, &w) == OSU_HIT_NONE);

    osu_hit_windows_set_difficulty(0.0, &w);
    assert(w.great_ms == 79.5 && w.ok_ms == 139.5 && w.meh_ms == 199.5);
    osu_hit_windows_set_difficulty(10.0, &w);
    assert(w.great_ms == 19.5 && w.ok_ms == 59.5 && w.meh_ms == 99.5);
}

static void test_ar_cs_and_distance(void)
{
    assert(osu_preempt_time_ms(0.0) == 1800.0);
    assert(osu_preempt_time_ms(5.0) == 1200.0);
    assert(osu_preempt_time_ms(10.0) == 450.0);
    assert(osu_preempt_time_ms(5.5) == 1125.0);
    assert(osu_fade_in_time_ms(450.0) == 400.0);
    assert(osu_fade_in_time_ms(225.0) == 200.0);
    assert(osu_circle_radius(4.0) > 36.49 && osu_circle_radius(4.0) < 36.50);
    assert(osu_circle_radius(0.0) > osu_circle_radius(10.0));
    assert(osu_hit_circle_contains(10.0, 0.0, 0.0, 0.0, 10.0));
    assert(!osu_hit_circle_contains(10.001, 0.0, 0.0, 0.0, 10.0));
}

static void test_beatmap(void)
{
    Beatmap map;
    assert(beatmap_load_osu("Example.osu", &map) == 0);
    assert(map.mode == 0);
    assert(map.circle_count == 4);
    assert(map.skipped_object_count == 2);
    assert(map.circle_size == 4.0f);
    assert(map.overall_difficulty == 5.0f);
    assert(map.approach_rate == 5.0f);
    assert(map.circles[0].time_ms == 1000);
    assert(map.circles[3].x == 240 && map.circles[3].y == 184);
}

static void test_mode_mappings(void)
{
    PspInputFrame in;
    ModeInput out;
    memset(&in, 0, sizeof(in));

    in.pressed = PSP_BTN_R;
    out = mode_input_map(&in, OSU_MODE_STANDARD, 4);
    assert(out.standard_click == 1);

    in.pressed = PSP_BTN_LEFT | PSP_BTN_UP | PSP_BTN_TRIANGLE | PSP_BTN_CIRCLE;
    in.held = in.pressed;
    out = mode_input_map(&in, OSU_MODE_MANIA, 4);
    assert(out.mania_pressed_lanes == 0x0fu && out.mania_held_lanes == 0x0fu);

    in.pressed = PSP_BTN_CIRCLE | PSP_BTN_R;
    in.held = in.pressed;
    out = mode_input_map(&in, OSU_MODE_TAIKO, 4);
    assert(out.taiko_pressed == (TAIKO_HIT_DON | TAIKO_HIT_KAT));

    memset(&in, 0, sizeof(in));
    in.analog_x = 16;
    assert(mode_input_map(&in, OSU_MODE_CATCH, 4).catch_direction == -1);
    in.analog_x = 240;
    assert(mode_input_map(&in, OSU_MODE_CATCH, 4).catch_direction == 1);
    in.analog_x = 128;
    in.held = PSP_BTN_LEFT;
    assert(mode_input_map(&in, OSU_MODE_CATCH, 4).catch_direction == -1);
    in.held = PSP_BTN_RIGHT;
    assert(mode_input_map(&in, OSU_MODE_CATCH, 4).catch_direction == 1);
}

int main(void)
{
    test_hit_windows();
    test_ar_cs_and_distance();
    test_beatmap();
    test_mode_mappings();
    puts("native MVP host tests: PASS");
    return 0;
}

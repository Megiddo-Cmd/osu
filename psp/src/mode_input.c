/* Controls-only mappings; mode gameplay itself is outside the Circle MVP. */
#include "mode_input.h"

typedef struct { unsigned int mask; } LaneBinding;

static int get_lane_bindings(int keys, LaneBinding lanes[8])
{
    int i;
    for (i = 0; i < 8; ++i) lanes[i].mask = 0;
    /* DJMAX-style key ordering for the user's requested portable arrangement. */
    if (keys == 4) {
        lanes[0].mask = PSP_BTN_LEFT;
        lanes[1].mask = PSP_BTN_UP;
        lanes[2].mask = PSP_BTN_TRIANGLE;
        lanes[3].mask = PSP_BTN_CIRCLE;
    } else if (keys == 5) {
        lanes[0].mask = PSP_BTN_LEFT;
        lanes[1].mask = PSP_BTN_UP;
        lanes[2].mask = PSP_BTN_RIGHT | PSP_BTN_SQUARE;
        lanes[3].mask = PSP_BTN_TRIANGLE;
        lanes[4].mask = PSP_BTN_CIRCLE;
    } else if (keys == 6 || keys == 8) {
        lanes[0].mask = PSP_BTN_LEFT;
        lanes[1].mask = PSP_BTN_UP;
        lanes[2].mask = PSP_BTN_RIGHT;
        lanes[3].mask = PSP_BTN_SQUARE;
        lanes[4].mask = PSP_BTN_TRIANGLE;
        lanes[5].mask = PSP_BTN_CIRCLE;
        if (keys == 8) {
            lanes[6].mask = PSP_BTN_L;
            lanes[7].mask = PSP_BTN_R;
        }
    } else return 0;
    return keys;
}

ModeInput mode_input_map(const PspInputFrame *input, int mode, int mania_keys)
{
    ModeInput result = {0, 0, 0, 0, 0, 0};
    LaneBinding lanes[8];
    int i, count;
    if (!input) return result;

    if (mode == OSU_MODE_STANDARD) {
        result.standard_click = (input->pressed & PSP_BTN_R) != 0;
    } else if (mode == OSU_MODE_MANIA) {
        count = get_lane_bindings(mania_keys, lanes);
        for (i = 0; i < count; ++i) {
            if (input->held & lanes[i].mask) result.mania_held_lanes |= 1u << i;
            if (input->pressed & lanes[i].mask) result.mania_pressed_lanes |= 1u << i;
        }
    } else if (mode == OSU_MODE_TAIKO) {
        /* PSP Taiko layout: D-pad Left/Circle = Don; L/R = Katsu. */
        unsigned int don_mask = PSP_BTN_LEFT | PSP_BTN_CIRCLE;
        unsigned int kat_mask = PSP_BTN_L | PSP_BTN_R;
        if (input->held & don_mask) result.taiko_held |= TAIKO_HIT_DON;
        if (input->held & kat_mask) result.taiko_held |= TAIKO_HIT_KAT;
        if (input->pressed & don_mask) result.taiko_pressed |= TAIKO_HIT_DON;
        if (input->pressed & kat_mask) result.taiko_pressed |= TAIKO_HIT_KAT;
    } else if (mode == OSU_MODE_CATCH) {
        int left = (input->held & PSP_BTN_LEFT) != 0 || input->analog_x < 64;
        int right = (input->held & PSP_BTN_RIGHT) != 0 || input->analog_x > 192;
        result.catch_direction = right - left;
    }
    return result;
}

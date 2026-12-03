#include "mode_input.h"

#define TAIKO_DON_MASK (INPUT_LEFT | INPUT_BACK) /* D-pad Left / Circle */
#define TAIKO_KAT_MASK (INPUT_LTRIGGER | INPUT_CLICK) /* L / R */

typedef struct { unsigned int mask; } LaneBinding;

static int get_lane_bindings(int keys, LaneBinding lanes[8])
{
    int i;
    for (i = 0; i < 8; ++i) lanes[i].mask = 0;
    if (keys == 4) {
        lanes[0].mask = INPUT_LEFT;
        lanes[1].mask = INPUT_UP;
        lanes[2].mask = INPUT_TRIANGLE;
        lanes[3].mask = INPUT_BACK; /* Circle */
    } else if (keys == 5) {
        lanes[0].mask = INPUT_LEFT;
        lanes[1].mask = INPUT_UP;
        lanes[2].mask = INPUT_RIGHT | INPUT_SQUARE; /* Either key activates the center lane */
        lanes[3].mask = INPUT_TRIANGLE;
        lanes[4].mask = INPUT_BACK;
    } else if (keys == 6 || keys == 8) {
        lanes[0].mask = INPUT_LEFT;
        lanes[1].mask = INPUT_UP;
        lanes[2].mask = INPUT_RIGHT;
        lanes[3].mask = INPUT_SQUARE;
        lanes[4].mask = INPUT_TRIANGLE;
        lanes[5].mask = INPUT_BACK;
        if (keys == 8) {
            lanes[6].mask = INPUT_LTRIGGER;
            lanes[7].mask = INPUT_CLICK; /* R is a Mania lane here, not a standard click */
        }
    } else {
        return 0;
    }
    return keys;
}

ModeInput mode_input_map(const PspInputFrame *input, int mode, int mania_keys)
{
    ModeInput result;
    int i, count;
    LaneBinding lanes[8];
    result.mania_pressed_lanes = 0;
    result.mania_held_lanes = 0;
    result.taiko_pressed = 0;
    result.taiko_held = 0;
    result.catch_direction = 0;
    if (!input) return result;

    if (mode == OSU_MODE_MANIA) {
        count = get_lane_bindings(mania_keys, lanes);
        for (i = 0; i < count; ++i) {
            if (input->held & lanes[i].mask) result.mania_held_lanes |= 1u << i;
            if (input->pressed & lanes[i].mask) result.mania_pressed_lanes |= 1u << i;
        }
    } else if (mode == OSU_MODE_TAIKO) {
        if (input->held & TAIKO_DON_MASK) result.taiko_held |= TAIKO_HIT_DON;
        if (input->held & TAIKO_KAT_MASK) result.taiko_held |= TAIKO_HIT_KAT;
        if (input->pressed & TAIKO_DON_MASK) result.taiko_pressed |= TAIKO_HIT_DON;
        if (input->pressed & TAIKO_KAT_MASK) result.taiko_pressed |= TAIKO_HIT_KAT;
    } else if (mode == OSU_MODE_CATCH) {
        int left = (input->held & INPUT_LEFT) != 0;
        int right = (input->held & INPUT_RIGHT) != 0;
        result.catch_direction = right - left;
    }
    return result;
}

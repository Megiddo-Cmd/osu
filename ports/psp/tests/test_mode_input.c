#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/mode_input.h"

static PspInputFrame frame_with(unsigned int held, unsigned int pressed)
{
    PspInputFrame frame;
    memset(&frame, 0, sizeof(frame));
    frame.held = held;
    frame.pressed = pressed;
    return frame;
}

int main(void)
{
    PspInputFrame frame;
    ModeInput out;

    frame = frame_with(INPUT_LEFT | INPUT_UP | INPUT_TRIANGLE | INPUT_BACK,
                       INPUT_LEFT | INPUT_BACK);
    out = mode_input_map(&frame, OSU_MODE_MANIA, 4);
    assert(out.mania_held_lanes == 0x0fu);
    assert(out.mania_pressed_lanes == 0x09u);

    frame = frame_with(INPUT_RIGHT | INPUT_SQUARE, INPUT_SQUARE);
    out = mode_input_map(&frame, OSU_MODE_MANIA, 5);
    assert(out.mania_held_lanes == (1u << 2));
    assert(out.mania_pressed_lanes == (1u << 2));

    frame = frame_with(INPUT_LEFT | INPUT_UP | INPUT_RIGHT | INPUT_SQUARE |
                       INPUT_TRIANGLE | INPUT_BACK, INPUT_TRIANGLE);
    out = mode_input_map(&frame, OSU_MODE_MANIA, 6);
    assert(out.mania_held_lanes == 0x3fu);
    assert(out.mania_pressed_lanes == (1u << 4));

    frame = frame_with(INPUT_LTRIGGER | INPUT_CLICK, INPUT_CLICK);
    out = mode_input_map(&frame, OSU_MODE_MANIA, 8);
    assert(out.mania_held_lanes == ((1u << 6) | (1u << 7)));
    assert(out.mania_pressed_lanes == (1u << 7));

    frame = frame_with(INPUT_LEFT | INPUT_BACK | INPUT_LTRIGGER | INPUT_CLICK,
                       INPUT_BACK | INPUT_CLICK);
    out = mode_input_map(&frame, OSU_MODE_TAIKO, 4);
    assert(out.taiko_held == (TAIKO_HIT_DON | TAIKO_HIT_KAT));
    assert(out.taiko_pressed == (TAIKO_HIT_DON | TAIKO_HIT_KAT));
    frame = frame_with(INPUT_UP | INPUT_CONFIRM, INPUT_UP);
    out = mode_input_map(&frame, OSU_MODE_TAIKO, 4);
    assert(out.taiko_held == 0); /* unrelated buttons do not trigger a drum */

    frame = frame_with(INPUT_LEFT, 0);
    out = mode_input_map(&frame, OSU_MODE_CATCH, 4);
    assert(out.catch_direction == -1);
    frame = frame_with(INPUT_RIGHT, INPUT_RIGHT);
    out = mode_input_map(&frame, OSU_MODE_CATCH, 4);
    assert(out.catch_direction == 1);
    frame = frame_with(INPUT_LEFT | INPUT_RIGHT, 0);
    out = mode_input_map(&frame, OSU_MODE_CATCH, 4);
    assert(out.catch_direction == 0);

    out = mode_input_map(0, OSU_MODE_CATCH, 4);
    assert(out.catch_direction == 0 && out.mania_held_lanes == 0);
    puts("PASS: Mania 4B/5B/6B/8B, PSP Taiko Don/Kai, and Catch direction maps.");
    return 0;
}

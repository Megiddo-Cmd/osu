#ifndef OSU_PSP_MODE_INPUT_H
#define OSU_PSP_MODE_INPUT_H
#include "psp_input.h"

#define OSU_MODE_STANDARD 0
#define OSU_MODE_TAIKO 1
#define OSU_MODE_CATCH 2
#define OSU_MODE_MANIA 3
#define TAIKO_HIT_DON 0x01u
#define TAIKO_HIT_KAT 0x02u

typedef struct {
    unsigned int standard_click; /* R trigger press edge. */
    unsigned int mania_pressed_lanes;
    unsigned int mania_held_lanes;
    unsigned int taiko_pressed;
    unsigned int taiko_held;
    int catch_direction; /* -1 left, 0 neutral, +1 right. */
} ModeInput;

/* Mania supports 4B, 5B, 6B, and 8B mapping layouts. */
ModeInput mode_input_map(const PspInputFrame *input, int mode, int mania_keys);

#endif

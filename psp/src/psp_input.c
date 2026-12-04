/* PSP-specific physical input sampling; ruleset action bindings live in mode_input.c. */
#include "psp_input.h"
#include <pspctrl.h>
#include <string.h>

static int axis_to_pixel(unsigned char axis, int extent)
{
    return ((int)axis * (extent - 1) + 127) / 255;
}

void psp_input_init(void)
{
    SceCtrlData pad;
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    memset(&pad, 0, sizeof(pad));
    sceCtrlReadBufferPositive(&pad, 1);
}

PspInputFrame psp_input_poll(void)
{
    static unsigned int previous_held;
    SceCtrlData pad;
    PspInputFrame frame;
    unsigned int held = 0;
    memset(&pad, 0, sizeof(pad));
    sceCtrlReadBufferPositive(&pad, 1);

    if (pad.Buttons & PSP_CTRL_UP) held |= PSP_BTN_UP;
    if (pad.Buttons & PSP_CTRL_DOWN) held |= PSP_BTN_DOWN;
    if (pad.Buttons & PSP_CTRL_LEFT) held |= PSP_BTN_LEFT;
    if (pad.Buttons & PSP_CTRL_RIGHT) held |= PSP_BTN_RIGHT;
    if (pad.Buttons & PSP_CTRL_CROSS) held |= PSP_BTN_CROSS;
    if (pad.Buttons & PSP_CTRL_CIRCLE) held |= PSP_BTN_CIRCLE;
    if (pad.Buttons & PSP_CTRL_START) held |= PSP_BTN_START;
    if (pad.Buttons & PSP_CTRL_RTRIGGER) held |= PSP_BTN_R;
    if (pad.Buttons & PSP_CTRL_LTRIGGER) held |= PSP_BTN_L;
    if (pad.Buttons & PSP_CTRL_SQUARE) held |= PSP_BTN_SQUARE;
    if (pad.Buttons & PSP_CTRL_TRIANGLE) held |= PSP_BTN_TRIANGLE;
    if (pad.Buttons & PSP_CTRL_SELECT) held |= PSP_BTN_SELECT;

    frame.held = held;
    frame.pressed = held & ~previous_held;
    frame.analog_x = pad.Lx;
    frame.analog_y = pad.Ly;
    frame.pointer_x = axis_to_pixel(pad.Lx, 480);
    frame.pointer_y = axis_to_pixel(pad.Ly, 272);
    previous_held = held;
    return frame;
}

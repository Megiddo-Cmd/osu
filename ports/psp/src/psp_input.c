#include <pspctrl.h>
#include <string.h>
#include "psp_input.h"

#define ANALOG_LOW  64
#define ANALOG_HIGH 192

static unsigned int previous_held;

static int map_axis(unsigned char value, int pixels)
{
    int result = ((int)value * (pixels - 1) + 127) / 255;
    if (result < 0) result = 0;
    if (result >= pixels) result = pixels - 1;
    return result;
}

void psp_input_init(void)
{
    SceCtrlData pad;
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);
    memset(&pad, 0, sizeof(pad));
    sceCtrlReadBufferPositive(&pad, 1);
    previous_held = 0;
}

PspInputFrame psp_input_poll(void)
{
    SceCtrlData pad;
    PspInputFrame frame;
    unsigned int dpad = 0;
    unsigned int buttons = 0;

    memset(&pad, 0, sizeof(pad));
    sceCtrlReadBufferPositive(&pad, 1);

    if (pad.Buttons & PSP_CTRL_UP) dpad |= INPUT_UP;
    if (pad.Buttons & PSP_CTRL_DOWN) dpad |= INPUT_DOWN;
    if (pad.Buttons & PSP_CTRL_LEFT) dpad |= INPUT_LEFT;
    if (pad.Buttons & PSP_CTRL_RIGHT) dpad |= INPUT_RIGHT;
    if (pad.Ly < ANALOG_LOW) dpad |= INPUT_UP;
    if (pad.Ly > ANALOG_HIGH) dpad |= INPUT_DOWN;
    if (pad.Lx < ANALOG_LOW) dpad |= INPUT_LEFT;
    if (pad.Lx > ANALOG_HIGH) dpad |= INPUT_RIGHT;

    if (pad.Buttons & PSP_CTRL_CROSS) buttons |= INPUT_CONFIRM;
    if (pad.Buttons & PSP_CTRL_CIRCLE) buttons |= INPUT_BACK;
    if (pad.Buttons & PSP_CTRL_START) buttons |= INPUT_START;
    if (pad.Buttons & PSP_CTRL_RTRIGGER) buttons |= INPUT_CLICK;
    if (pad.Buttons & PSP_CTRL_LTRIGGER) buttons |= INPUT_LTRIGGER;
    if (pad.Buttons & PSP_CTRL_SQUARE) buttons |= INPUT_SQUARE;
    if (pad.Buttons & PSP_CTRL_TRIANGLE) buttons |= INPUT_TRIANGLE;
    if (pad.Buttons & PSP_CTRL_SELECT) buttons |= INPUT_SELECT;

    frame.held = dpad | buttons;
    frame.pressed = frame.held & ~previous_held;
    frame.pointer_x = map_axis(pad.Lx, PSP_POINTER_W);
    frame.pointer_y = map_axis(pad.Ly, PSP_POINTER_H);
    previous_held = frame.held;
    return frame;
}

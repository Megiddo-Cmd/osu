#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/psp_input.h"
#include "stubs/pspctrl.h"

static SceCtrlData mock_pad;

int sceCtrlSetSamplingCycle(int cycle) { (void)cycle; return 0; }
int sceCtrlSetSamplingMode(int mode) { (void)mode; return 0; }
int sceCtrlReadBufferPositive(SceCtrlData *data, int count)
{
    if (count > 0) *data = mock_pad;
    return count;
}

int main(void)
{
    PspInputFrame frame;
    memset(&mock_pad, 0, sizeof(mock_pad));
    mock_pad.Lx = 128;
    mock_pad.Ly = 128;
    psp_input_init();
    frame = psp_input_poll();
    assert(frame.pointer_x == 240 && frame.pointer_y == 136);
    assert((frame.pressed & INPUT_CLICK) == 0);

    mock_pad.Buttons = PSP_CTRL_RTRIGGER;
    frame = psp_input_poll();
    assert((frame.pressed & INPUT_CLICK) != 0);
    assert((frame.held & INPUT_CLICK) != 0);
    frame = psp_input_poll();
    assert((frame.pressed & INPUT_CLICK) == 0);
    assert((frame.held & INPUT_CLICK) != 0);

    mock_pad.Buttons = 0;
    frame = psp_input_poll();
    assert((frame.held & INPUT_CLICK) == 0);
    mock_pad.Buttons = PSP_CTRL_RTRIGGER;
    frame = psp_input_poll();
    assert((frame.pressed & INPUT_CLICK) != 0);

    mock_pad.Buttons = 0;
    mock_pad.Lx = 255;
    mock_pad.Ly = 0;
    frame = psp_input_poll();
    assert(frame.pointer_x == 479 && frame.pointer_y == 0);
    assert((frame.pressed & INPUT_RIGHT) != 0);
    assert((frame.pressed & INPUT_UP) != 0);
    mock_pad.Buttons = 0;
    (void)psp_input_poll();
    mock_pad.Buttons = PSP_CTRL_SELECT | PSP_CTRL_CIRCLE | PSP_CTRL_SQUARE | PSP_CTRL_TRIANGLE |
                       PSP_CTRL_LTRIGGER | PSP_CTRL_RTRIGGER | PSP_CTRL_LEFT;
    frame = psp_input_poll();
    assert((frame.held & (INPUT_SELECT | INPUT_BACK | INPUT_SQUARE | INPUT_TRIANGLE |
                          INPUT_LTRIGGER | INPUT_CLICK | INPUT_LEFT)) ==
                         (INPUT_SELECT | INPUT_BACK | INPUT_SQUARE | INPUT_TRIANGLE |
                          INPUT_LTRIGGER | INPUT_CLICK | INPUT_LEFT));
    puts("PASS: analog pointer, face/shoulder/D-pad sampling, and R-click semantics.");
    return 0;
}

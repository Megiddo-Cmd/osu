#ifndef PSPCTRL_TEST_STUB_H
#define PSPCTRL_TEST_STUB_H
#define PSP_CTRL_MODE_ANALOG 1
#define PSP_CTRL_UP 0x000010u
#define PSP_CTRL_RIGHT 0x000020u
#define PSP_CTRL_DOWN 0x000040u
#define PSP_CTRL_LEFT 0x000080u
#define PSP_CTRL_RTRIGGER 0x000200u
#define PSP_CTRL_START 0x000008u
#define PSP_CTRL_CIRCLE 0x002000u
#define PSP_CTRL_CROSS 0x004000u
#define PSP_CTRL_SELECT 0x000001u
#define PSP_CTRL_SQUARE 0x008000u
#define PSP_CTRL_TRIANGLE 0x010000u
#define PSP_CTRL_LTRIGGER 0x020000u

typedef struct {
    unsigned int Buttons;
    unsigned char Lx;
    unsigned char Ly;
} SceCtrlData;

int sceCtrlSetSamplingCycle(int cycle);
int sceCtrlSetSamplingMode(int mode);
int sceCtrlReadBufferPositive(SceCtrlData *data, int count);
#endif

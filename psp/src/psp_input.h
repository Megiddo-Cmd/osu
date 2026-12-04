#ifndef OSU_PSP_INPUT_H
#define OSU_PSP_INPUT_H

#define PSP_BTN_UP       0x00000001u
#define PSP_BTN_DOWN     0x00000002u
#define PSP_BTN_LEFT     0x00000004u
#define PSP_BTN_RIGHT    0x00000008u
#define PSP_BTN_CROSS    0x00000010u
#define PSP_BTN_CIRCLE   0x00000020u
#define PSP_BTN_START    0x00000040u
#define PSP_BTN_R        0x00000080u
#define PSP_BTN_L        0x00000100u
#define PSP_BTN_SQUARE   0x00000200u
#define PSP_BTN_TRIANGLE 0x00000400u
#define PSP_BTN_SELECT   0x00000800u

typedef struct {
    unsigned int pressed; /* Edge for physical buttons and D-pad directions. */
    unsigned int held;
    unsigned char analog_x; /* 0..255, raw slide-pad axis. */
    unsigned char analog_y;
    int pointer_x;          /* Analog stick mapped to 0..479. */
    int pointer_y;          /* Analog stick mapped to 0..271. */
} PspInputFrame;

void psp_input_init(void);
PspInputFrame psp_input_poll(void);

#endif

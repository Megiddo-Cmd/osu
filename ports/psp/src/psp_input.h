#ifndef PSP_INPUT_H
#define PSP_INPUT_H

#define INPUT_UP        0x0001u
#define INPUT_DOWN      0x0002u
#define INPUT_LEFT      0x0004u
#define INPUT_RIGHT     0x0008u
#define INPUT_CONFIRM   0x0010u
#define INPUT_BACK      0x0020u
#define INPUT_START     0x0040u
#define INPUT_CLICK     0x0080u /* R trigger: standard osu! click */
#define INPUT_LTRIGGER  0x0100u
#define INPUT_SQUARE    0x0200u
#define INPUT_TRIANGLE  0x0400u
#define INPUT_SELECT    0x0800u

#define PSP_POINTER_W 480
#define PSP_POINTER_H 272

typedef struct {
    unsigned int pressed; /* Per-frame press-edge events. */
    unsigned int held;    /* Current buttons/directions. */
    int pointer_x;        /* 0..479 */
    int pointer_y;        /* 0..271 */
} PspInputFrame;

void psp_input_init(void);
PspInputFrame psp_input_poll(void);

#endif

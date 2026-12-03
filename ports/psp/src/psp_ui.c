#include <pspdisplay.h>
#include <pspgu.h>
#include <pspkernel.h>
#include <string.h>
#include "mode_input.h"
#include "psp_ui.h"

#define SCREEN_W 480
#define SCREEN_H 272
#define BUF_WIDTH 512
#define VRAM_FRAME_0 ((void *)0x00000000)
#define VRAM_FRAME_1 ((void *)0x00088000)
#define VRAM_DEPTH   ((void *)0x00110000)

#define C_BG       0xff111a24u
#define C_PANEL    0xff202e3cu
#define C_PANEL2   0xff293d4fu
#define C_ACCENT   0xff55c9e8u
#define C_TEXT     0xffedf4f8u
#define C_MUTED    0xff9aafc0u

static unsigned int __attribute__((aligned(16))) gu_list[65536];

typedef struct __attribute__((packed)) {
    unsigned int color;
    short x, y, z;
} Vertex;

static const unsigned char font_letters[26][5] = {
    {0x7e,0x11,0x11,0x11,0x7e},{0x7f,0x49,0x49,0x49,0x36},
    {0x3e,0x41,0x41,0x41,0x22},{0x7f,0x41,0x41,0x22,0x1c},
    {0x7f,0x49,0x49,0x49,0x41},{0x7f,0x09,0x09,0x09,0x01},
    {0x3e,0x41,0x49,0x49,0x7a},{0x7f,0x08,0x08,0x08,0x7f},
    {0x00,0x41,0x7f,0x41,0x00},{0x20,0x40,0x41,0x3f,0x01},
    {0x7f,0x08,0x14,0x22,0x41},{0x7f,0x40,0x40,0x40,0x40},
    {0x7f,0x02,0x0c,0x02,0x7f},{0x7f,0x04,0x08,0x10,0x7f},
    {0x3e,0x41,0x41,0x41,0x3e},{0x7f,0x09,0x09,0x09,0x06},
    {0x3e,0x41,0x51,0x21,0x5e},{0x7f,0x09,0x19,0x29,0x46},
    {0x46,0x49,0x49,0x49,0x31},{0x01,0x01,0x7f,0x01,0x01},
    {0x3f,0x40,0x40,0x40,0x3f},{0x1f,0x20,0x40,0x20,0x1f},
    {0x3f,0x40,0x38,0x40,0x3f},{0x63,0x14,0x08,0x14,0x63},
    {0x07,0x08,0x70,0x08,0x07},{0x61,0x51,0x49,0x45,0x43}
};
static const unsigned char font_digits[10][5] = {
    {0x3e,0x51,0x49,0x45,0x3e},{0x00,0x42,0x7f,0x40,0x00},
    {0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4b,0x31},
    {0x18,0x14,0x12,0x7f,0x10},{0x27,0x45,0x45,0x45,0x39},
    {0x3c,0x4a,0x49,0x49,0x30},{0x01,0x71,0x09,0x05,0x03},
    {0x36,0x49,0x49,0x49,0x36},{0x06,0x49,0x49,0x29,0x1e}
};

static void draw_rect(int x, int y, int w, int h, unsigned int color)
{
    Vertex *v = (Vertex *)sceGuGetMemory(2 * sizeof(Vertex));
    v[0].color = v[1].color = color;
    v[0].x = (short)x;     v[0].y = (short)y;     v[0].z = 0;
    v[1].x = (short)(x+w); v[1].y = (short)(y+h); v[1].z = 0;
    sceGuDrawArray(GU_SPRITES, GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D,
                   2, 0, v);
}

static const unsigned char *glyph_columns(char input)
{
    static const unsigned char blank[5] = {0,0,0,0,0};
    static const unsigned char dash[5] = {0x08,0x08,0x08,0x08,0x08};
    static const unsigned char colon[5] = {0,0x36,0x36,0,0};
    static const unsigned char period[5] = {0,0x60,0x60,0,0};
    static const unsigned char slash[5] = {0x60,0x18,0x06,0x01,0};
    static const unsigned char question[5] = {0x02,0x01,0x51,0x09,0x06};
    char c = input;
    if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
    if (c >= 'A' && c <= 'Z') return font_letters[(int)(c - 'A')];
    if (c >= '0' && c <= '9') return font_digits[(int)(c - '0')];
    if (c == '-') return dash;
    if (c == ':') return colon;
    if (c == '.') return period;
    if (c == '/') return slash;
    if (c == '?') return question;
    return blank;
}

static void draw_text(int x, int y, const char *text, int scale, unsigned int color)
{
    int i, col, row;
    if (!text || scale < 1) return;
    for (i = 0; text[i] && x + (i * 6 + 5) * scale < SCREEN_W; ++i) {
        const unsigned char *bits = glyph_columns(text[i]);
        for (col = 0; col < 5; ++col) {
            for (row = 0; row < 7; ++row) {
                if (bits[col] & (1u << row))
                    draw_rect(x + (i * 6 + col) * scale, y + row * scale,
                              scale, scale, color);
            }
        }
    }
}

void psp_ui_init(void)
{
    sceGuInit();
    sceGuStart(GU_DIRECT, gu_list);
    sceGuDrawBuffer(GU_PSM_8888, VRAM_FRAME_0, BUF_WIDTH);
    sceGuDispBuffer(SCREEN_W, SCREEN_H, VRAM_FRAME_1, BUF_WIDTH);
    sceGuDepthBuffer(VRAM_DEPTH, BUF_WIDTH);
    sceGuOffset(2048 - SCREEN_W / 2, 2048 - SCREEN_H / 2);
    sceGuViewport(2048, 2048, SCREEN_W, SCREEN_H);
    sceGuScissor(0, 0, SCREEN_W, SCREEN_H);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDisable(GU_DEPTH_TEST);
    sceGuDisable(GU_CULL_FACE);
    sceGuShadeModel(GU_SMOOTH);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(GU_TRUE);
}

void psp_ui_begin_frame(void)
{
    sceGuStart(GU_DIRECT, gu_list);
    sceGuClearColor(C_BG);
    sceGuClear(GU_COLOR_BUFFER_BIT | GU_DEPTH_BUFFER_BIT);
}

void psp_ui_end_frame(void)
{
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuSwapBuffers();
}

void psp_ui_menu(int selected, const char *message)
{
    static const char *items[] = {"PLAY", "SONG SELECT", "MODE INPUTS", "SETTINGS", "EXIT"};
    int i;
    draw_rect(0, 0, SCREEN_W, 42, C_PANEL);
    draw_text(18, 13, "OSU PSP EDITION", 2, C_TEXT);
    draw_text(20, 60, "PSP-3000  /  480 X 272", 1, C_MUTED);
    for (i = 0; i < 5; ++i) {
        int y = 91 + i * 30;
        if (i == selected) {
            draw_rect(16, y - 5, 248, 24, C_PANEL2);
            draw_rect(16, y - 5, 4, 24, C_ACCENT);
        }
        draw_text(30, y, items[i], 1, i == selected ? C_ACCENT : C_TEXT);
    }
    draw_rect(315, 92, 137, 125, C_PANEL);
    draw_rect(352, 119, 62, 62, C_TEXT);
    draw_rect(360, 127, 46, 46, C_ACCENT);
    draw_rect(369, 136, 28, 28, C_PANEL2);
    if (message && message[0]) draw_text(20, 238, message, 1, C_ACCENT);
    draw_text(20, 258, "UP DOWN MOVE   X OK   O BACK", 1, C_MUTED);
}

void psp_ui_page(const char *title, const char *line1, const char *line2)
{
    draw_rect(0, 0, SCREEN_W, 42, C_PANEL);
    draw_text(18, 13, title ? title : "PAGE", 2, C_TEXT);
    draw_rect(22, 75, 436, 126, C_PANEL);
    draw_text(38, 100, line1 ? line1 : "", 1, C_ACCENT);
    draw_text(38, 128, line2 ? line2 : "", 1, C_TEXT);
    draw_text(20, 246, "X CONFIRM   O BACK   START EXIT", 1, C_MUTED);
}

void psp_ui_shutdown(void)
{
    sceGuDisplay(GU_FALSE);
    sceGuTerm();
}

void psp_ui_pointer(int x, int y, int pressed)
{
    unsigned int color = pressed ? 0xff65ffb2u : C_ACCENT;
    if (x < 0) x = 0;
    if (x >= SCREEN_W) x = SCREEN_W - 1;
    if (y < 0) y = 0;
    if (y >= SCREEN_H) y = SCREEN_H - 1;
    draw_rect(x - 7, y, 15, 1, color);
    draw_rect(x, y - 7, 1, 15, color);
    draw_rect(x - 2, y - 2, 5, 5, pressed ? C_TEXT : C_PANEL2);
}

void psp_ui_mode_demo(const char *title, int mode, int mania_keys,
                      unsigned int mania_lanes, unsigned int taiko_hits,
                      int catch_direction)
{
    int i;
    draw_rect(0, 0, SCREEN_W, 42, C_PANEL);
    draw_text(18, 13, title ? title : "MODE INPUT TEST", 2, C_TEXT);
    draw_rect(22, 64, 436, 150, C_PANEL);
    if (mode == OSU_MODE_MANIA) {
        int width = 340 / mania_keys;
        int left = (SCREEN_W - width * mania_keys) / 2;
        for (i = 0; i < mania_keys; ++i) {
            unsigned int color = (mania_lanes & (1u << i)) ? C_ACCENT : C_PANEL2;
            draw_rect(left + i * width + 2, 94, width - 4, 91, color);
            draw_text(left + i * width + width / 2 - 2, 194, "X", 1, C_TEXT);
        }
        draw_text(38, 76, "DJMAX-STYLE LANES - LEFT/RIGHT CHANGE KEYS", 1, C_MUTED);
    } else if (mode == OSU_MODE_TAIKO) {
        draw_rect(76, 101, 145, 78,
                  (taiko_hits & TAIKO_HIT_DON) ? 0xffe46a64u : C_PANEL2);
        draw_rect(259, 101, 145, 78,
                  (taiko_hits & TAIKO_HIT_KAT) ? 0xff67aee8u : C_PANEL2);
        draw_text(130, 132, "DON", 2, C_TEXT);
        draw_text(311, 132, "KAI", 2, C_TEXT);
        draw_text(67, 190, "LEFT / O", 1, C_MUTED);
        draw_text(280, 190, "L / R", 1, C_MUTED);
    } else if (mode == OSU_MODE_CATCH) {
        int catcher_x = 218 + catch_direction * 70;
        draw_rect(76, 128, 328, 5, C_MUTED);
        draw_rect(catcher_x, 103, 44, 25, C_ACCENT);
        draw_text(91, 151, "LEFT STICK OR D-PAD LEFT / RIGHT", 1, C_TEXT);
        draw_text(191, 181, catch_direction < 0 ? "MOVING LEFT" :
                  catch_direction > 0 ? "MOVING RIGHT" : "NEUTRAL", 1, C_ACCENT);
    } else {
        draw_text(38, 111, "STANDARD OSU: LEFT STICK MOVE", 1, C_TEXT);
        draw_text(38, 143, "R TRIGGER CLICK", 1, C_ACCENT);
    }
    draw_text(20, 246, "UP/DOWN MODE   LEFT/RIGHT KEYS   START BACK", 1, C_MUTED);
}

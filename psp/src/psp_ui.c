/* PSP GU presentation adapter. osu!standard Circle and approach-circle timing
 * originate in DrawableHitCircle.cs:190-207, OsuHitObject.cs:22-52, and
 * osu.Game.Rulesets.Osu/OsuRuleset.cs:490-509 at the pinned source commit.
 * This implements the MVP visual transforms only; skinning/animation parity is
 * not claimed. The playfield is uniformly fitted to PSP 480x272. */
#include "psp_ui.h"
#include <pspdisplay.h>
#include <pspgu.h>
#include <pspkernel.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#define SCREEN_W 480
#define SCREEN_H 272
#define BUF_WIDTH 512
#define VRAM_FRAME_0 ((void *)0x00000000)
#define VRAM_FRAME_1 ((void *)0x00088000)
#define VRAM_DEPTH   ((void *)0x00110000)
#define PI 3.14159265358979323846

#define C_BG       0xff111a24u
#define C_PANEL    0xff202e3cu
#define C_ACCENT   0xff55c9e8u
#define C_CIRCLE   0xffdf7a48u
#define C_CIRCLE_EDGE 0xfff4c9a6u
#define C_TEXT     0xffedf4f8u
#define C_MUTED    0xff9aafc0u
#define C_HIT      0xff71e7a5u
#define C_MISS     0xff6666eeu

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
    v[0].x = (short)x; v[0].y = (short)y; v[0].z = 0;
    v[1].x = (short)(x + w); v[1].y = (short)(y + h); v[1].z = 0;
    sceGuDrawArray(GU_SPRITES, GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D,
                   2, NULL, v);
}

static const unsigned char *glyph_columns(char input)
{
    static const unsigned char blank[5] = {0,0,0,0,0};
    static const unsigned char dash[5] = {0x08,0x08,0x08,0x08,0x08};
    static const unsigned char colon[5] = {0,0x36,0x36,0,0};
    static const unsigned char period[5] = {0,0x60,0x60,0,0};
    static const unsigned char slash[5] = {0x60,0x18,0x06,0x01,0};
    char c = input;
    if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
    if (c >= 'A' && c <= 'Z') return font_letters[(int)(c - 'A')];
    if (c >= '0' && c <= '9') return font_digits[(int)(c - '0')];
    if (c == '-') return dash;
    if (c == ':') return colon;
    if (c == '.') return period;
    if (c == '/') return slash;
    return blank;
}

static void draw_text(int x, int y, const char *text, int scale, unsigned int color)
{
    int i, col, row;
    if (!text || scale < 1) return;
    for (i = 0; text[i] && x + (i * 6 + 5) * scale < SCREEN_W; ++i) {
        const unsigned char *bits = glyph_columns(text[i]);
        for (col = 0; col < 5; ++col)
            for (row = 0; row < 7; ++row)
                if (bits[col] & (1u << row))
                    draw_rect(x + (i * 6 + col) * scale, y + row * scale,
                              scale, scale, color);
    }
}

static void draw_circle(float cx, float cy, float radius, unsigned int color)
{
    const int segments = 36;
    int i;
    Vertex *v = (Vertex *)sceGuGetMemory((segments + 2) * sizeof(Vertex));
    v[0].color = color;
    v[0].x = (short)cx; v[0].y = (short)cy; v[0].z = 0;
    for (i = 0; i <= segments; ++i) {
        double a = (2.0 * PI * i) / segments;
        v[i + 1].color = color;
        v[i + 1].x = (short)(cx + cos(a) * radius);
        v[i + 1].y = (short)(cy + sin(a) * radius);
        v[i + 1].z = 0;
    }
    sceGuDrawArray(GU_TRIANGLE_FAN,
                   GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D,
                   segments + 2, NULL, v);
}

static void draw_ring(float cx, float cy, float radius, float thickness,
                      unsigned int color)
{
    const int segments = 48;
    int i;
    Vertex *v = (Vertex *)sceGuGetMemory((segments + 1) * 2 * sizeof(Vertex));
    float inner = radius - thickness;
    if (inner < 0.0f) inner = 0.0f;
    for (i = 0; i <= segments; ++i) {
        double a = (2.0 * PI * i) / segments;
        float c = (float)cos(a), s = (float)sin(a);
        v[i * 2].color = v[i * 2 + 1].color = color;
        v[i * 2].x = (short)(cx + c * radius);
        v[i * 2].y = (short)(cy + s * radius);
        v[i * 2].z = 0;
        v[i * 2 + 1].x = (short)(cx + c * inner);
        v[i * 2 + 1].y = (short)(cy + s * inner);
        v[i * 2 + 1].z = 0;
    }
    sceGuDrawArray(GU_TRIANGLE_STRIP,
                   GU_COLOR_8888 | GU_VERTEX_16BIT | GU_TRANSFORM_2D,
                   (segments + 1) * 2, NULL, v);
}

static float clamp01(double value)
{
    if (value < 0.0) return 0.0f;
    if (value > 1.0) return 1.0f;
    return (float)value;
}

static unsigned int with_alpha(unsigned int color, float alpha)
{
    unsigned int a = (unsigned int)(clamp01(alpha) * 255.0f);
    return (color & 0x00ffffffu) | (a << 24);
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
    sceGuEnable(GU_BLEND);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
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

void psp_ui_render_gameplay(const Beatmap *beatmap, const uint8_t *judged,
                            double chart_time_ms, double preempt_ms,
                            double fade_in_ms, double circle_radius,
                            int pointer_x, int pointer_y,
                            int hit_count, int miss_count,
                            int paused, const char *feedback)
{
    const float field_scale = (float)SCREEN_H / 384.0f;
    const float field_width = 512.0f * field_scale;
    const float field_left = (SCREEN_W - field_width) * 0.5f;
    int i;
    char counts[64];

    draw_rect((int)field_left, 0, (int)field_width, SCREEN_H, 0xff172430u);
    draw_rect(0, 0, SCREEN_W, 26, C_PANEL);
    draw_text(8, 9, "OSU STANDARD CIRCLE MVP", 1, C_TEXT);
    snprintf(counts, sizeof(counts), "HITS %d  MISS %d", hit_count, miss_count);
    draw_text(310, 9, counts, 1, C_ACCENT);

    if (beatmap) {
        for (i = 0; i < beatmap->circle_count; ++i) {
            const BeatmapCircle *circle = &beatmap->circles[i];
            double elapsed = chart_time_ms - ((double)circle->time_ms - preempt_ms);
            double circle_alpha, approach_alpha, approach_scale;
            float sx, sy;
            if ((judged && judged[i]) || elapsed < 0.0 || elapsed > preempt_ms + 150.0)
                continue;

            sx = field_left + (float)circle->x * field_scale;
            sy = (float)circle->y * field_scale;
            circle_alpha = fade_in_ms > 0.0 ? elapsed / fade_in_ms : 1.0;
            if (circle_alpha > 1.0) circle_alpha = 1.0;

            approach_scale = preempt_ms > 0.0
                ? (float)(4.0 - 3.0 * elapsed / preempt_ms) : 1.0f;
            if (approach_scale < 1.0f) approach_scale = 1.0f;
            approach_alpha = fade_in_ms > 0.0
                ? elapsed / fmin(fade_in_ms * 2.0, preempt_ms) : 1.0;
            if (chart_time_ms > circle->time_ms)
                approach_alpha *= clamp01(1.0 - (chart_time_ms - circle->time_ms) / 50.0);
            if (approach_alpha > 0.0)
                draw_ring(sx, sy, (float)(circle_radius * approach_scale * field_scale),
                          2.2f, with_alpha(C_ACCENT, (float)(approach_alpha * 0.9)));
            if (circle_alpha > 0.0)
                draw_circle(sx, sy, (float)(circle_radius * field_scale),
                            with_alpha(C_CIRCLE, (float)circle_alpha));
            draw_ring(sx, sy, (float)(circle_radius * field_scale), 1.6f,
                      with_alpha(C_CIRCLE_EDGE, (float)circle_alpha));
        }
    }

    if (pointer_x >= 0 && pointer_x < SCREEN_W && pointer_y >= 0 && pointer_y < SCREEN_H) {
        draw_rect(pointer_x - 6, pointer_y, 13, 1, C_TEXT);
        draw_rect(pointer_x, pointer_y - 6, 1, 13, C_TEXT);
        draw_rect(pointer_x - 1, pointer_y - 1, 3, 3, C_HIT);
    }

    if (feedback && feedback[0])
        draw_text(8, 220, feedback, 2,
                  strcmp(feedback, "MISS") == 0 ? C_MISS : C_HIT);
    draw_text(8, 250, "R CLICK  START PAUSE  O EXIT", 1, C_MUTED);
    if (paused) {
        draw_rect(150, 111, 180, 48, C_PANEL);
        draw_text(207, 132, "PAUSED", 2, C_TEXT);
    }
}

void psp_ui_render_message(const char *line1, const char *line2)
{
    draw_rect(34, 80, 412, 112, C_PANEL);
    draw_text(54, 104, line1 ? line1 : "", 2, C_TEXT);
    draw_text(54, 137, line2 ? line2 : "", 1, C_ACCENT);
    draw_text(18, 250, "COPY EXAMPLE OSU NEXT TO EBOOT", 1, C_MUTED);
}

void psp_ui_end_frame(void)
{
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuSwapBuffers();
}

void psp_ui_shutdown(void)
{
    sceGuDisplay(GU_FALSE);
    sceGuTerm();
}

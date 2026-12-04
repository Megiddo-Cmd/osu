#ifndef OSU_PSP_UI_H
#define OSU_PSP_UI_H
#include "beatmap.h"
#include <stdint.h>

void psp_ui_init(void);
void psp_ui_begin_frame(void);
void psp_ui_render_gameplay(const Beatmap *beatmap, const uint8_t *judged,
                            double chart_time_ms, double preempt_ms,
                            double fade_in_ms, double circle_radius,
                            int pointer_x, int pointer_y,
                            int hit_count, int miss_count,
                            int paused, const char *feedback);
void psp_ui_render_message(const char *line1, const char *line2);
void psp_ui_end_frame(void);
void psp_ui_shutdown(void);

#endif

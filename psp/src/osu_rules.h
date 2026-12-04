#ifndef OSU_PSP_RULES_H
#define OSU_PSP_RULES_H

typedef struct {
    double great_ms;
    double ok_ms;
    double meh_ms;
    double miss_ms;
} OsuHitWindows;

typedef enum {
    OSU_HIT_MISS = 0,
    OSU_HIT_MEH = 1,
    OSU_HIT_OK = 2,
    OSU_HIT_GREAT = 3,
    OSU_HIT_NONE = 4
} OsuHitResult;

void osu_hit_windows_set_difficulty(double overall_difficulty, OsuHitWindows *out);
OsuHitResult osu_hit_result_for(double time_offset_ms, const OsuHitWindows *windows);
double osu_preempt_time_ms(double approach_rate);
double osu_fade_in_time_ms(double preempt_ms);
double osu_circle_scale(double circle_size);
double osu_circle_radius(double circle_size);
int osu_hit_circle_contains(double pointer_x, double pointer_y,
                            double circle_x, double circle_y, double radius);
const char *osu_hit_result_name(OsuHitResult result);

#endif

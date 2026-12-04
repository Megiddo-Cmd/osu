/*
 * Numeric C99 translation of osu!standard rules from ppy/osu commit
 * 78282ec7ff692bc06498313a341cb7b300f349b6. Source files:
 * - osu.Game.Rulesets.Osu/Scoring/OsuHitWindows.cs:12-64
 * - osu.Game/Rulesets/Scoring/HitWindows.cs:41-110
 * - osu.Game/Beatmaps/IBeatmapDifficultyInfo.cs:57-121
 * - osu.Game.Rulesets.Osu/Objects/OsuHitObject.cs:22-52, 92-104, 170-183
 * - osu.Game/Rulesets/Objects/Legacy/LegacyRulesetExtensions.cs:43-59
 * Upstream copyright/licensing remains in the repository root LICENCE.
 */
#include "osu_rules.h"
#include <math.h>

static double difficulty_range(double difficulty, double min, double mid, double max)
{
    if (difficulty > 5.0)
        return mid + (max - mid) * ((difficulty - 5.0) / 5.0);
    if (difficulty < 5.0)
        return mid + (mid - min) * ((difficulty - 5.0) / 5.0);
    return mid;
}

static double osu_window(double difficulty, double min, double mid, double max)
{
    return floor(difficulty_range(difficulty, min, mid, max)) - 0.5;
}

void osu_hit_windows_set_difficulty(double overall_difficulty, OsuHitWindows *out)
{
    if (!out) return;
    out->great_ms = osu_window(overall_difficulty, 80.0, 50.0, 20.0);
    out->ok_ms = osu_window(overall_difficulty, 140.0, 100.0, 60.0);
    out->meh_ms = osu_window(overall_difficulty, 200.0, 150.0, 100.0);
    out->miss_ms = 400.0;
}

OsuHitResult osu_hit_result_for(double time_offset_ms, const OsuHitWindows *windows)
{
    double offset;
    if (!windows) return OSU_HIT_NONE;
    offset = fabs(time_offset_ms);
    /* HitWindows.ResultFor tests the most accurate allowed result first and
       uses inclusive <= boundaries. osu!standard allows Great/Ok/Meh/Miss. */
    if (offset <= windows->great_ms) return OSU_HIT_GREAT;
    if (offset <= windows->ok_ms) return OSU_HIT_OK;
    if (offset <= windows->meh_ms) return OSU_HIT_MEH;
    if (offset <= windows->miss_ms) return OSU_HIT_MISS;
    return OSU_HIT_NONE;
}

double osu_preempt_time_ms(double approach_rate)
{
    double value = difficulty_range(approach_rate, 1800.0, 1200.0, 450.0);
    /* IBeatmapDifficultyInfo.DifficultyRangeInt casts to int (truncate toward zero). */
    return (double)(int)value;
}

double osu_fade_in_time_ms(double preempt_ms)
{
    double value = 400.0;
    double ratio = preempt_ms / 450.0;
    if (ratio < 1.0) value *= ratio;
    return value;
}

double osu_circle_scale(double circle_size)
{
    const double broken_gamefield_rounding_allowance = 1.00041;
    return (1.0 - 0.7 * ((circle_size - 5.0) / 5.0)) / 2.0 *
           broken_gamefield_rounding_allowance;
}

double osu_circle_radius(double circle_size)
{
    return 64.0 * osu_circle_scale(circle_size);
}

int osu_hit_circle_contains(double pointer_x, double pointer_y,
                            double circle_x, double circle_y, double radius)
{
    double dx = pointer_x - circle_x;
    double dy = pointer_y - circle_y;
    return dx * dx + dy * dy <= radius * radius;
}

const char *osu_hit_result_name(OsuHitResult result)
{
    switch (result) {
        case OSU_HIT_GREAT: return "GREAT";
        case OSU_HIT_OK: return "OK";
        case OSU_HIT_MEH: return "MEH";
        case OSU_HIT_MISS: return "MISS";
        default: return "";
    }
}

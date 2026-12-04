#include "mania_port.h"

#include <math.h>

/* Upstream references are pinned at 78282ec7ff692bc06498313a341cb7b300f349b6.
 * Conversion and key count: osu.Game.Rulesets.Mania/Beatmaps/ManiaBeatmapConverter.cs
 * lines 75-101 (key count), 129-160 (type/time/position classification),
 * 165-217 (native pass-through object dispatch).
 * Pass-through object semantics: osu.Game.Rulesets.Mania/Beatmaps/Patterns/Legacy/
 * PassThroughPatternGenerator.cs lines 26-60 (X to column, duration => hold,
 * otherwise note; preserves start, duration and column).
 * X mapping: osu.Game.Rulesets.Mania/Beatmaps/Patterns/Legacy/
 * LegacyPatternGenerator.cs lines 37-53.
 * Object/judgement and input contracts: osu.Game.Rulesets.Mania/Objects/
 * ManiaHitObject.cs lines 12-34; Note.cs lines 9-15; HoldNote.cs lines 16-25,
 * 91-124; ManiaInputManager.cs lines 12-19, 21-80; UI/Column.cs lines 187-198.
 * Hit windows: osu.Game.Rulesets.Mania/Scoring/ManiaHitWindows.cs lines 10-16,
 * 58-60, 105-124, 127-160, 163-188. This module models default multipliers
 * and does not model Classic/ScoreV2 modifiers. */

static double clampd(double v, double lo, double hi)
{
    return v < lo ? lo : (v > hi ? hi : v);
}

static double round_away_nonnegative(double v)
{
    /* .NET Math.Round uses midpoint-to-even; key count only needs the source
     * nonnegative CircleSize domain. Implement that exact midpoint rule. */
    double f = floor(v);
    double r = v - f;
    if (r < 0.5) return f;
    if (r > 0.5) return f + 1.0;
    return fmod(f, 2.0) == 0.0 ? f : f + 1.0;
}

int mania_port_key_count(int source_is_mania, double cs, double od,
                         int total, int end_objects)
{
    double rcs, rod, percent;
    if (!isfinite(cs) || !isfinite(od) || total < 0 || end_objects < -1)
        return 0;
    rcs = round_away_nonnegative(cs);
    if (source_is_mania) return (int)(rcs < 1.0 ? 1.0 : rcs);
    rod = round_away_nonnegative(od);
    if (total > 0 && end_objects >= 0) {
        percent = (double)end_objects / (double)total;
        if (percent < 0.2) return 7;
        if (percent < 0.3 || rcs >= 5.0) return rod > 5.0 ? 7 : 6;
        if (percent > 0.6) return rod > 4.0 ? 5 : 4;
    }
    return (int)fmax(4.0, fmin(rod + 1.0, 7.0));
}

int mania_port_column_from_x(double x, int columns)
{
    int c;
    if (!isfinite(x) || columns < 1 || columns > MANIA_PORT_MAX_COLUMNS)
        return -1;
    c = (int)floor(x / (512.0 / (double)columns));
    if (c < 0) c = 0;
    if (c >= columns) c = columns - 1;
    return c;
}

int mania_port_convert_native(int x, int start, int end, unsigned int type,
                              int columns, ManiaObject *out)
{
    int column;
    if (!out || columns < 1 || columns > MANIA_PORT_MAX_COLUMNS || end < start)
        return 0;
    /* Restrict to supported native types (circle, slider, spinner, hold).
     * As in pass-through conversion, an object with duration becomes a hold. */
    if (!(type & (1u | 2u | 8u | 128u)) ||
        (type & (1u | 2u | 8u | 128u)) == 0)
        return 0;
    column = mania_port_column_from_x(x, columns);
    if (column < 0) return 0;
    out->column = column;
    out->start_ms = start;
    out->end_ms = end;
    out->kind = end > start ? MANIA_HOLD : MANIA_NOTE;
    return 1;
}

static double difficulty_range(double od, double easiest, double mid, double hardest)
{
    od = clampd(od, 0.0, 10.0);
    if (od <= 5.0) return easiest + (mid - easiest) * od / 5.0;
    return mid + (hardest - mid) * (od - 5.0) / 5.0;
}

static double upstream_window(double raw)
{
    return floor(raw) + 0.5;
}

int mania_port_hit_windows(double od, ManiaHitWindows *out)
{
    if (!out || !isfinite(od)) return 0;
    out->perfect_ms = upstream_window(difficulty_range(od, 22.4, 19.4, 13.9));
    out->great_ms   = upstream_window(difficulty_range(od, 64, 49, 34));
    out->good_ms    = upstream_window(difficulty_range(od, 97, 82, 67));
    out->ok_ms      = upstream_window(difficulty_range(od, 127, 112, 97));
    out->meh_ms     = upstream_window(difficulty_range(od, 151, 136, 121));
    out->miss_ms    = upstream_window(difficulty_range(od, 188, 173, 158));
    return 1;
}

ManiaHitResult mania_port_judge(double offset, const ManiaHitWindows *w)
{
    double a;
    if (!w || !isfinite(offset)) return MANIA_HIT_NONE;
    a = fabs(offset);
    if (a <= w->perfect_ms) return MANIA_HIT_PERFECT;
    if (a <= w->great_ms) return MANIA_HIT_GREAT;
    if (a <= w->good_ms) return MANIA_HIT_GOOD;
    if (a <= w->ok_ms) return MANIA_HIT_OK;
    if (a <= w->meh_ms) return MANIA_HIT_MEH;
    if (a <= w->miss_ms) return MANIA_HIT_MISS;
    return MANIA_HIT_NONE;
}

void mania_port_input_init(ManiaInputState *s)
{
    int i;
    if (!s) return;
    for (i = 0; i < MANIA_PORT_MAX_COLUMNS; ++i) s->held[i] = 0;
}

int mania_port_key_down(ManiaInputState *s, int c)
{
    if (!s || c < 0 || c >= MANIA_PORT_MAX_COLUMNS || s->held[c]) return 0;
    s->held[c] = 1;
    return 1;
}

int mania_port_key_up(ManiaInputState *s, int c)
{
    if (!s || c < 0 || c >= MANIA_PORT_MAX_COLUMNS || !s->held[c]) return 0;
    s->held[c] = 0;
    return 1;
}

int mania_port_key_is_down(const ManiaInputState *s, int c)
{
    return s && c >= 0 && c < MANIA_PORT_MAX_COLUMNS ? s->held[c] : 0;
}

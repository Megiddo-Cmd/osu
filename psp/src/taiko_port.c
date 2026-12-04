#include "taiko_port.h"
#include <math.h>

/* Sources at pinned upstream 78282ec7ff692bc06498313a341cb7b300f349b6:
 * osu.Game.Rulesets.Taiko/Scoring/TaikoHitWindows.cs:12-14,33-38,40-55
 * osu.Game/Beatmaps/IBeatmapDifficultyInfo.cs:57-72 (piecewise OD interpolation).
 */
static double diff_range(double od, double lo, double mid, double hi)
{
    if (od > 5.0) return mid + (hi - mid) * ((od - 5.0) / 5.0);
    if (od < 5.0) return mid + (mid - lo) * ((od - 5.0) / 5.0);
    return mid;
}

void taiko_port_windows(double od, TaikoPortWindows *out)
{
    if (!out) return;
    out->great_ms = floor(diff_range(od, 50.0, 35.0, 20.0)) - 0.5;
    out->ok_ms = floor(diff_range(od, 120.0, 80.0, 50.0)) - 0.5;
    out->miss_ms = floor(diff_range(od, 135.0, 95.0, 70.0)) - 0.5;
}

/* HitWindows.ResultFor checks absolute offset and descending allowed result
 * windows; Taiko allows Great, Ok, Miss only (same TaikoHitWindows lines above). */
TaikoPortResult taiko_port_result_for(double offset, const TaikoPortWindows *w)
{
    if (!w) return TAIKO_PORT_NONE;
    offset = fabs(offset);
    if (offset <= w->great_ms) return TAIKO_PORT_GREAT;
    if (offset <= w->ok_ms) return TAIKO_PORT_OK;
    if (offset <= w->miss_ms) return TAIKO_PORT_MISS;
    return TAIKO_PORT_NONE;
}

/* HitType mapping: Taiko/Objects/HitType.cs:9-19;
 * actions: Taiko/Objects/Drawables/DrawableHit.cs:98-104. */
unsigned int taiko_port_actions_for_type(TaikoPortHitType type)
{
    return type == TAIKO_PORT_RIM
        ? TAIKO_PORT_ACTION_LEFT_RIM | TAIKO_PORT_ACTION_RIGHT_RIM
        : TAIKO_PORT_ACTION_LEFT_CENTRE | TAIKO_PORT_ACTION_RIGHT_CENTRE;
}

/* DrawableHit.cs:110-148 only judges a note when an input is inside the hit
 * interval; invalid colour yields the minimum result, valid colour gets window result.
 * Lines 231-253 implement strong's second press at +/-30ms from first offset. */
int taiko_port_press(TaikoPortHit *hit, double time, unsigned int actions,
                     const TaikoPortWindows *w)
{
    double offset;
    TaikoPortResult r;
    unsigned int valid;
    if (!hit || !w || actions == 0) return 0;
    if (hit->judged) {
        if (!hit->strong || hit->result == TAIKO_PORT_MISS || hit->strong_second_judged)
            return 0;
        offset = time - (hit->start_time_ms + hit->result_offset_ms);
        hit->strong_second_judged = 1;
        hit->strong_second_result = fabs(offset) <= TAIKO_PORT_SECOND_HIT_WINDOW_MS
            ? TAIKO_PORT_GREAT : TAIKO_PORT_MISS;
        return 1;
    }
    offset = time - hit->start_time_ms;
    r = taiko_port_result_for(offset, w);
    if (r == TAIKO_PORT_NONE) return 0;
    valid = (actions & taiko_port_actions_for_type(hit->type)) != 0;
    hit->judged = 1;
    hit->result = valid ? r : TAIKO_PORT_MISS;
    hit->result_offset_ms = offset;
    if (hit->strong) {
        hit->strong_second_judged = 0;
        hit->strong_second_result = TAIKO_PORT_NONE;
    }
    return 1;
}

/* DrawableHit.CheckForResult (DrawableHit.cs:110-128) applies min result when
 * no longer hittable; the nested second-hit expiry is lines 245-253. */
void taiko_port_advance(TaikoPortHit *hit, double now, const TaikoPortWindows *w)
{
    if (!hit || !w) return;
    if (!hit->judged && now - hit->start_time_ms > w->miss_ms) {
        hit->judged = 1;
        hit->result = TAIKO_PORT_MISS;
        hit->result_offset_ms = w->miss_ms;
        if (hit->strong) {
            hit->strong_second_judged = 1;
            hit->strong_second_result = TAIKO_PORT_MISS;
        }
    } else if (hit->judged && hit->strong && hit->result != TAIKO_PORT_MISS
               && !hit->strong_second_judged
               && now - (hit->start_time_ms + hit->result_offset_ms) > TAIKO_PORT_SECOND_HIT_WINDOW_MS) {
        hit->strong_second_judged = 1;
        hit->strong_second_result = TAIKO_PORT_MISS;
    }
}

#include "catch_port.h"

#include <math.h>
#include <stdint.h>

/* Source: osu.Game.Rulesets.Catch/Beatmaps/CatchBeatmapConverter.cs
 * pinned 78282ec7ff692bc06498313a341cb7b300f349b6, lines 23-73:
 * CanConvert requires X position; path-with-repeats wins before duration,
 * duration becomes BananaShower, and the default becomes Fruit. */
CatchObjectType catch_convert_type(const CatchSourceObject *source)
{
    if (source == NULL)
        return CATCH_FRUIT;
    if (source->has_path_with_repeats)
        return CATCH_JUICE_STREAM;
    if (source->has_duration)
        return CATCH_BANANA_SHOWER;
    return CATCH_FRUIT;
}

/* Source: osu.Game.Rulesets.Catch/Objects/Fruit.cs lines 7-14;
 * Droplet.cs lines 7-13; TinyDroplet.cs lines 7-13; and
 * Judgements/CatchJudgement.cs lines 10-18,
 * CatchDropletJudgement.cs lines 6-11, CatchTinyDropletJudgement.cs lines 6-11.
 * Container objects have IgnoreJudgement; maxima below are scoring result enums. */
CatchHitResult catch_max_result(CatchObjectType type)
{
    switch (type) {
    case CATCH_DROPLET: return CATCH_HIT_LARGE_TICK;
    case CATCH_TINY_DROPLET: return CATCH_HIT_SMALL_TICK;
    default: return CATCH_HIT_GREAT;
    }
}

/* Source: osu.Game.Rulesets.Catch/Beatmaps/CatchBeatmapProcessor.cs
 * pinned revision 78282ec7ff692bc06498313a341cb7b300f349b6, lines 212-257.
 * Preserve int time truncation, quarter-frame grace,
 * previous direction/excess and strict negative hyperdash threshold. */
int catch_assign_hyperdash(CatchObject *objects, size_t count, double half_catcher_width,
                           double base_dash_speed)
{
    size_t i;
    int last_direction = 0;
    double last_excess = half_catcher_width;
    if ((count != 0 && objects == NULL) || !isfinite(half_catcher_width) ||
        !isfinite(base_dash_speed) || half_catcher_width < 0 || base_dash_speed <= 0)
        return 0;
    for (i = 0; i < count; ++i) {
        objects[i].hyperdash = 0;
        objects[i].distance_to_hyperdash = 0;
        objects[i].hyperdash_target = SIZE_MAX;
    }
    for (i = 0; i + 1 < count; ++i) {
        CatchObject *current = &objects[i];
        const CatchObject *next = &objects[i + 1];
        int direction = next->x > current->x ? 1 : -1;
        double time_to_next = trunc(next->time) - trunc(current->time) - 1000.0 / 60.0 / 4.0;
        double distance_to_next = fabs((double)next->x - current->x) -
                                  (last_direction == direction ? last_excess : half_catcher_width);
        double distance = time_to_next * base_dash_speed - distance_to_next;
        if (distance < 0) {
            current->hyperdash = 1;
            current->hyperdash_target = i + 1;
            last_excess = half_catcher_width;
        } else {
            current->distance_to_hyperdash = (float)distance;
            last_excess = fmin(distance, half_catcher_width);
        }
        last_direction = direction;
    }
    return 1;
}

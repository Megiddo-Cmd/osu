#ifndef CATCH_PORT_H
#define CATCH_PORT_H

/* Faithful bounded kernel only; this is not a complete osu!catch ruleset. */
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    CATCH_FRUIT = 0, CATCH_DROPLET, CATCH_TINY_DROPLET,
    CATCH_BANANA_SHOWER, CATCH_JUICE_STREAM
} CatchObjectType;

typedef enum { CATCH_HIT_GREAT = 0, CATCH_HIT_LARGE_TICK, CATCH_HIT_SMALL_TICK } CatchHitResult;

typedef struct {
    double time;
    float x;                 /* EffectiveX, already converted to catch playfield coordinates. */
    CatchObjectType type;
    int hyperdash;
    float distance_to_hyperdash;
    size_t hyperdash_target; /* SIZE_MAX when absent. */
} CatchObject;

typedef struct {
    int has_path_with_repeats;
    int has_duration;
    double start_time;
    float x;
} CatchSourceObject;

/* Mirrors CatchBeatmapConverter's type-selection precedence and positional defaults. */
CatchObjectType catch_convert_type(const CatchSourceObject *source);
CatchHitResult catch_max_result(CatchObjectType type);

/* Computes processor hyperdash links in-place for sorted, effective-X palpable objects.
 * half_catcher_width is already divided by ALLOWED_CATCH_RANGE, as upstream does.
 * Input includes Fruit and ordinary Droplet only; caller must omit TinyDroplet,
 * Banana, and non-pal pable containers. Returns 0 for invalid inputs. */
int catch_assign_hyperdash(CatchObject *objects, size_t count, double half_catcher_width,
                           double base_dash_speed);

#ifdef __cplusplus
}
#endif
#endif

#ifndef OSU_PSP_MANIA_PORT_H
#define OSU_PSP_MANIA_PORT_H

#include <stddef.h>

#define MANIA_PORT_MAX_COLUMNS 20
#define MANIA_PORT_MAX_OBJECTS 2048

/* These kinds model only the native Mania pass-through kernel. */
typedef enum { MANIA_NOTE = 0, MANIA_HOLD = 1 } ManiaObjectKind;
typedef enum {
    MANIA_HIT_MISS = 0, MANIA_HIT_MEH, MANIA_HIT_OK,
    MANIA_HIT_GOOD, MANIA_HIT_GREAT, MANIA_HIT_PERFECT,
    MANIA_HIT_NONE
} ManiaHitResult;

typedef struct {
    int column;
    int start_ms;
    int end_ms; /* equals start_ms for a note */
    ManiaObjectKind kind;
} ManiaObject;

typedef struct {
    double perfect_ms, great_ms, good_ms, ok_ms, meh_ms, miss_ms;
} ManiaHitWindows;

typedef struct {
    int held[MANIA_PORT_MAX_COLUMNS];
} ManiaInputState;

/* Compute key count using upstream legacy ruleset heuristic. Counts are source
 * beatmap totals; end_time_objects includes sliders and spinners. Returns 0 for
 * invalid inputs. Mania-authored CS is rounded and clamped to >=1. */
int mania_port_key_count(int source_is_mania, double circle_size,
                         double overall_difficulty, int total_objects,
                         int end_time_objects);

/* Stable legacy x-position to column mapping (x in osu! 512-wide playfield).
 * Native 8K files use the standard map; the special 7K+scratch mapping is not
 * selected because it requires pattern context. Returns -1 on invalid args. */
int mania_port_column_from_x(double x, int columns);

/* Direct native Mania conversion: types are .osu hitobject type bit flags
 * (circle bit 1, slider bit 2, spinner bit 8, hold bit 128). Any timed object
 * with end_ms > start_ms becomes a HoldNote in upstream pass-through behavior. */
int mania_port_convert_native(int x, int start_ms, int end_ms,
                              unsigned int osu_type, int columns,
                              ManiaObject *out);

/* Current non-Classic, non-ScoreV2 ManiaHitWindows; exact DifficultyRange
 * interpolation and floor()+0.5 rounding from upstream. */
int mania_port_hit_windows(double overall_difficulty, ManiaHitWindows *out);
ManiaHitResult mania_port_judge(double offset_ms, const ManiaHitWindows *w);

void mania_port_input_init(ManiaInputState *state);
/* key index is zero-based ManiaAction.Key1 + column; returns 1 for a valid edge. */
int mania_port_key_down(ManiaInputState *state, int column);
int mania_port_key_up(ManiaInputState *state, int column);
int mania_port_key_is_down(const ManiaInputState *state, int column);

#endif

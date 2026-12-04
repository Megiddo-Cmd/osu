#ifndef OSU_PSP_TAIKO_PORT_H
#define OSU_PSP_TAIKO_PORT_H

/* Faithful Taiko gameplay kernel; conversion/UI integration is deliberately not implied. */
#define TAIKO_PORT_ACTION_LEFT_RIM    0x01u
#define TAIKO_PORT_ACTION_LEFT_CENTRE 0x02u
#define TAIKO_PORT_ACTION_RIGHT_CENTRE 0x04u
#define TAIKO_PORT_ACTION_RIGHT_RIM   0x08u
#define TAIKO_PORT_SECOND_HIT_WINDOW_MS 30.0

typedef enum {
    TAIKO_PORT_NONE = 0,
    TAIKO_PORT_GREAT,
    TAIKO_PORT_OK,
    TAIKO_PORT_MISS
} TaikoPortResult;

typedef enum {
    TAIKO_PORT_CENTRE = 0,
    TAIKO_PORT_RIM = 1
} TaikoPortHitType;

typedef struct {
    double great_ms;
    double ok_ms;
    double miss_ms;
} TaikoPortWindows;

typedef struct {
    double start_time_ms;
    TaikoPortHitType type;
    unsigned int strong;
    unsigned int judged;
    TaikoPortResult result;
    double result_offset_ms;
    unsigned int strong_second_judged;
    TaikoPortResult strong_second_result;
} TaikoPortHit;

/* Mirrors pinned TaikoHitWindows (OD ranges, floor, then -0.5). */
void taiko_port_windows(double overall_difficulty, TaikoPortWindows *out);
TaikoPortResult taiko_port_result_for(double offset_ms, const TaikoPortWindows *windows);
unsigned int taiko_port_actions_for_type(TaikoPortHitType type);

/* Input event has one or more simultaneous action bits. Wrong colour within a
 * judgement window gives Miss; an event outside all windows leaves state alone.
 * Returns 1 if this event changed/handled the hit; 0 otherwise. */
int taiko_port_press(TaikoPortHit *hit, double event_time_ms,
                     unsigned int action_bits, const TaikoPortWindows *windows);
/* Advance time. Main hit misses strictly after its miss window; a successful
 * strong hit's nested result expires strictly after 30ms from its first hit. */
void taiko_port_advance(TaikoPortHit *hit, double now_ms,
                       const TaikoPortWindows *windows);

#endif

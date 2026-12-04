#include "../src/mania_port.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

int main(void)
{
    ManiaObject o;
    ManiaHitWindows w;
    ManiaInputState s;
    assert(mania_port_key_count(1, 4.5, 6, 0, -1) == 4); /* midpoint-even */
    assert(mania_port_key_count(1, 5.5, 6, 0, -1) == 6);
    assert(mania_port_key_count(0, 4, 5, 100, 10) == 7);
    assert(mania_port_key_count(0, 4, 5, 100, 70) == 5);
    assert(mania_port_column_from_x(0, 4) == 0);
    assert(mania_port_column_from_x(512, 4) == 3);
    assert(mania_port_column_from_x(128, 4) == 1);
    assert(mania_port_convert_native(256, 1000, 1800, 128, 4, &o));
    assert(o.kind == MANIA_HOLD && o.column == 2 && o.start_ms == 1000 && o.end_ms == 1800);
    assert(mania_port_convert_native(511, 2000, 2000, 1, 4, &o));
    assert(o.kind == MANIA_NOTE && o.column == 3);
    assert(!mania_port_convert_native(0, 0, 10, 0, 4, &o));
    assert(mania_port_hit_windows(5, &w));
    assert(fabs(w.perfect_ms - 19.5) < 1e-9);
    assert(fabs(w.great_ms - 49.5) < 1e-9);
    assert(mania_port_judge(0, &w) == MANIA_HIT_PERFECT);
    assert(mania_port_judge(w.great_ms, &w) == MANIA_HIT_GREAT);
    assert(mania_port_judge(w.miss_ms + 1, &w) == MANIA_HIT_NONE);
    mania_port_input_init(&s);
    assert(mania_port_key_down(&s, 2));
    assert(!mania_port_key_down(&s, 2));
    assert(mania_port_key_is_down(&s, 2));
    assert(mania_port_key_up(&s, 2));
    assert(!mania_port_key_is_down(&s, 2));
    puts("mania_port tests passed");
    return 0;
}

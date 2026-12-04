#include "taiko_port.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void test_windows(void)
{
    TaikoPortWindows w;
    taiko_port_windows(5.0, &w);
    assert(w.great_ms == 34.5 && w.ok_ms == 79.5 && w.miss_ms == 94.5);
    assert(taiko_port_result_for(34.5, &w) == TAIKO_PORT_GREAT);
    assert(taiko_port_result_for(-34.5, &w) == TAIKO_PORT_GREAT);
    assert(taiko_port_result_for(34.5001, &w) == TAIKO_PORT_OK);
    assert(taiko_port_result_for(79.5, &w) == TAIKO_PORT_OK);
    assert(taiko_port_result_for(79.5001, &w) == TAIKO_PORT_MISS);
    assert(taiko_port_result_for(94.5, &w) == TAIKO_PORT_MISS);
    assert(taiko_port_result_for(94.5001, &w) == TAIKO_PORT_NONE);
    taiko_port_windows(0.0, &w);
    assert(w.great_ms == 49.5 && w.ok_ms == 119.5 && w.miss_ms == 134.5);
    taiko_port_windows(10.0, &w);
    assert(w.great_ms == 19.5 && w.ok_ms == 49.5 && w.miss_ms == 69.5);
}

static void test_hit_and_strong(void)
{
    TaikoPortWindows w;
    TaikoPortHit h;
    taiko_port_windows(5.0, &w);
    memset(&h, 0, sizeof(h));
    h.start_time_ms = 1000;
    h.type = TAIKO_PORT_RIM;
    h.strong = 1;
    assert(taiko_port_actions_for_type(h.type) ==
           (TAIKO_PORT_ACTION_LEFT_RIM | TAIKO_PORT_ACTION_RIGHT_RIM));
    assert(taiko_port_press(&h, 1035, TAIKO_PORT_ACTION_LEFT_CENTRE, &w));
    assert(h.result == TAIKO_PORT_MISS && h.result_offset_ms == 35);

    memset(&h, 0, sizeof(h));
    h.start_time_ms = 1000;
    h.type = TAIKO_PORT_CENTRE;
    h.strong = 1;
    assert(taiko_port_press(&h, 1010, TAIKO_PORT_ACTION_RIGHT_CENTRE, &w));
    assert(h.result == TAIKO_PORT_GREAT && !h.strong_second_judged);
    assert(taiko_port_press(&h, 1040, TAIKO_PORT_ACTION_LEFT_RIM, &w));
    assert(h.strong_second_judged && h.strong_second_result == TAIKO_PORT_GREAT);
    assert(!taiko_port_press(&h, 1041, TAIKO_PORT_ACTION_RIGHT_CENTRE, &w));
}

static void test_miss_and_second_expiry(void)
{
    TaikoPortWindows w;
    TaikoPortHit h;
    taiko_port_windows(5.0, &w);
    memset(&h, 0, sizeof(h));
    h.start_time_ms = 1000;
    h.type = TAIKO_PORT_CENTRE;
    taiko_port_advance(&h, 1094.5, &w);
    assert(!h.judged);
    taiko_port_advance(&h, 1094.5001, &w);
    assert(h.judged && h.result == TAIKO_PORT_MISS);

    memset(&h, 0, sizeof(h));
    h.start_time_ms = 1000;
    h.type = TAIKO_PORT_CENTRE;
    h.strong = 1;
    assert(taiko_port_press(&h, 1000, TAIKO_PORT_ACTION_LEFT_CENTRE, &w));
    taiko_port_advance(&h, 1030, &w);
    assert(!h.strong_second_judged);
    taiko_port_advance(&h, 1030.001, &w);
    assert(h.strong_second_judged && h.strong_second_result == TAIKO_PORT_MISS);
}

int main(void)
{
    test_windows();
    test_hit_and_strong();
    test_miss_and_second_expiry();
    puts("Taiko kernel host tests: PASS");
    return 0;
}

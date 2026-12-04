#include "../src/catch_port.h"
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    CatchSourceObject source = { 1, 1, 0, 0 };
    CatchObject o[3] = {
        { 0, 100, CATCH_FRUIT, 0, 0, SIZE_MAX },
        { 100, 150, CATCH_DROPLET, 0, 0, SIZE_MAX },
        { 300, 400, CATCH_TINY_DROPLET, 0, 0, SIZE_MAX }
    };
    assert(catch_convert_type(&source) == CATCH_JUICE_STREAM);
    source.has_path_with_repeats = 0;
    assert(catch_convert_type(&source) == CATCH_BANANA_SHOWER);
    source.has_duration = 0;
    assert(catch_convert_type(&source) == CATCH_FRUIT);
    assert(catch_max_result(CATCH_FRUIT) == CATCH_HIT_GREAT);
    assert(catch_max_result(CATCH_DROPLET) == CATCH_HIT_LARGE_TICK);
    assert(catch_max_result(CATCH_TINY_DROPLET) == CATCH_HIT_SMALL_TICK);

    /* 100ms: reachable; 200ms: an unreachable return jump at speed 1. */
    assert(catch_assign_hyperdash(o, 3, 40.0, 1.0));
    assert(o[0].hyperdash == 0 && o[0].hyperdash_target == SIZE_MAX);
    assert(o[0].distance_to_hyperdash > 0);
    assert(o[1].hyperdash == 1 && o[1].hyperdash_target == 2);
    assert(!catch_assign_hyperdash(o, 3, -1.0, 1.0));
    puts("catch_port: ok");
    return 0;
}

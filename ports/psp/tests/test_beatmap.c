#include <stdio.h>
#include <string.h>
#include "../src/beatmap.h"

int main(int argc, char **argv)
{
    Beatmap map;
    int result;
    if (argc != 2) return 2;
    result = beatmap_load_osu(argv[1], &map);
    if (result != 0) {
        fprintf(stderr, "beatmap_load_osu failed: %d\n", result);
        return 1;
    }
    if (strcmp(map.title, "PSP Sample") != 0 ||
        strcmp(map.artist, "Community Sample") != 0 ||
        strcmp(map.audio_filename, "sample.wav") != 0 ||
        map.mode != 0 || map.circle_count != 4 ||
        map.circles[0].x != 128 || map.circles[0].y != 136 ||
        map.circles[0].time_ms != 1000 || map.beat_length_ms != 500) {
        fputs("parsed chart fields did not match the fixture\n", stderr);
        return 1;
    }
    printf("PASS: %d standard-mode circles parsed; metadata and timing match.\n",
           map.circle_count);
    return 0;
}

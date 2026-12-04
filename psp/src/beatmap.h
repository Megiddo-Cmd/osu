#ifndef OSU_PSP_BEATMAP_H
#define OSU_PSP_BEATMAP_H

#define BEATMAP_MAX_CIRCLES 2048
#define BEATMAP_MAX_LINE 4096

typedef struct {
    int x;
    int y;
    int time_ms;
} BeatmapCircle;

typedef struct {
    float circle_size;
    float overall_difficulty;
    float approach_rate;
    int mode;
    int circle_count;
    int skipped_object_count;
    BeatmapCircle circles[BEATMAP_MAX_CIRCLES];
} Beatmap;

/* Loads .osu standard-mode Circle objects; non-Circle objects are counted, not emulated. */
int beatmap_load_osu(const char *path, Beatmap *out);

#endif

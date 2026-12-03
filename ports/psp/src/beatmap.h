#ifndef BEATMAP_H
#define BEATMAP_H

#define BEATMAP_MAX_OBJECTS 2048
#define BEATMAP_TEXT_SIZE 64
#define BEATMAP_AUDIO_SIZE 128

typedef struct {
    int x;
    int y;
    int time_ms;
} BeatmapCircle;

typedef struct {
    char title[BEATMAP_TEXT_SIZE];
    char artist[BEATMAP_TEXT_SIZE];
    char version[BEATMAP_TEXT_SIZE];
    char audio_filename[BEATMAP_AUDIO_SIZE];
    float circle_size;
    float overall_difficulty;
    int mode;
    int beat_length_ms;
    int circle_count;
    int skipped_object_count;
    BeatmapCircle circles[BEATMAP_MAX_OBJECTS];
} Beatmap;

/* Reads osu! standard-mode circle objects only; returns 0 or a negative error. */
int beatmap_load_osu(const char *path, Beatmap *out);

#endif

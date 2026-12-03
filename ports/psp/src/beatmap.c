#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "beatmap.h"

enum Section { SEC_NONE, SEC_GENERAL, SEC_METADATA, SEC_DIFFICULTY, SEC_TIMING, SEC_OBJECTS };

static void copy_value(char *dst, size_t capacity, const char *value)
{
    size_t length;
    while (*value == ' ' || *value == '\t') ++value;
    length = strlen(value);
    while (length && (value[length - 1] == '\r' || value[length - 1] == '\n' ||
                      value[length - 1] == ' ' || value[length - 1] == '\t')) --length;
    if (length >= capacity) length = capacity - 1;
    memcpy(dst, value, length);
    dst[length] = '\0';
}

static int parse_int_field(char **cursor, int *value)
{
    char *end;
    long parsed;
    while (**cursor == ' ' || **cursor == '\t') ++*cursor;
    parsed = strtol(*cursor, &end, 10);
    if (end == *cursor) return -1;
    *value = (int)parsed;
    *cursor = end;
    return 0;
}

static int parse_circle(const char *line, BeatmapCircle *circle)
{
    char *cursor = (char *)line;
    int type;
    if (parse_int_field(&cursor, &circle->x) < 0 || *cursor++ != ',') return -1;
    if (parse_int_field(&cursor, &circle->y) < 0 || *cursor++ != ',') return -1;
    if (parse_int_field(&cursor, &circle->time_ms) < 0 || *cursor++ != ',') return -1;
    if (parse_int_field(&cursor, &type) < 0) return -1;
    if ((type & 1) == 0) return 1; /* Slider, spinner and other types are not supported yet. */
    if (circle->x < 0 || circle->x > 512 || circle->y < 0 || circle->y > 384 ||
        circle->time_ms < 0) return -1;
    return 0;
}

int beatmap_load_osu(const char *path, Beatmap *out)
{
    FILE *file;
    char line[512];
    enum Section section = SEC_NONE;
    int saw_format = 0;
    int saw_objects = 0;
    int saw_mode = 0;

    if (!path || !out) return -1;
    memset(out, 0, sizeof(*out));
    out->circle_size = 4.0f;
    out->overall_difficulty = 5.0f;
    out->beat_length_ms = 500;
    file = fopen(path, "rb");
    if (!file) return -2;

    while (fgets(line, sizeof(line), file)) {
        char *value;
        size_t length = strlen(line);
        if (length == sizeof(line) - 1 && line[length - 1] != '\n') {
            int c;
            while ((c = fgetc(file)) != '\n' && c != EOF) { }
            fclose(file);
            return -3; /* Reject overlong lines; never parse a truncated field. */
        }
        while (length && (line[length - 1] == '\r' || line[length - 1] == '\n')) line[--length] = '\0';
        value = line;
        while (*value == ' ' || *value == '\t') ++value;
        if (!*value || *value == '/' || *value == '\n') continue;

        if (strncmp(value, "osu file format v", 17) == 0) {
            saw_format = 1;
            continue;
        }
        if (*value == '[') {
            if (strcmp(value, "[General]") == 0) section = SEC_GENERAL;
            else if (strcmp(value, "[Metadata]") == 0) section = SEC_METADATA;
            else if (strcmp(value, "[Difficulty]") == 0) section = SEC_DIFFICULTY;
            else if (strcmp(value, "[TimingPoints]") == 0) section = SEC_TIMING;
            else if (strcmp(value, "[HitObjects]") == 0) { section = SEC_OBJECTS; saw_objects = 1; }
            else section = SEC_NONE;
            continue;
        }

        if (section == SEC_OBJECTS) {
            BeatmapCircle circle;
            int result = parse_circle(value, &circle);
            if (result == 0) {
                if (out->circle_count >= BEATMAP_MAX_OBJECTS) { fclose(file); return -4; }
                out->circles[out->circle_count++] = circle;
            } else {
                ++out->skipped_object_count;
            }
        } else if (section == SEC_TIMING) {
            char *comma = strchr(value, ',');
            if (comma) {
                char *end;
                long beat = strtol(comma + 1, &end, 10);
                if (end != comma + 1 && beat > 0 && beat <= 60000) out->beat_length_ms = (int)beat;
            }
        } else if (section != SEC_NONE) {
            char *colon = strchr(value, ':');
            if (!colon) continue;
            *colon = '\0';
            ++colon;
            if (section == SEC_GENERAL && strcmp(value, "Mode") == 0) {
                out->mode = (int)strtol(colon, NULL, 10);
                saw_mode = 1;
            } else if (section == SEC_GENERAL && strcmp(value, "AudioFilename") == 0)
                copy_value(out->audio_filename, sizeof(out->audio_filename), colon);
            else if (section == SEC_METADATA && strcmp(value, "Title") == 0)
                copy_value(out->title, sizeof(out->title), colon);
            else if (section == SEC_METADATA && strcmp(value, "Artist") == 0)
                copy_value(out->artist, sizeof(out->artist), colon);
            else if (section == SEC_METADATA && strcmp(value, "Version") == 0)
                copy_value(out->version, sizeof(out->version), colon);
            else if (section == SEC_DIFFICULTY && strcmp(value, "CircleSize") == 0)
                out->circle_size = (float)strtod(colon, NULL);
            else if (section == SEC_DIFFICULTY && strcmp(value, "OverallDifficulty") == 0)
                out->overall_difficulty = (float)strtod(colon, NULL);
        }
    }

    fclose(file);
    if (!saw_format || !saw_objects) return -5;
    if (saw_mode && out->mode != 0) return -6;
    return 0;
}

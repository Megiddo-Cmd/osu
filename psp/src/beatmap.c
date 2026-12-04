/*
 * C99 translation of the narrow legacy .osu loading path needed by this MVP.
 * Source reference: ppy/osu commit 78282ec7ff692bc06498313a341cb7b300f349b6,
 * osu.Game/Beatmaps/Formats/LegacyBeatmapDecoder.cs and
 * osu.Game/Beatmaps/Formats/Parsing.cs. Upstream is MIT licensed; see ../LICENCE.
 * Only Circle objects are instantiated here. Sliders/spinners are counted and
 * skipped; this is not a complete osu! beatmap decoder.
 */
#include "beatmap.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum Section { SEC_NONE, SEC_GENERAL, SEC_DIFFICULTY, SEC_HITOBJECTS };

static char *trim(char *s)
{
    char *end;
    while (*s && isspace((unsigned char)*s)) ++s;
    end = s + strlen(s);
    while (end > s && isspace((unsigned char)end[-1])) --end;
    *end = '\0';
    return s;
}

static int parse_long_field(char **cursor, long *value)
{
    char *end;
    while (**cursor == ' ' || **cursor == '\t') ++*cursor;
    errno = 0;
    *value = strtol(*cursor, &end, 10);
    if (end == *cursor || errno == ERANGE) return -1;
    *cursor = end;
    return 0;
}

static int parse_circle_fields(const char *line, BeatmapCircle *circle, int *type)
{
    char *cursor = (char *)line;
    long x, y, time, object_type;
    if (parse_long_field(&cursor, &x) < 0 || *cursor++ != ',') return -1;
    if (parse_long_field(&cursor, &y) < 0 || *cursor++ != ',') return -1;
    if (parse_long_field(&cursor, &time) < 0 || *cursor++ != ',') return -1;
    if (parse_long_field(&cursor, &object_type) < 0) return -1;
    if (x < INT_MIN || x > INT_MAX || y < INT_MIN || y > INT_MAX ||
        time < INT_MIN || time > INT_MAX || object_type < 0 || object_type > INT_MAX)
        return -1;
    circle->x = (int)x;
    circle->y = (int)y;
    circle->time_ms = (int)time;
    *type = (int)object_type;
    return 0;
}

int beatmap_load_osu(const char *path, Beatmap *out)
{
    FILE *file;
    char line[BEATMAP_MAX_LINE];
    enum Section section = SEC_NONE;
    int saw_format = 0;
    int saw_hitobjects = 0;
    int saw_mode = 0;

    if (!path || !out) return -1;
    memset(out, 0, sizeof(*out));
    /* IBeatmapDifficultyInfo defaults: CS/OD/AR = 5. */
    out->circle_size = 5.0f;
    out->overall_difficulty = 5.0f;
    out->approach_rate = 5.0f;

    file = fopen(path, "rb");
    if (!file) return -2;

    while (fgets(line, sizeof(line), file)) {
        size_t length = strlen(line);
        char *value;
        if (length == sizeof(line) - 1 && line[length - 1] != '\n' && !feof(file)) {
            int ch;
            while ((ch = fgetc(file)) != '\n' && ch != EOF) { }
            fclose(file);
            return -3;
        }
        value = trim(line);
        if (!*value || strncmp(value, "//", 2) == 0) continue;

        if (strncmp(value, "osu file format v", 17) == 0) {
            saw_format = 1;
            continue;
        }
        if (*value == '[') {
            if (strcmp(value, "[General]") == 0) section = SEC_GENERAL;
            else if (strcmp(value, "[Difficulty]") == 0) section = SEC_DIFFICULTY;
            else if (strcmp(value, "[HitObjects]") == 0) {
                section = SEC_HITOBJECTS;
                saw_hitobjects = 1;
            } else section = SEC_NONE;
            continue;
        }

        if (section == SEC_HITOBJECTS) {
            BeatmapCircle circle;
            int type;
            int parsed = parse_circle_fields(value, &circle, &type);
            if (parsed < 0) {
                fclose(file);
                return -4;
            }
            if ((type & 1) == 0) {
                ++out->skipped_object_count;
                continue;
            }
            if (out->circle_count >= BEATMAP_MAX_CIRCLES) {
                fclose(file);
                return -5;
            }
            out->circles[out->circle_count++] = circle;
        } else if (section == SEC_GENERAL || section == SEC_DIFFICULTY) {
            char *colon = strchr(value, ':');
            char *key;
            char *setting;
            char *end;
            double parsed;
            if (!colon) continue;
            *colon = '\0';
            key = trim(value);
            setting = trim(colon + 1);
            errno = 0;
            parsed = strtod(setting, &end);
            if (end == setting || errno == ERANGE) continue;
            while (*end && isspace((unsigned char)*end)) ++end;
            if (*end) continue;
            if (section == SEC_GENERAL && strcmp(key, "Mode") == 0) {
                out->mode = (int)parsed;
                saw_mode = 1;
            } else if (section == SEC_DIFFICULTY && strcmp(key, "CircleSize") == 0)
                out->circle_size = (float)parsed;
            else if (section == SEC_DIFFICULTY && strcmp(key, "OverallDifficulty") == 0)
                out->overall_difficulty = (float)parsed;
            else if (section == SEC_DIFFICULTY && strcmp(key, "ApproachRate") == 0)
                out->approach_rate = (float)parsed;
        }
    }

    if (ferror(file)) {
        fclose(file);
        return -6;
    }
    fclose(file);
    if (!saw_format || !saw_hitobjects) return -7;
    if (saw_mode && out->mode != 0) return -8;
    return 0;
}

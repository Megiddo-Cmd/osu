#include <pspaudio.h>
#include <pspkernel.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "audio_sync.h"

#define AUDIO_RATE 44100u
#define AUDIO_BLOCK 1024u
#define AUDIO_STACK 0x4000
#define WAV_SCAN_LIMIT 128

enum AudioState { AUDIO_IDLE, AUDIO_PLAYING, AUDIO_STOPPING, AUDIO_FINISHED, AUDIO_FAILED };

static FILE *music_file;
static int audio_channel = -1;
static int audio_thread_id = -1;
static volatile int audio_state = AUDIO_IDLE;
static volatile unsigned int submitted_frames;
static unsigned int total_frames;
static unsigned int data_bytes_left;
static unsigned int data_offset;
static short pcm_buffer[AUDIO_BLOCK * 2] __attribute__((aligned(64)));

static unsigned short read_u16le(const unsigned char *p)
{
    return (unsigned short)((unsigned short)p[0] | ((unsigned short)p[1] << 8));
}

static unsigned int read_u32le(const unsigned char *p)
{
    return (unsigned int)p[0] | ((unsigned int)p[1] << 8) |
           ((unsigned int)p[2] << 16) | ((unsigned int)p[3] << 24);
}

static int read_exact(FILE *file, void *buffer, size_t bytes)
{
    return fread(buffer, 1, bytes, file) == bytes ? 0 : -1;
}

static int parse_wav_header(FILE *file, unsigned int *offset, unsigned int *bytes)
{
    unsigned char header[12];
    unsigned char chunk[8];
    int have_fmt = 0;
    int have_data = 0;
    unsigned int channels = 0, rate = 0, bits = 0, format = 0;
    int scan;

    if (read_exact(file, header, sizeof(header)) < 0 ||
        memcmp(header, "RIFF", 4) != 0 || memcmp(header + 8, "WAVE", 4) != 0)
        return -1;

    for (scan = 0; scan < WAV_SCAN_LIMIT; ++scan) {
        long start = ftell(file);
        unsigned int size;
        if (start < 0 || read_exact(file, chunk, sizeof(chunk)) < 0) break;
        size = read_u32le(chunk + 4);
        if (memcmp(chunk, "fmt ", 4) == 0) {
            unsigned char fmt[16];
            if (size < sizeof(fmt) || read_exact(file, fmt, sizeof(fmt)) < 0) return -1;
            format = read_u16le(fmt);
            channels = read_u16le(fmt + 2);
            rate = read_u32le(fmt + 4);
            bits = read_u16le(fmt + 14);
            have_fmt = 1;
        } else if (memcmp(chunk, "data", 4) == 0) {
            long data_start = ftell(file);
            if (data_start < 0 || (unsigned long)data_start > 0xfffffffful) return -1;
            *offset = (unsigned int)data_start;
            *bytes = size;
            have_data = 1;
        }
        if (have_fmt && have_data) break;
        if (size > 0x7ffffffeu) return -1;
        if (fseek(file, start + 8L + (long)size + (long)(size & 1u), SEEK_SET) != 0) return -1;
    }

    if (!have_fmt || !have_data || format != 1 || channels != 2 ||
        rate != AUDIO_RATE || bits != 16 || (*bytes % 4u) != 0)
        return -1;
    return 0;
}

static int audio_thread(SceSize args, void *argp)
{
    (void)args;
    (void)argp;
    while (audio_state == AUDIO_PLAYING || audio_state == AUDIO_STOPPING) {
        size_t frames, bytes_to_read;
        int result;
        if (audio_state == AUDIO_STOPPING) break;
        if (data_bytes_left == 0) {
            audio_state = AUDIO_FINISHED;
            break;
        }
        bytes_to_read = data_bytes_left;
        if (bytes_to_read > sizeof(pcm_buffer)) bytes_to_read = sizeof(pcm_buffer);
        bytes_to_read &= ~3u;
        frames = fread(pcm_buffer, 4, bytes_to_read / 4u, music_file);
        if (frames == 0) {
            audio_state = AUDIO_FAILED;
            break;
        }
        data_bytes_left -= (unsigned int)(frames * 4u);
        if (frames < AUDIO_BLOCK)
            memset(pcm_buffer + frames * 2u, 0, (AUDIO_BLOCK - frames) * 4u);

        /* sceAudioGetChannelRestLen reports queued sample frames; subtract it
           from submitted frames to estimate the currently audible chart time. */
        submitted_frames += (unsigned int)frames;
        result = sceAudioOutputBlocking(audio_channel, PSP_AUDIO_VOLUME_MAX, pcm_buffer);
        if (result < 0) {
            audio_state = AUDIO_FAILED;
            break;
        }
    }
    if (audio_state == AUDIO_STOPPING) audio_state = AUDIO_IDLE;
    return 0;
}

int audio_sync_open_wav(const char *path)
{
    if (!path) return AUDIO_SYNC_ERR_ARGUMENT;
    audio_sync_close();
    music_file = fopen(path, "rb");
    if (!music_file) return AUDIO_SYNC_ERR_FILE;
    if (parse_wav_header(music_file, &data_offset, &data_bytes_left) < 0) {
        fclose(music_file);
        music_file = NULL;
        return AUDIO_SYNC_ERR_FORMAT;
    }
    total_frames = data_bytes_left / 4u;
    if (fseek(music_file, (long)data_offset, SEEK_SET) != 0) {
        fclose(music_file);
        music_file = NULL;
        return AUDIO_SYNC_ERR_FILE;
    }
    audio_channel = sceAudioChReserve(PSP_AUDIO_NEXT_CHANNEL, AUDIO_BLOCK,
                                      PSP_AUDIO_FORMAT_STEREO);
    if (audio_channel < 0) {
        fclose(music_file);
        music_file = NULL;
        return AUDIO_SYNC_ERR_AUDIO;
    }
    submitted_frames = 0;
    audio_state = AUDIO_IDLE;
    return AUDIO_SYNC_OK;
}

int audio_sync_play(void)
{
    if (!music_file || audio_channel < 0) return AUDIO_SYNC_ERR_ARGUMENT;
    audio_sync_stop();
    if (fseek(music_file, (long)data_offset, SEEK_SET) != 0) return AUDIO_SYNC_ERR_FILE;
    data_bytes_left = total_frames * 4u;
    submitted_frames = 0;
    audio_thread_id = sceKernelCreateThread("osu_audio_stream", audio_thread,
                                             0x18, AUDIO_STACK, THREAD_ATTR_USER, NULL);
    if (audio_thread_id < 0) return AUDIO_SYNC_ERR_AUDIO;
    audio_state = AUDIO_PLAYING;
    if (sceKernelStartThread(audio_thread_id, 0, NULL) < 0) {
        audio_state = AUDIO_STOPPING;
        sceKernelWaitThreadEnd(audio_thread_id, NULL);
        sceKernelDeleteThread(audio_thread_id);
        audio_thread_id = -1;
        return AUDIO_SYNC_ERR_AUDIO;
    }
    return AUDIO_SYNC_OK;
}

void audio_sync_stop(void)
{
    if (audio_thread_id >= 0) {
        audio_state = AUDIO_STOPPING;
        sceKernelWaitThreadEnd(audio_thread_id, NULL);
        sceKernelDeleteThread(audio_thread_id);
        audio_thread_id = -1;
    }
    if (music_file) fseek(music_file, (long)data_offset, SEEK_SET);
    submitted_frames = 0;
    audio_state = AUDIO_IDLE;
}

void audio_sync_close(void)
{
    audio_sync_stop();
    if (audio_channel >= 0) {
        sceAudioChRelease(audio_channel);
        audio_channel = -1;
    }
    if (music_file) {
        fclose(music_file);
        music_file = NULL;
    }
    total_frames = 0;
    data_bytes_left = 0;
    data_offset = 0;
}

unsigned int audio_sync_time_ms(void)
{
    unsigned int played;
    int queued;
    if (audio_state == AUDIO_FINISHED)
        return (unsigned int)(((unsigned long long)total_frames * 1000u) / AUDIO_RATE);
    if (audio_state != AUDIO_PLAYING || audio_channel < 0) return 0;
    queued = sceAudioGetChannelRestLen(audio_channel);
    played = submitted_frames;
    if (queued > 0) {
        if ((unsigned int)queued >= played) played = 0;
        else played -= (unsigned int)queued;
    }
    if (played > total_frames) played = total_frames;
    return (unsigned int)(((unsigned long long)played * 1000u) / AUDIO_RATE);
}

int audio_sync_is_playing(void)
{
    return audio_state == AUDIO_PLAYING;
}

int audio_sync_is_finished(void)
{
    return audio_state == AUDIO_FINISHED || audio_state == AUDIO_FAILED;
}

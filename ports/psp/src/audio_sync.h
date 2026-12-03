#ifndef AUDIO_SYNC_H
#define AUDIO_SYNC_H

#define AUDIO_SYNC_OK 0
#define AUDIO_SYNC_ERR_ARGUMENT -1
#define AUDIO_SYNC_ERR_FILE -2
#define AUDIO_SYNC_ERR_FORMAT -3
#define AUDIO_SYNC_ERR_AUDIO -4

/* Supports PCM WAV, 16-bit stereo, 44100 Hz. Does not decode MP3/OGG. */
int audio_sync_open_wav(const char *path);
int audio_sync_play(void);
void audio_sync_stop(void);
void audio_sync_close(void);
unsigned int audio_sync_time_ms(void);
int audio_sync_is_playing(void);
int audio_sync_is_finished(void);

#endif

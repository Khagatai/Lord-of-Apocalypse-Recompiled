/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Gain on this process's SDL logical playback devices, after the PSP mixer.
 * This covers movies and gameplay alike; guest samples/queues/timing are untouched. */
#include "host_audio.h"
#include <SDL3/SDL.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
static SDL_AudioDeviceID playback[16];
static int volume = -1;
static void report_gain(SDL_AudioDeviceID id,const char *event) {
    const char *diagnostics=getenv("LOA_AUDIO_DIAGNOSTICS");
    if(diagnostics&&!strcmp(diagnostics,"1"))
        fprintf(stderr,"LOA_AUDIO_GAIN: event=%s device=%u master=%d actual=%.3f\n",event,(unsigned)id,loa_host_volume(),(double)SDL_GetAudioDeviceGain(id));
}
SDL_AudioDeviceID __real_SDL_OpenAudioDevice(SDL_AudioDeviceID, const SDL_AudioSpec *);
void __real_SDL_CloseAudioDevice(SDL_AudioDeviceID);
int loa_host_volume(void) {
    if (volume < 0) {
        const char *s = getenv("LOA_MASTER_VOLUME");
        char *end; long n = s ? strtol(s, &end, 10) : 100;
        volume = s && (end == s || *end || n < 0 || n > 100) ? 100 : (int)n;
    }
    return volume;
}
int loa_host_volume_set(int percent) {
    if (percent < 0 || percent > 100) return 0;
    int old = loa_host_volume();
    for (unsigned i = 0; i < 16; i++) {
        if (playback[i] && !SDL_SetAudioDeviceGain(playback[i], percent / 100.0f)) {
            fprintf(stderr, "LOA_AUDIO: volume change failed: %s\n", SDL_GetError());
            for (unsigned j = 0; j < i; j++) if (playback[j]) SDL_SetAudioDeviceGain(playback[j], old / 100.0f);
            return 0;
        }
    }
    volume = percent;
    for(unsigned i=0;i<16;i++)if(playback[i])report_gain(playback[i],"change");
    return 1;
}
SDL_AudioDeviceID __wrap_SDL_OpenAudioDevice(SDL_AudioDeviceID requested, const SDL_AudioSpec *spec) {
    SDL_AudioDeviceID id = __real_SDL_OpenAudioDevice(requested, spec);
    if (id && SDL_IsAudioDevicePlayback(id)) {
        for (unsigned i = 0; i < 16; i++) if (!playback[i]) {
            playback[i] = id;
            if (!SDL_SetAudioDeviceGain(id, loa_host_volume() / 100.0f))
                fprintf(stderr, "LOA_AUDIO: initial volume failed: %s\n", SDL_GetError());
            report_gain(id,"open");
            break;
        }
    }
    return id;
}
void __wrap_SDL_CloseAudioDevice(SDL_AudioDeviceID id) {
    for (unsigned i = 0; i < 16; i++) if (playback[i] == id) playback[i] = 0;
    __real_SDL_CloseAudioDevice(id);
}

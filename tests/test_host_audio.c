/* Real SDL logical devices and bound streams, synthetic PCM only. */
#include <SDL3/SDL.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include "host_audio.h"
static void gain(SDL_AudioDeviceID id,int percent) {
    assert(fabsf(SDL_GetAudioDeviceGain(id)-percent/100.f)<0.0001f);
}
int main(void) {
    assert(SDL_Init(SDL_INIT_AUDIO));
    SDL_AudioSpec spec={SDL_AUDIO_F32,2,48000};
    SDL_AudioDeviceID gameplay=SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec);
    assert(gameplay);gain(gameplay,35);
    SDL_AudioStream *game=SDL_CreateAudioStream(&spec,&spec);assert(game&&SDL_BindAudioStream(gameplay,game));
    assert(loa_host_volume_set(0));gain(gameplay,0);
    SDL_AudioDeviceID movie=SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec);
    assert(movie);gain(movie,0);
    SDL_AudioStream *cutscene=SDL_CreateAudioStream(&spec,&spec);assert(cutscene&&SDL_BindAudioStream(movie,cutscene));
    float pcm[512];for(int i=0;i<512;i++)pcm[i]=sinf(i*0.2f)*0.1f;
    for(int percent=0;percent<=100;percent+=25) {
        assert(SDL_PutAudioStreamData(game,pcm,sizeof pcm)&&SDL_PutAudioStreamData(cutscene,pcm,sizeof pcm));
        assert(loa_host_volume_set(percent));gain(gameplay,percent);gain(movie,percent);
        SDL_Delay(5);gain(gameplay,percent);gain(movie,percent);
    }
    assert(!loa_host_volume_set(-1)&&!loa_host_volume_set(101));gain(gameplay,100);gain(movie,100);
    SDL_DestroyAudioStream(cutscene);SDL_CloseAudioDevice(movie);
    assert(loa_host_volume_set(25));gain(gameplay,25);
    movie=SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec);assert(movie);gain(movie,25);
    SDL_CloseAudioDevice(movie);SDL_DestroyAudioStream(game);SDL_CloseAudioDevice(gameplay);SDL_Quit();
    puts("PASS: real SDL playback devices/streams inherit master volume and mute, update live and retain gain after movie-device reopening");
    return 0;
}

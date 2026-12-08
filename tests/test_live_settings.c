#include "recomp.h"
#include "live_settings.h"
#include "ace.h"
#include "gpu_sdl3vk/sdl3vk.h"
#include <SDL3/SDL.h>
#include <assert.h>
#include <stdio.h>
int loa_live_gpu_check(void);
int __wrap_main(int argc,char **argv) {
    (void)argc;(void)argv;setvbuf(stdout,NULL,_IONBF,0);
    sr_mem_init();ace_init_from_env();gui_init("Lord of Apocalypse live settings check");
    assert(loa_live_gpu_check());
    char error[180];uint32_t pixels[480*272];
    for(int i=0;i<480*272;i++)pixels[i]=i%480<240?0xffdd2233:0xff22aadd;
    for(int cycle=0;cycle<2;cycle++) {
        assert(loa_live_apply(3,1,error,sizeof error));
        assert(loa_live_apply(5,cycle,error,sizeof error));
        for(int value=0;value<2;value++) {
            assert(loa_live_apply(7,value,error,sizeof error));
            assert(sdl3vk_present_rgba(pixels)>0);
        }
        assert(loa_live_apply(2,1,error,sizeof error));
        assert(sdl3vk_fullscreen()==1);
        assert(loa_live_apply(3,0,error,sizeof error)); /* Deferred window size. */
        assert(loa_live_apply(2,0,error,sizeof error));
        assert(loa_live_apply(3,0,error,sizeof error));
        assert(sdl3vk_fullscreen()==0);
        assert(loa_live_apply(4,cycle,error,sizeof error));
        assert(sdl3vk_present_scaling()==cycle);
        assert(loa_live_apply(6,cycle,error,sizeof error));
        assert(sdl3vk_hud_is_enabled()==cycle);
    }
    gui_shutdown();
    puts("PASS: real Vulkan window/fullscreen, deferred size, VSync swapchain changes, FSR on/off presentation, scaling and HUD; clean shutdown");
    return 0;
}

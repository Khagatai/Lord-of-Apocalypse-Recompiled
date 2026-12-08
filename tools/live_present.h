/* SPDX-License-Identifier: GPL-3.0-or-later
 * Included in an identity-checked private copy of sdl3vk.c. Called by F1 only,
 * on the presentation thread, outside command recording. */
int loa_live_present(int index,int code,char *error,size_t capacity) {
    if(!s_win||!s_dev){snprintf(error,capacity,"The Vulkan window is unavailable.");return 0;}
    if(index==8)return loa_live_af_limit;
    if(index==2) {
        if(!sdl3vk_set_fullscreen(code)){snprintf(error,capacity,"The window manager rejected fullscreen.");return 0;}
        return 1;
    }
    if(index==4)return sdl3vk_set_present_scaling(code);
    if(index==6){sdl3vk_hud_set_enabled(code);return 1;}
    if(index==3) {
        static const int sizes[][2]={{960,544},{1280,720},{1600,900},{1920,1080},{2560,1440},{3840,2160}};
        if(code<0||code>=6)return 0;
        if(SDL_GetWindowFlags(s_win)&SDL_WINDOW_FULLSCREEN) {
            snprintf(error,capacity,"Window size is saved for when you leave fullscreen.");return 1;
        }
        int ww,wh,pw,ph;SDL_GetWindowSize(s_win,&ww,&wh);SDL_GetWindowSizeInPixels(s_win,&pw,&ph);
        if(ww<=0||wh<=0||pw<=0||ph<=0)return 0;
        if(!SDL_SetWindowSize(s_win,(int)((int64_t)sizes[code][0]*ww/pw),(int)((int64_t)sizes[code][1]*wh/ph))) {
            snprintf(error,capacity,"Window resize failed: %s",SDL_GetError());return 0;
        }
        if(!SDL_SyncWindow(s_win)){snprintf(error,capacity,"The window manager did not confirm the resize.");return 0;}
        return 1;
    }
    if(index==5) {
        if(code<0||code>1)return 0;
        int previous=loa_live_vsync;loa_live_vsync=code;
        if(create_swapchain())return 1;
        loa_live_vsync=previous;
        if(!create_swapchain())snprintf(error,capacity,"VSync change and swapchain recovery failed.");
        else snprintf(error,capacity,"The GPU refused the VSync change; previous mode restored.");
        return 0;
    }
    return 0;
}

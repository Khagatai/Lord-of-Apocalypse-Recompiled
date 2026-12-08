/* SPDX-License-Identifier: GPL-3.0-or-later
 * Included in the private gui.c. Keep the FSR instance alive when disabled:
 * in-flight presents may still reference it. Normal GUI shutdown releases it. */
int loa_live_fsr(int enabled,char *error,size_t capacity) {
    Sdl3VkInfo info={0};
    if(!sdl3vk_get_vk(&info)){snprintf(error,capacity,"FSR needs the Vulkan renderer.");return 0;}
    if(enabled&&!s_fsr1) {
        s_fsr1=gui_fsr1_make(error,capacity);
        if(!s_fsr1)return 0;
    }
    loa_live_fsr_disabled=!enabled;
    sdl3vk_set_upscale_pass(gui_upscale_pass);
    sdl3vk_set_record_upscale_pass(gui_record_upscale_pass);
    sr_flight_set_present_upscale(enabled?"fsr1":"off");
    return 1;
}

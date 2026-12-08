/* SPDX-License-Identifier: GPL-3.0-or-later
 * Included only by the private, identity-checked gui.c. F1 owns input, never
 * scheduler time. Layout/settings run before GPU command recording, not in it. */
#ifdef SR_SDL3VK
#include "controller_notice_ui.h"
const NkUiDrawList *loa_overlay_host_frame(NkOverlayHost *,int,int,float,float,NkOverlayModel *,NkOverlayAction *,float *);
const NkUiTextBackend *loa_overlay_host_text(NkOverlayHost *);
static const NkUiDrawList *loa_menu_layout(int,int,float,float);
static AceUi *loa_menu_gpu;
static const NkUiDrawList *loa_menu_list;
static float loa_menu_density=1;
static int loa_menu_w,loa_menu_h,loa_menu_failed;
static float loa_menu_display_scale;

int loa_menu_is_open(void) { return loa_menu_live && s_pause_open; }
static void loa_menu_close(void) {
    if (!loa_menu_live) return;
    loa_menu_list=NULL;
    gui_pause_leave();
    loa_menu_live=0;
    fprintf(stderr,"LOA_MENU: closed; guest was never paused; vcount=%u\n",sr_display_vcount());
}
static void loa_menu_toggle(void) {
    if (loa_menu_live) { loa_menu_close();return; }
    if (s_pause_open || gui_pause_busy_reason()) return;
    loa_menu_live=1;
    gui_pause_enter();
    if (!s_pause_host) {
        fprintf(stderr,"LOA_MENU: could not open menu; gameplay continues\n");
        loa_menu_close();return;
    }
    loa_menu_w=loa_menu_h=0;
    fprintf(stderr,"LOA_MENU: opened; guest and networking continue; vcount=%u\n",sr_display_vcount());
}
static void loa_menu_tick(void) {
    if (!loa_menu_is_open()) return;
    if (s_pause_resume) { loa_menu_close();return; }
    int w=0,h=0,rgba=0;
    if (!sdl3vk_overlay_extent(&w,&h,&rgba)) return;
    float scale=1,points=1;
    (void)sdl3vk_window_scales(&scale,&points);
    if (w!=loa_menu_w || h!=loa_menu_h || scale!=loa_menu_display_scale) s_pause_dirty=1;
    if (nk_overlay_host_due(s_pause_host,(double)SDL_GetTicksNS()/1e9)) s_pause_dirty=1;
    if (!s_pause_dirty) return;
    s_pause_dirty=0;
    loa_menu_list=loa_menu_layout(w,h,scale,points);
    loa_menu_w=w;loa_menu_h=h;loa_menu_display_scale=scale;
    if (s_pause_resume) loa_menu_close();
}
/* Called by the existing title UI-pass chain after the real game present. */
void loa_menu_record(const Sdl3VkUiPass *p) {
    if (!loa_menu_is_open() || !loa_menu_list || loa_menu_failed) return;
    if (!loa_menu_gpu) {
        Sdl3VkInfo vk={0};char error[256]="Vulkan device unavailable";
        if (sdl3vk_get_vk(&vk) && vk.get_instance_proc_addr) {
            AceUiInit init={0};
            init.get_instance_proc_addr=(PFN_vkGetInstanceProcAddr)vk.get_instance_proc_addr;
            init.instance=(VkInstance)vk.instance;init.physical_device=(VkPhysicalDevice)vk.physical;
            init.device=(VkDevice)vk.device;init.queue=(VkQueue)vk.queue;init.queue_family=vk.queue_family;
            init.frames_in_flight=SDL3VK_PRESENT_FRAMES;init.text=loa_overlay_host_text(s_pause_host);
            loa_menu_gpu=loa_notice_ui_create(&init,error,sizeof error);
        }
        if (!loa_menu_gpu) {
            fprintf(stderr,"LOA_MENU: Vulkan menu unavailable: %s; closing menu\n",error);
            loa_menu_failed=1;s_pause_resume=1;return;
        }
    }
    AceUiTarget target={0};target.cmd=(VkCommandBuffer)p->cmd;target.frame_slot=p->frame_slot;
    target.format=(VkFormat)p->format;target.extent=(VkExtent2D){p->width,p->height};
    target.images=(const VkImage *)p->images;target.image_count=p->image_count;
    target.image_index=p->image_index;target.swapchain_gen=p->swapchain_gen;
    if (!loa_notice_ui_record_list(loa_menu_gpu,&target,loa_menu_list,loa_menu_density)) {
        fprintf(stderr,"LOA_MENU: Vulkan menu draw failed; closing menu, gameplay continues\n");
        loa_menu_failed=1;s_pause_resume=1;
    }
}
static void loa_menu_release(void) {
    loa_menu_list=NULL;loa_menu_live=0;
    loa_notice_ui_destroy(loa_menu_gpu);loa_menu_gpu=NULL;loa_menu_failed=0;
}
#endif

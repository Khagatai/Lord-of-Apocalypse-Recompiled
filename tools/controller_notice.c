/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "controller_notice_state.h"
#include "controller_notice_ui.h"
#include "gpu_sdl3vk/sdl3vk.h"
#include "overlay_host.h"
#include <SDL3/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int __real_sdl3vk_init(const char *);
int __real_sdl3vk_poll(void);
int __real_sdl3vk_take_pause_request(void);
void __real_sdl3vk_shutdown(void);
void __real_sdl3vk_set_ui_pass(void (*)(const Sdl3VkUiPass *));

static LoaControllerNotice state;
static AceUi *notice_ui;
static NkOverlayFonts *fonts;
static int renderer_live, ui_failed;
static void (*upstream_pass)(const Sdl3VkUiPass *);

static void observe(int loss) {
    int before = state.kind;
    uint64_t until = state.until_ns;
    loa_controller_observe(&state, sdl3vk_pad_present(), loss, SDL_GetTicksNS());
    if (before != state.kind || until != state.until_ns)
        fprintf(stderr, "LOA_CONTROLLER: %s; gameplay continues\n",
                state.kind == LOA_PAD_NOTICE_LOST ? "disconnected; keyboard fallback active" : "connected");
}

static int ensure_ui(void) {
    if (notice_ui) return 1;
    if (ui_failed) return 0;
    char error[256] = "Vulkan device unavailable";
    Sdl3VkInfo vk = {0};
    if (sdl3vk_get_vk(&vk) && vk.get_instance_proc_addr) {
        fonts = nk_overlay_fonts_create(getenv("SR_UI_ROOT"), error, sizeof(error));
        if (fonts) {
            AceUiInit init = {0};
            init.get_instance_proc_addr = (PFN_vkGetInstanceProcAddr)vk.get_instance_proc_addr;
            init.instance = (VkInstance)vk.instance;
            init.physical_device = (VkPhysicalDevice)vk.physical;
            init.device = (VkDevice)vk.device;
            init.queue = (VkQueue)vk.queue;
            init.queue_family = vk.queue_family;
            init.frames_in_flight = SDL3VK_PRESENT_FRAMES;
            init.text = nk_overlay_fonts_text(fonts);
            notice_ui = loa_notice_ui_create(&init, error, sizeof(error));
        }
    }
    if (!notice_ui) {
        nk_overlay_fonts_destroy(fonts); fonts = NULL;
        ui_failed = 1;
        fprintf(stderr, "LOA_CONTROLLER: notification unavailable: %s\n", error);
    }
    return notice_ui != NULL;
}

static void notice_pass(const Sdl3VkUiPass *p) {
    if (upstream_pass) upstream_pass(p);
    extern void loa_menu_record(const Sdl3VkUiPass *);
    loa_menu_record(p);
    int kind = loa_controller_notice_kind(&state, SDL_GetTicksNS());
    if (!kind || !ensure_ui()) return;
    AceUiFrame frame = {0};
    frame.pixel_w = p->width; frame.pixel_h = p->height;
    frame.display_scale = 1;
    float pixels_per_point;
    (void)sdl3vk_window_scales(&frame.display_scale, &pixels_per_point);
    frame.reduce_motion = 1;
    frame.notice_alpha = 1;
    frame.notice_head = kind == LOA_PAD_NOTICE_LOST ? "Controller disconnected" : "Controller connected";
    frame.notice = kind == LOA_PAD_NOTICE_LOST
        ? "Keyboard controls are active. F1 for bindings."
        : "Controller input is available.";
    AceUiTarget target = {0};
    target.cmd = (VkCommandBuffer)p->cmd;
    target.frame_slot = p->frame_slot;
    target.format = (VkFormat)p->format;
    target.extent = (VkExtent2D){p->width, p->height};
    target.images = (const VkImage *)p->images;
    target.image_count = p->image_count; target.image_index = p->image_index;
    target.swapchain_gen = p->swapchain_gen;
    (void)loa_notice_ui_record(notice_ui, &target, &frame);
}

void __wrap_sdl3vk_set_ui_pass(void (*pass)(const Sdl3VkUiPass *)) {
    upstream_pass = pass;
    __real_sdl3vk_set_ui_pass(renderer_live ? notice_pass : pass);
}
int __wrap_sdl3vk_init(const char *title) {
    int ok = __real_sdl3vk_init(title);
    if (ok) {
        renderer_live = 1;
        memset(&state, 0, sizeof(state));
        __real_sdl3vk_set_ui_pass(notice_pass);
    }
    return ok;
}
int __wrap_sdl3vk_poll(void) {
    int running = __real_sdl3vk_poll();
    observe(0); /* Also observes disconnects while F1 or the keyboard UI owns input. */
    return running;
}
int __wrap_sdl3vk_take_pause_request(void) {
    int request = __real_sdl3vk_take_pause_request();
    observe(request == SDL3VK_PAUSE_REQUEST_PAD_LOST);
    /* Keyboard/mouse bindings are already merged by the real input poll. Never
     * claim input or change the user's profile; manual pause still takes priority. */
    return request == SDL3VK_PAUSE_REQUEST_PAD_LOST ? SDL3VK_PAUSE_REQUEST_NONE : request;
}
void __wrap_sdl3vk_shutdown(void) {
    renderer_live = 0;
    __real_sdl3vk_set_ui_pass(NULL);
    loa_notice_ui_destroy(notice_ui); notice_ui = NULL;
    nk_overlay_fonts_destroy(fonts); fonts = NULL;
    upstream_pass = NULL; ui_failed = 0;
    memset(&state, 0, sizeof(state));
    __real_sdl3vk_shutdown();
}

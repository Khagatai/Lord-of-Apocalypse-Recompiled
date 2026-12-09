/* Synthetic devices exercise the production SDL presenter and title wrappers.
 * No ISO, guest execution, real save, Steam session or physical HID is used. */
#include "controller_notice_state.h"
#include "controller_notice_ui.h"
#include "gpu_sdl3vk/sdl3vk.h"
#include "nk_ui_draw.h"
#include <SDL3/SDL.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

static void state_tests(void) {
    LoaControllerNotice s = {0};
    loa_controller_observe(&s, 0, 0, 100);
    assert(!loa_controller_notice_kind(&s, 100)); /* Keyboard-only startup. */
    loa_controller_observe(&s, 1, 0, 200);
    assert(!loa_controller_notice_kind(&s, 200));
    loa_controller_observe(&s, 0, 0, 300);
    assert(loa_controller_notice_kind(&s, 300) == LOA_PAD_NOTICE_LOST);
    uint64_t until = s.until_ns;
    for (int fps = 30; fps <= 60; fps += 30) {
        for (int i = 1; i < fps * 6; i++) {
            uint64_t now = 300 + UINT64_C(1000000000) * i / fps;
            loa_controller_observe(&s, 0, 0, now);
            assert(s.until_ns == until);
            assert(loa_controller_notice_kind(&s, now) == LOA_PAD_NOTICE_LOST);
        }
        assert(!loa_controller_notice_kind(&s, until));
    }
    loa_controller_observe(&s, 1, 0, until + 1);
    assert(loa_controller_notice_kind(&s, until + 1) == LOA_PAD_NOTICE_CONNECTED);
    assert(!loa_controller_notice_kind(&s, until + UINT64_C(3000000001)));
    loa_controller_observe(&s, 0, 1, until + UINT64_C(4000000000));
    assert(s.kind == LOA_PAD_NOTICE_LOST);
    until = s.until_ns;
    loa_controller_observe(&s, 0, 1, until - 1);
    assert(s.until_ns == until); /* Latched event doesn't restart the same loss. */
    memset(&s, 0, sizeof(s));
    loa_controller_observe(&s, 0, 1, 100);
    assert(s.kind == LOA_PAD_NOTICE_LOST); /* Loss before the first sample. */
    puts("PASS: wall-clock expiry, startup, repeated loss, 30/60 FPS and reconnect state");
}

static NkUiTextSize measure(void *u, int f, int px, const char *s, size_t n) {
    (void)u; (void)f; (void)s;
    return (NkUiTextSize){(float)n * px * .6f, px * 1.25f, (float)px};
}
static void layout_tests(void) {
    static const int sizes[][3] = {{480,272,1},{960,544,1},{1280,720,1},{1920,1080,1},
        {2560,1440,2},{3840,2160,2},{5120,1440,2}};
    NkUiTextBackend text = {0}; text.measure = measure;
    NkUiConfig config = {0}; config.host = NK_UI_HOST_OVERLAY; config.text = &text;
    NkUi *ui = nk_ui_create(&config); assert(ui);
    for (unsigned i = 0; i < sizeof sizes / sizeof *sizes; i++) {
        AceUiFrame f = {0};
        f.pixel_w = sizes[i][0]; f.pixel_h = sizes[i][1]; f.display_scale = sizes[i][2];
        f.notice_head = "Controller disconnected";
        f.notice = "Keyboard controls are active. F1 for bindings.";
        NkUiViewport vp; loa_notice_ui_viewport(&f, &vp);
        NkUiScale scale = nk_ui_scale_for_viewport(&vp);
        nk_ui_set_viewport(ui, &vp); nk_ui_begin(ui, i);
        loa_controller_notice_layout(ui, &f);
        const NkUiDrawList *list = nk_ui_end(ui); assert(list && list->ncmd);
        int card[4] = {0}, found = 0, texts = 0;
        for (unsigned j = 0; j < list->ncmd; j++) {
            const NkUiDrawCmd *c = &list->cmd[j];
            if (c->element_id == ACE_UI_ID_NOTICE && c->kind == NK_UI_DRAW_RECTANGLE) {
                memcpy(card, c->bounds, sizeof card); found = 1;
            }
        }
        assert(found);
        assert((card[0] + card[2]) / 2 > f.pixel_w / 2 && card[1] > f.pixel_h / 2);
        assert(abs(card[2] - (f.pixel_w - (int)(16 * scale.density))) <= 2);
        assert(abs(card[3] - (f.pixel_h - (int)(16 * scale.density))) <= 2);
        for (unsigned j = 0; j < list->ncmd; j++) {
            const NkUiDrawCmd *c = &list->cmd[j];
            if (c->kind != NK_UI_DRAW_TEXT) continue;
            texts++;
            assert(c->bounds[0] >= card[0] && c->bounds[1] >= card[1]);
            assert(c->bounds[2] <= card[2] && c->bounds[3] <= card[3]);
            assert(c->bounds[2] <= f.pixel_w && c->bounds[3] <= f.pixel_h);
        }
        assert(texts >= 2);
    }
    nk_ui_destroy(ui);
    puts("PASS: bottom-right card and readable text fit 480x272 windows through 4K and ultrawide");
}

static SDL_JoystickID attach(Uint16 vendor, Uint16 product) {
    SDL_VirtualJoystickDesc d; SDL_INIT_INTERFACE(&d);
    d.type = SDL_JOYSTICK_TYPE_GAMEPAD; d.naxes = SDL_GAMEPAD_AXIS_COUNT; d.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
    d.axis_mask = (1u << SDL_GAMEPAD_AXIS_COUNT) - 1;
    d.button_mask = (1u << SDL_GAMEPAD_BUTTON_COUNT) - 1;
    d.vendor_id = vendor; d.product_id = product; d.name = "LoA disconnect regression";
    SDL_JoystickID id = SDL_AttachVirtualJoystick(&d); assert(id); return id;
}
static void key(SDL_Scancode sc, SDL_Keycode sym) {
    (void)sc;
    int n; SDL_Window **windows = SDL_GetWindows(&n); assert(n == 1);
    HWND hwnd = SDL_GetPointerProperty(SDL_GetWindowProperties(windows[0]), SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
    UINT vk = sym == SDLK_F1 ? VK_F1 : sym == SDLK_ESCAPE ? VK_ESCAPE : 'X';
    LPARAM lp = 1 | (MapVirtualKeyW(vk, MAPVK_VK_TO_VSC) << 16);
    assert(PostMessageW(hwnd, WM_KEYDOWN, vk, lp));
    assert(PostMessageW(hwnd, WM_KEYUP, vk, lp | (1u << 30) | (1u << 31)));
    SDL_free(windows);
    SDL_Delay(10);
}
static int claimed_events;
static void claim(const void *event, void *user) { (void)event; (void)user; claimed_events++; }
static uint32_t frame[480 * 272];
static int pass_calls;
static void other_pass(const Sdl3VkUiPass *p) { assert(p->width); pass_calls++; }
static void sample(void) {
    assert(sdl3vk_poll());
    assert(sdl3vk_present_rgba(frame) == 1);
}

int __wrap_main(int argc, char **argv) {
    assert(argc == 3);
    extern void sr_mem_init(void);sr_mem_init(); /* Mouse-camera gating reads the empty synthetic arena. */
    state_tests(); layout_tests();
    int fps = atoi(argv[2]); assert(fps == 30 || fps == 60);
    assert(sdl3vk_init("LoA controller disconnect test"));
    /* Process initial device/focus events before attaching the fixture.
     * Presence is published by the first input poll; checking it immediately
     * after init can miss a connected pad and let it take the fixture's input. */
    assert(sdl3vk_poll());
    if (sdl3vk_pad_present()) {
        puts("SKIP: disconnect physical controllers before the virtual-device integration test");
        sdl3vk_shutdown(); return 77;
    }
    sdl3vk_set_ui_pass(other_pass);
    SDL_JoystickID id = attach(0x054c, 0x0ce6);
    sample(); assert(sdl3vk_pad_present());
    SDL_Joystick *joy = SDL_OpenJoystick(id); assert(joy);
    SDL_SetJoystickVirtualAxis(joy, SDL_GAMEPAD_AXIS_LEFTX, 25000);
    SDL_SetJoystickVirtualButton(joy, SDL_GAMEPAD_BUTTON_SOUTH, true);
    sample(); assert(sdl3vk_buttons() & 0x4000);
    (void)sdl3vk_consume_button_pulses();
    /* Removing a nonactive second pad must not disturb the active controller. */
    SDL_JoystickID second = attach(0x045e, 0x02ea); sample();
    assert(SDL_DetachVirtualJoystick(second)); sample();
    assert(sdl3vk_pad_present() && !sdl3vk_take_pause_request());
    SDL_CloseJoystick(joy);
    assert(SDL_DetachVirtualJoystick(id)); sample();
    assert(!sdl3vk_pad_present() && !sdl3vk_take_pause_request());
    assert(!sdl3vk_input_claimed());
    assert(!(sdl3vk_buttons() & 0x4000));
    uint8_t x, y; sdl3vk_analog(&x, &y); assert(x == 128 && y == 128);
    key(SDL_SCANCODE_X, SDLK_X); assert(sdl3vk_poll());
    assert(sdl3vk_consume_button_pulses() & 0x4000);
    sample();
    assert(!sdl3vk_take_pause_request());
    /* Existing custom mouse bindings also survive; use only an isolated profile. */
    NkInputProfile profile = *sdl3vk_get_input_profile();
    profile.psp_keys[NK_PSP_BTN_CROSS].secondary = NK_HOST_KEY_MOUSE_LEFT;
    char custom[2048], diag[512]; snprintf(custom, sizeof custom, "%s/mouse-profile.json", argv[1]);
    assert(nk_input_profile_save(&profile, custom, diag, sizeof diag) == NK_OK);
    _putenv_s("NK_INPUT_PROFILE", custom); sdl3vk_reset_input_profile(); sdl3vk_init_input_profile();
    SDL_Event click = {0}; click.type = SDL_EVENT_MOUSE_BUTTON_DOWN; click.button.button = SDL_BUTTON_LEFT;
    assert(SDL_PushEvent(&click)); sample(); assert(sdl3vk_buttons() & 0x4000);
    click.type = SDL_EVENT_MOUSE_BUTTON_UP; assert(SDL_PushEvent(&click)); sample();
    (void)sdl3vk_consume_button_pulses(); sample(); assert(!(sdl3vk_buttons() & 0x4000));
    for (int i = 0; i < fps / 2; i++) { sample(); SDL_Delay(1000 / fps); }
    int n; SDL_Window **windows = SDL_GetWindows(&n); assert(n == 1);
    void *hwnd = SDL_GetPointerProperty(SDL_GetWindowProperties(windows[0]), SDL_PROP_WINDOW_WIN32_HWND_POINTER, NULL);
    char path[2048]; snprintf(path, sizeof path, "%s/window.txt", argv[1]);
    FILE *out = fopen(path, "w"); assert(out); fprintf(out, "%llu", (unsigned long long)(uintptr_t)hwnd); fclose(out); SDL_free(windows);
    /* Give the parent test time to capture our owned window. */
    for (int i = 0; i < fps * 2; i++) { sample(); SDL_Delay(1000 / fps); }
    key(SDL_SCANCODE_F1, SDLK_F1); sample();
    assert(sdl3vk_take_pause_request() == SDL3VK_PAUSE_REQUEST_USER);
    id = attach(0x045e, 0x02ea); sample(); assert(sdl3vk_pad_present());
    assert(!sdl3vk_take_pause_request());
    joy = SDL_OpenJoystick(id); assert(joy);
    SDL_SetJoystickVirtualButton(joy, SDL_GAMEPAD_BUTTON_EAST, true); sample();
    assert(sdl3vk_buttons() & 0x2000);
    SDL_SetJoystickVirtualButton(joy, SDL_GAMEPAD_BUTTON_EAST, false); sample();
    (void)sdl3vk_consume_button_pulses();
    /* Disconnecting while F1 owns input must not dismiss the existing menu. */
    sdl3vk_set_input_claim(claim, NULL);
    SDL_CloseJoystick(joy); assert(SDL_DetachVirtualJoystick(id)); sample();
    assert(sdl3vk_input_claimed() && claimed_events && !sdl3vk_take_pause_request());
    sdl3vk_set_input_claim(NULL, NULL);
    /* A simultaneous user-pause/loss keeps the user request. */
    id = attach(0x054c, 0x0ce6); sample();
    key(SDL_SCANCODE_ESCAPE, SDLK_ESCAPE);
    assert(SDL_DetachVirtualJoystick(id)); sample();
    assert(sdl3vk_take_pause_request() == SDL3VK_PAUSE_REQUEST_USER);
    sdl3vk_set_ui_pass(NULL); /* Notice pass survives other UI unregistering. */
    sample(); assert(pass_calls > fps);
    assert(!sdl3vk_validation_error_count());
    sdl3vk_shutdown();
    printf("PASS: real SDL/Vulkan %d FPS disconnect, keyboard fallback, active/nonactive pads, reconnect, manual pause, input claim and UI pass coexistence\n", fps);
    return 0;
}

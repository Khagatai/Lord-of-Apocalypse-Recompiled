"""Private live-settings seams. Never edit or loosen the pinned framework."""
import hashlib
from pathlib import Path
PINS={'gui.c':'74465460cd4144482ac3f86a361be0b8faff5f6a423351617edbfcc69bd7712e',
      'sdl3vk.c':'af3deccf963ac197089e9dbe10b23ae958f2c2e4017f9cc0fc4d1bdfe3e024cf',
      'overlay_host.c':'f0a8a65c8c1697cd3c2229e9e23a8dc5bb50c6651c53725768d2f84f88b7075e'}
def replace(text,old,new,count=1):
    if text.count(old)!=count:raise ValueError('Live settings source anchor changed: '+old[:70])
    return text.replace(old,new)
def render(name,data):
    if hashlib.sha256(data).hexdigest()!=PINS[name]:raise ValueError('Live settings upstream hash mismatch: '+name)
    text=data.decode()
    if name=='sdl3vk.c':
        text=replace(text,'    if (g_ace_on && ace_effective()->af > 0) {','    if (1) { /* Reserve optional AF support for live title settings. */')
        text=replace(text,'            ace_features.samplerAnisotropy = VK_TRUE;','            loa_live_af_limit = device_max;\n            ace_features.samplerAnisotropy = VK_TRUE;')
        text=replace(text,'static SDL_Window      *s_win;','static int loa_live_af_limit,loa_live_vsync=-1;\nstatic SDL_Window      *s_win;')
        text=replace(text,'int sdl3vk_init(const char *title) {','int sdl3vk_init(const char *title) {\n    loa_live_af_limit=0;loa_live_vsync=-1;')
        text=replace(text,'        vsync_on = !vs || !vs[0] || atoi(vs) != 0;',
                     '        vsync_on = loa_live_vsync>=0 ? loa_live_vsync : (!vs || !vs[0] || atoi(vs) != 0);')
        text=replace(text,'        if (s_claim_sink) {','        if (loa_bind_event(&ev)) continue;\n        if (!s_claim_sink && !s_text_claim) loa_mouse_event(&ev);\n        if (s_claim_sink) {')
        text=replace(text,'        aim_set_capture(aim_on);','        aim_set_capture(aim_on || (loa_mouse_wants_capture() && !s_claim_sink && !s_text_claim && (SDL_GetWindowFlags(s_win)&SDL_WINDOW_INPUT_FOCUS)));')
        text=replace(text,'    s_raw_buttons = b;','    if (!s_claim_sink && !s_text_claim) b |= loa_mouse_target_buttons();\n    s_raw_buttons = b;')
        text=replace(text,'static void aim_reset(void) {','static void aim_reset(void) {\n    if (s_claim_sink || s_text_claim) loa_mouse_reset();')
        text='#include "input_runtime.h"\n'+text
        text+='\n#include "live_present.h"\n'
    elif name=='overlay_host.c':
        start=text.index('bool nk_overlay_host_draw(')
        end=text.index('\nvoid nk_overlay_host_unbind(',start)
        frame=text[start:end]
        frame=replace(frame,'bool nk_overlay_host_draw(NkOverlayHost *host, SDL_Renderer *renderer, float display_scale,',
                      'const NkUiDrawList *loa_overlay_host_frame(NkOverlayHost *host, int pixel_w, int pixel_h, float display_scale,')
        frame=replace(frame,'    int pixel_w = 0;\n    int pixel_h = 0;\n','')
        frame=replace(frame,'                          NkOverlayAction *action) {','                          NkOverlayAction *action, float *density) {')
        frame=replace(frame,'    scale = nk_ui_scale_for_viewport(&host->viewport);','    scale = nk_ui_scale_for_viewport(&host->viewport);\n    if (density) *density=scale.density;')
        a=frame.index('    if (host == NULL || renderer == NULL')
        b=frame.index('    host->viewport.pixel_w',a)
        frame=frame[:a]+'    if (!host || !model || !host->state.open || pixel_w<=0 || pixel_h<=0) return NULL;\n'+frame[b:]
        frame=replace(frame,'    nk_ui_sdlr_set_scale(host->backend, scale.density);','')
        frame=replace(frame,'    return nk_ui_sdlr_render(host->backend, list);','    return list;')
        text+='\n'+frame+'\nconst NkUiTextBackend *loa_overlay_host_text(NkOverlayHost *host) { return host ? &host->text : NULL; }\n'
    else:
        a=text.index('        NkOverlayModel model;\n',text.index('static int gui_pause_compose('))
        b=text.index('        if (!nk_overlay_host_draw(',a)
        model=text[a:b].replace('        float display_scale = 1.0f, pixels_per_point = 1.0f;\n','').replace('        (void)sdl3vk_window_scales(&display_scale, &pixels_per_point);\n','')
        text=replace(text,'static void sr_gui_take_pause_request(void) {',
                     'static int loa_menu_live;\nstatic void loa_menu_toggle(void);\nstatic void loa_menu_tick(void);\nstatic void loa_menu_release(void);\nstatic void sr_gui_take_pause_request(void) {')
        text=replace(text,'    (void)sched_pause_request(request == SDL3VK_PAUSE_REQUEST_PAD_LOST\n                                  ? SR_PAUSE_SRC_PAD_LOST : SR_PAUSE_SRC_USER);',
                     '    if (request == SDL3VK_PAUSE_REQUEST_USER) loa_menu_toggle();')
        text=replace(text,'    sr_gui_take_pause_request();','    sr_gui_take_pause_request();\n    loa_menu_tick();')
        text=replace(text,'    s_pause_have_frame = gui_pause_freeze();','    s_pause_have_frame = loa_menu_live ? 0 : gui_pause_freeze();')
        text=replace(text,'        if (s_pause_open) sdl3vk_set_input_claim(NULL, NULL);','        loa_menu_release();\n        if (s_pause_open) sdl3vk_set_input_claim(NULL, NULL);')
        text=replace(text,'static Fsr1Pass *s_fsr1;', 'static int loa_live_fsr_disabled;\nstatic Fsr1Pass *s_fsr1;')
        text=replace(text,'    if (!s_fsr1) return NULL;','    if (!s_fsr1 || loa_live_fsr_disabled) return NULL;')
        text=replace(text,'    if (!s_fsr1 && !s_fsr1_rec) return NULL;','    if (loa_live_fsr_disabled || (!s_fsr1 && !s_fsr1_rec)) return NULL;')
        text+='\n#include "live_upscale.h"\n'
        text+='\n#include "live_menu.h"\n'
        text+='\n#ifdef SR_SDL3VK\nstatic const NkUiDrawList *loa_menu_layout(int w,int h,float display_scale,float pixels_per_point) {\n'+model+'''
        const NkUiDrawList *list=loa_overlay_host_frame(s_pause_host,w,h,display_scale,pixels_per_point,&model,&action,&loa_menu_density);
        gui_pause_act(action);
        return list;
}
#endif
'''
    return text.encode()
def prepare(framework,folder):
    folder=Path(folder);folder.mkdir(parents=True,exist_ok=True);records={}
    for name,relative in (('gui.c','src/rt/gui.c'),('sdl3vk.c','src/rt/gpu_sdl3vk/sdl3vk.c'),('overlay_host.c','src/rt/overlay/overlay_host.c')):
        data=render(name,(Path(framework)/relative).read_bytes());out=folder/name
        if not out.exists() or out.read_bytes()!=data:out.write_bytes(data)
        records[name]=dict(upstream_sha256=PINS[name],generated_sha256=hashlib.sha256(data).hexdigest())
    return records

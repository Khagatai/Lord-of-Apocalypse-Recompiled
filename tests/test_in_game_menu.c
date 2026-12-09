/* Real title menu, fonts, widgets, render backend and audio device gain;
 * synthetic model and mailbox only. Never opens a game image or real save. */
#include "overlay/overlay_host.h"
#include "backend/nk_ui_sdlr.h"
#include "host_audio.h"
#include "title_settings_menu.h"
#include "input_runtime.h"
#include "nk_ui_draw.h"
#include "nk_ui_theme.h"
#include "nk_json.h"
#include <SDL3/SDL.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#define ID(n) NK_OVERLAY_ID(0x020000u+(n))
static NkUi *ui;
static NkUiSdlr *backend;
static SDL_Surface *surface;
static SDL_Renderer *renderer;
static NkOverlayModel model;
static NkOverlayState state;
static NkUiViewport vp;
static const NkUiDrawList *list;
static int live_test_mode,live_test_calls;
unsigned __real_loa_live_capabilities(void);
unsigned __wrap_loa_live_capabilities(void) {
    return live_test_mode?1u<<5:__real_loa_live_capabilities();
}
int __real_loa_live_apply(int,int,char *,size_t);
int __wrap_loa_live_apply(int index,int code,char *error,size_t capacity) {
    if(!live_test_mode)return __real_loa_live_apply(index,code,error,capacity);
    assert(index==5);live_test_calls++;
    snprintf(error,capacity,"Synthetic GPU refusal");return live_test_mode==2;
}
static const char *work,*output;
static int failures;
static double now;
static NkOverlayAction action;
static NkOverlayActionKind observed_action;
static uint64_t backend_ns,present_ns,host_ns;
bool __real_nk_ui_sdlr_render(NkUiSdlr *,const NkUiDrawList *);
bool __wrap_nk_ui_sdlr_render(NkUiSdlr *r,const NkUiDrawList *l) {
    uint64_t start=SDL_GetTicksNS();bool ok=__real_nk_ui_sdlr_render(r,l);backend_ns=SDL_GetTicksNS()-start;return ok;
}
static NkUi *last_frame_ui;
static const NkUiDrawList *last_frame_list;
const NkUiDrawList *__real_nk_ui_end(NkUi *);
const NkUiDrawList *__wrap_nk_ui_end(NkUi *context) {
    last_frame_list=__real_nk_ui_end(context);last_frame_ui=context;return last_frame_list;
}
static void layout_error(void *user,const NkUiLayoutError *e) {
    (void)user;
    fprintf(stderr,"MENU layout error: kind=%d fatal=%d\n",e->kind,e->fatal);failures++;
}
static void selector_layout(const NkUiDrawList *draw,NkUiId row) {
    const NkUiDrawCmd *track=NULL;
    for(unsigned i=0;i<draw->ncmd;i++)if(draw->cmd[i].element_id==row+11&&draw->cmd[i].kind==NK_UI_DRAW_RECTANGLE)track=&draw->cmd[i];
    if(!track)return;
    for(unsigned i=0;i<draw->ncmd;i++) {
        const NkUiDrawCmd *c=&draw->cmd[i];
        if(c->element_id==row+6||c->element_id==row+9)
            assert(c->kind!=NK_UI_DRAW_RECTANGLE&&c->kind!=NK_UI_DRAW_BORDER);
        if(c->kind==NK_UI_DRAW_TEXT&&(c->element_id==row+8||c->element_id==nk_ui_child_id(row+8,1))) {
            assert(abs(c->bounds[0]+c->bounds[2]-track->bounds[0]-track->bounds[2])<=3);
            assert(c->bounds[0]>=track->bounds[0]+16&&c->bounds[2]<=track->bounds[2]-16);
        }
    }
}
static void draw(void) {
    NkUiScale scale=nk_ui_scale_for_viewport(&vp);
    model.logical_width=scale.logical_w;model.logical_height=scale.logical_h;
    nk_ui_set_viewport(ui,&vp);nk_ui_sdlr_set_scale(backend,scale.density);
    nk_ui_begin(ui,now+=.1);action=nk_overlay_frame(ui,&state,&model);list=nk_ui_end(ui);
    if(action.kind!=NK_OVERLAY_ACT_NONE)observed_action=action.kind;
    assert(list&&list->ncmd&&!failures);
    const NkUiDrawCmd *left=NULL,*right=NULL;
    for(unsigned i=0;i<list->ncmd;i++)if(list->cmd[i].kind==NK_UI_DRAW_RECTANGLE) {
        if(list->cmd[i].element_id==ID(9))left=&list->cmd[i];
        if(list->cmd[i].element_id==ID(2))right=&list->cmd[i];
    }
    int prompt=0;for(unsigned i=0;i<list->ncmd;i++)if(list->cmd[i].element_id==ID(7901))prompt=1;
    if(!prompt){
    assert(left&&right&&left->bounds[2]<right->bounds[0]);
    assert(left->bounds[0]<vp.pixel_w*.05f&&right->bounds[2]>vp.pixel_w*.95f);
    assert(left->bounds[1]==right->bounds[1]&&left->bounds[3]==right->bounds[3]);
    }
    for(int n=0;n<LOA_SETTINGS_COUNT;n++)selector_layout(list,ID(1000+32*n));
    for(int n=0;n<24;n++)selector_layout(list,ID(2000+32*n));
    selector_layout(list,ID(1600));selector_layout(list,ID(1700));selector_layout(list,ID(1740));
    selector_layout(list,ID(1800));selector_layout(list,ID(1832));
    SDL_SetRenderDrawColor(renderer,24,31,39,255);assert(SDL_RenderClear(renderer));
    assert(nk_ui_sdlr_render(backend,list));assert(SDL_RenderPresent(renderer));
    for(unsigned i=0;i<list->ncmd;i++) {
        const NkUiDrawCmd *c=&list->cmd[i];
        if(c->kind!=NK_UI_DRAW_TEXT)continue;
        const NkUiTextRun *run=c->custom;
        assert(!strstr(run->text,"Room service"));
        if(c->clip[2]>c->clip[0]&&c->clip[3]>c->clip[1]) {
            assert(c->clip[0]>=0&&c->clip[1]>=0&&c->clip[2]<=vp.pixel_w&&c->clip[3]<=vp.pixel_h);
            /* Vertically scrolled text may leave its clip, never the right side. */
            if(c->bounds[1]>=c->clip[1]&&c->bounds[3]<=c->clip[3])assert(c->bounds[2]<=c->clip[2]+2);
        }
    }
}
static void activate(NkUiId id) {
    observed_action=NK_OVERLAY_ACT_NONE;
    nk_ui_focus(ui,id);draw();
    NkUiEvent e={0};e.type=NK_UI_EV_ACTIVATE;e.down=true;nk_ui_push_event(ui,&e);draw();draw();
}
static void direction(NkUiId id,NkUiNavDir dir) {
    nk_ui_focus(ui,id);draw();
    NkUiEvent e={0};e.type=NK_UI_EV_NAV;e.dir=dir;e.down=true;nk_ui_push_event(ui,&e);draw();
}
static void click(NkUiId id) {
    const NkUiDrawCmd *found=NULL;
    for(unsigned i=0;i<list->ncmd;i++)if(list->cmd[i].element_id==id&&(list->cmd[i].kind==NK_UI_DRAW_RECTANGLE||list->cmd[i].kind==NK_UI_DRAW_TEXT))found=&list->cmd[i];
    assert(found);NkUiScale scale=nk_ui_scale_for_viewport(&vp);
    float x=(found->bounds[0]+found->bounds[2])*.5f/scale.density,y=(found->bounds[1]+found->bounds[3])*.5f/scale.density;
    NkUiEvent e={0};e.type=NK_UI_EV_POINTER;e.x=x;e.y=y;e.down=true;nk_ui_push_event(ui,&e);draw();
    e.down=false;nk_ui_push_event(ui,&e);draw();draw();
}
static void snapshot(const char *name) {
    char path[2048];snprintf(path,sizeof path,"%s/%s.bmp",output,name);assert(SDL_SaveBMP(surface,path));
}
static void paired_binding_layout(NkUiId id) {
    const NkUiDrawCmd *boxes[3]={0};NkUiId ids[3]={id,id+5,id+2};
    for(unsigned n=0;n<list->ncmd;n++)for(int i=0;i<3;i++)
        if(list->cmd[n].element_id==ids[i]&&list->cmd[n].kind==NK_UI_DRAW_RECTANGLE)boxes[i]=&list->cmd[n];
    assert(boxes[0]&&boxes[1]&&boxes[2]);
    assert(boxes[0]->bounds[1]==boxes[1]->bounds[1]&&boxes[1]->bounds[1]==boxes[2]->bounds[1]);
    assert(boxes[0]->bounds[2]<boxes[1]->bounds[0]&&boxes[1]->bounds[2]<boxes[2]->bounds[0]);
    assert(boxes[0]->bounds[2]-boxes[0]->bounds[0]==boxes[1]->bounds[2]-boxes[1]->bounds[0]);
    const NkUiDrawCmd *label=NULL,*help=NULL,*primary=NULL,*secondary=NULL;
    for(unsigned n=0;n<list->ncmd;n++)if(list->cmd[n].kind==NK_UI_DRAW_TEXT) {
        const NkUiDrawCmd *c=&list->cmd[n];
        if(c->element_id==id+1)label=c;
        if(c->element_id==id+6)help=c;
        if(c->element_id==nk_ui_child_id(id,1))primary=c;
        if(c->element_id==nk_ui_child_id(id+5,1))secondary=c;
    }
    assert(label&&help&&primary&&secondary);
    assert(help->bounds[1]>=label->bounds[3]&&help->bounds[2]<boxes[0]->bounds[0]);
    assert(help->rgba_pm!=label->rgba_pm&&secondary->rgba_pm!=primary->rgba_pm);
}
static void dots(NkUiId row,int count,int selected) {
    uint32_t colors[32]={0};int previous_x=-1;
    assert(count>1&&count<=32&&selected>=0&&selected<count);
    for(int n=0;n<count;n++) {
        NkUiId id=nk_ui_child_id(row+12,(uint32_t)n);int found=0;
        for(unsigned i=0;i<list->ncmd;i++) {
            const NkUiDrawCmd *c=&list->cmd[i];
            if(c->element_id!=id||c->kind!=NK_UI_DRAW_RECTANGLE)continue;
            assert(!found);found=1;colors[n]=c->rgba_pm;
            assert(c->bounds[0]>previous_x);previous_x=c->bounds[0];
            assert(c->bounds[0]>=c->clip[0]&&c->bounds[2]<=c->clip[2]);
        }
        assert(found);
    }
    uint32_t inactive=colors[selected==0?1:0];
    for(int n=0;n<count;n++)assert(n==selected?colors[n]!=inactive:colors[n]==inactive);
    /* Indicators never become keyboard/controller navigation targets. */
    assert(nk_ui_focused(ui)!=nk_ui_child_id(row+12,(uint32_t)selected));
}
static int request(const char *file,const char *key,int index) {
    char path[2048],text[4096],error[100];snprintf(path,sizeof path,"%s/%s-request.json",work,file);
    FILE *f=fopen(path,"rb");assert(f);size_t n=fread(text,1,sizeof text-1,f);text[n]=0;fclose(f);
    NkJsonNode *j=nk_json_parse(text,n,error,sizeof error);assert(j);int64_t value=0;
    const NkJsonNode *node=nk_json_obj_get(j,key);
    if(index>=0)node=nk_json_array_get(node,index);
    if(!strcmp(key,"restart")){bool b;assert(nk_json_get_bool(node,&b));value=b;}
    else assert(nk_json_get_int64(node,&value));
    nk_json_free(j);return (int)value;
}
static void write_ack(const char *file,int ok) {
    int seq=request(file,"sequence",-1);char path[2048];snprintf(path,sizeof path,"%s/%s-ack.json",work,file);
    FILE *f=fopen(path,"wb");assert(f);fprintf(f,"{\"sequence\": %d, \"ok\": %s}\n",seq,ok?"true":"false");fclose(f);
}
static void ack(const char *file,int ok) {write_ack(file,ok);draw();draw();}
static void host_draw(NkOverlayHost *host) {
    SDL_SetRenderDrawColor(renderer,24,31,39,255);assert(SDL_RenderClear(renderer));
    uint64_t start=SDL_GetTicksNS();assert(nk_overlay_host_draw(host,renderer,1,1,&model,&action));
    host_ns=SDL_GetTicksNS()-start;start=SDL_GetTicksNS();assert(SDL_RenderPresent(renderer));present_ns=SDL_GetTicksNS()-start;
}
static void benchmark(NkOverlayHost *host,const char *name) {
    size_t bytes=(size_t)surface->pitch*surface->h;
    unsigned char *reference=malloc(bytes);assert(reference);
    _putenv_s("LOA_UI_FAST_RENDER","0");host_draw(host);memcpy(reference,surface->pixels,bytes);
    _putenv_s("LOA_UI_FAST_RENDER","1");host_draw(host);
    unsigned changed=0,max_diff=0;const unsigned char *actual=surface->pixels;
    for(size_t i=0;i<bytes;i++) {
        unsigned diff=(unsigned)abs((int)reference[i]-(int)actual[i]);
        if(diff){changed++;if(diff>max_diff)max_diff=diff;}
    }
    free(reference);printf("MENU_PIXELS %s changed_bytes=%u max_channel_delta=%u\n",name,changed,max_diff);assert(max_diff<=1);
    for(int mode=0;mode<2;mode++) {
        _putenv_s("LOA_UI_FAST_RENDER",mode?"1":"0");uint64_t total=0,high=0,backend_total=0,present_total=0,layout_total=0;
        for(int n=0;n<12;n++) {
            uint64_t start=SDL_GetTicksNS();host_draw(host);uint64_t elapsed=SDL_GetTicksNS()-start;
            total+=elapsed;if(elapsed>high)high=elapsed;
            backend_total+=backend_ns;present_total+=present_ns;layout_total+=host_ns-backend_ns;
        }
        printf("MENU_BENCH %s path=%s mean_ms=%.3f max_ms=%.3f\n",name,mode?"fast":"original",total/12000000.0,high/1000000.0);
        printf("MENU_PHASES %s path=%s layout_ms=%.3f backend_ms=%.3f present_ms=%.3f\n",name,mode?"fast":"original",layout_total/12000000.0,backend_total/12000000.0,present_total/12000000.0);
    }
}
static void host_click(NkOverlayHost *host,NkUiId id) {
    int bounds[4],found=0;
    for(unsigned i=0;i<last_frame_list->ncmd;i++) {
        const NkUiDrawCmd *c=&last_frame_list->cmd[i];
        if(c->element_id==id&&(c->kind==NK_UI_DRAW_RECTANGLE||c->kind==NK_UI_DRAW_TEXT)){memcpy(bounds,c->bounds,sizeof bounds);found=1;break;}
    }
    assert(found);
    /* SDL coordinates are window points: one point per pixel in this 1x OS-DPI
     * fixture, independently of the menu's automatic resolution scale. */
    SDL_Event e={0};e.type=SDL_EVENT_MOUSE_BUTTON_DOWN;e.button.button=SDL_BUTTON_LEFT;e.button.down=true;
    e.button.x=(bounds[0]+bounds[2])*.5f;e.button.y=(bounds[1]+bounds[3])*.5f;
    nk_overlay_host_event(host,&e);host_draw(host);
    e.type=SDL_EVENT_MOUSE_BUTTON_UP;e.button.down=false;nk_overlay_host_event(host,&e);host_draw(host);host_draw(host);
}
static void resize(int w,int h,float dpi) {
    nk_ui_sdlr_destroy(backend);if(renderer)SDL_DestroyRenderer(renderer);if(surface)SDL_DestroySurface(surface);
    surface=SDL_CreateSurface(w,h,SDL_PIXELFORMAT_RGBA32);assert(surface);renderer=SDL_CreateSoftwareRenderer(surface);assert(renderer);
    extern const NkUiTextBackend *test_text;
    backend=nk_ui_sdlr_create(renderer,test_text);assert(backend);
    memset(&vp,0,sizeof vp);vp.pixel_w=w;vp.pixel_h=h;vp.display_scale=dpi;vp.min_logical_w=760;vp.min_logical_h=520;
    draw();draw();
}
const NkUiTextBackend *test_text;
int __wrap_main(int argc,char **argv) {
    setvbuf(stdout,NULL,_IONBF,0);
    assert(argc==3);work=argv[1];output=argv[2];
    assert(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO));
    char error[256];NkOverlayFonts *fonts=nk_overlay_fonts_create(getenv("SR_UI_ROOT"),error,sizeof error);
    if(!fonts){fprintf(stderr,"fonts: %s\n",error);return 1;}test_text=nk_overlay_fonts_text(fonts);
    NkUiConfig config={0};config.host=NK_UI_HOST_OVERLAY;config.text=test_text;config.report_error=layout_error;
    ui=nk_ui_create(&config);assert(ui);NkUiPrefs prefs={0};prefs.reduce_motion=true;nk_ui_set_prefs(ui,&prefs);
    nk_overlay_open(&state,NK_OVERLAY_OPEN_USER);model.fullscreen=1;model.pacing=1;model.pad_connected=true;
    resize(1280,800,1);snapshot("overview");
    dots(ID(1000+2*32),2,0);dots(ID(1600),4,3);
    static const char *names[]={"overview","graphics","display","audio","controller","mouse-keyboard","steam-networking","language","help","quit"};
    for(int p=1;p<10;p++){activate(ID(100+p));snapshot(names[p]);}
    activate(ID(101));
    activate(ID(1000+15*32+9));assert(request("settings","codes",15)==1);ack("settings",1);
    activate(ID(1000+15*32+6));assert(request("settings","codes",15)==0);ack("settings",1);
    activate(ID(1000+16*32+9));assert(request("settings","codes",16)==1);ack("settings",1);
    activate(ID(1000+16*32+6));assert(request("settings","codes",16)==0);ack("settings",1);
    /* Resolution starts at 2x; centre activation does not change it. */
    activate(ID(1000+32+9));assert(request("settings","codes",1)==2);
    assert(nk_ui_focused(ui)==ID(1000+32+7)); /* Focus survives saving and disabled arrows. */
    ack("settings",1);assert(nk_ui_focused(ui)==ID(1000+32+7));
    dots(ID(1000+32),8,2);
    int seq=request("settings","sequence",-1);
    activate(ID(1000+32+7));assert(request("settings","sequence",-1)==seq);
    click(ID(1000+32+6));assert(request("settings","codes",1)==1);ack("settings",1);
    direction(ID(1000+32+7),NK_UI_DIR_LEFT);assert(request("settings","codes",1)==0);ack("settings",1);
    assert(nk_ui_focused(ui)==ID(1000+32+7));dots(ID(1000+32),8,0);
    direction(ID(1000+32+7),NK_UI_DIR_LEFT);assert(request("settings","codes",1)==0);
    direction(ID(1000+32+7),NK_UI_DIR_RIGHT);assert(request("settings","codes",1)==1);ack("settings",1);
    for(int n=2;n<=7;n++) {
        direction(ID(1000+32+7),NK_UI_DIR_RIGHT);assert(request("settings","codes",1)==n);
        assert(nk_ui_focused(ui)==ID(1000+32+7));ack("settings",1);dots(ID(1000+32),8,n);
    }
    seq=request("settings","sequence",-1);direction(ID(1000+32+7),NK_UI_DIR_RIGHT);
    assert(request("settings","sequence",-1)==seq);assert(nk_ui_focused(ui)==ID(1000+32+7));
    direction(ID(1000+32+7),NK_UI_DIR_LEFT);ack("settings",1);
    direction(ID(1000+32+7),NK_UI_DIR_LEFT);ack("settings",1);
    /* Restart needs a separate confirmation. A changing setting must cancel it. */
    activate(ID(1000+32+9));ack("settings",1);activate(ID(64));
    assert(request("settings","restart",-1)==0);
    activate(ID(65));
    /* Every live audio change reaches the process's real SDL logical device. */
    SDL_AudioSpec spec={SDL_AUDIO_S16,2,44100};
    SDL_AudioDeviceID dev=SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,&spec);assert(dev);
    assert(fabsf(SDL_GetAudioDeviceGain(dev)-1)<.001f);
    activate(ID(103));activate(ID(1700+6));assert(request("audio","volume",-1)==95);
    assert(nk_ui_focused(ui)==ID(1700+7));dots(ID(1700),21,19);
    assert(fabsf(SDL_GetAudioDeviceGain(dev)-.95f)<.001f);ack("audio",1);
    activate(ID(1740+9));assert(SDL_GetAudioDeviceGain(dev)==0);ack("audio",1);
    assert(nk_ui_focused(ui)==ID(1740+7));dots(ID(1740),2,1);
    activate(ID(1740+6));assert(fabsf(SDL_GetAudioDeviceGain(dev)-.95f)<.001f);ack("audio",1);
    activate(ID(1700+6));ack("audio",0);assert(fabsf(SDL_GetAudioDeviceGain(dev)-.95f)<.001f);
    assert(nk_ui_focused(ui)==ID(1700+7));dots(ID(1700),21,19);
    SDL_CloseAudioDevice(dev);
    activate(ID(104));snapshot("controls-1280");
    activate(ID(1800+9));assert(nk_ui_focused(ui)==ID(1800+7));ack("controller",1);
    assert(nk_ui_focused(ui)==ID(1800+7));dots(ID(1800),2,1);

    activate(ID(2000));snapshot("controller-bind-prompt");
    SDL_Event cancel={0};cancel.type=SDL_EVENT_KEY_DOWN;cancel.key.key=SDLK_ESCAPE;assert(loa_bind_event(&cancel));draw();draw();assert(nk_ui_focused(ui)==ID(2000));
    paired_binding_layout(ID(2000));
    activate(ID(2005));assert(loa_bind_event(&cancel));draw();draw();assert(nk_ui_focused(ui)==ID(2005));
    /* One Clear request resets both populated shoulder slots; failed saves roll both back. */
    activate(ID(2000+12*32+2));assert(request("controller","codes",12)==0&&request("controller","codes",13)==0);ack("controller",0);
    activate(ID(2000+12*32+2));assert(request("controller","codes",12)==0&&request("controller","codes",13)==0);ack("controller",1);
    activate(ID(105));snapshot("mouse-keyboard");activate(ID(6200));snapshot("keyboard-bind-prompt");assert(loa_bind_event(&cancel));draw();draw();assert(nk_ui_focused(ui)==ID(6200));
    paired_binding_layout(ID(6200));
    activate(ID(6205));assert(loa_bind_event(&cancel));draw();draw();assert(nk_ui_focused(ui)==ID(6205));
    activate(ID(6200+14*32+2));assert(request("keyboard","codes",14)==0&&request("keyboard","codes",15)==0);ack("keyboard",0);
    activate(ID(6200+14*32+2));assert(request("keyboard","codes",14)==0&&request("keyboard","codes",15)==0);ack("keyboard",1);
    activate(ID(104));resize(960,544,1);snapshot("controls-960");activate(ID(101));snapshot("graphics-960");
    resize(1920,1080,1.5f);snapshot("graphics-dpi150");
    resize(480,272,1);snapshot("graphics-small");
    activate(ID(109));model.saving=true;draw();activate(ID(55));assert(observed_action!=NK_OVERLAY_ACT_QUIT);
    model.saving=false;activate(ID(56));assert(observed_action==NK_OVERLAY_ACT_RESUME);
    /* Saving alone must not claim a rejected live update succeeded. */
    resize(1280,800,1);activate(ID(102));live_test_mode=1;
    activate(ID(1000+5*32+6));assert(live_test_calls==0);ack("settings",1);
    assert(live_test_calls==1);
    int badge_found=0;
    for(unsigned i=0;i<list->ncmd;i++)if(list->cmd[i].element_id==ID(1000+5*32+4)) {
        assert(list->cmd[i].rgba_pm==nk_ui_theme(ui)->muted);badge_found=1;
    }
    assert(badge_found); /* Failed live update has a pending-restart badge. */
    live_test_mode=2;activate(ID(1000+5*32+9));ack("settings",1); /* Back to active value clears failure. */
    activate(ID(1000+5*32+6));ack("settings",1);assert(live_test_calls==2);
    for(unsigned i=0;i<list->ncmd;i++)if(list->cmd[i].element_id==ID(1000+5*32+4))
        assert(list->cmd[i].rgba_pm==nk_ui_theme(ui)->accent_dark);
    live_test_mode=0;
    /* Exercise the opaque production host too: viewport fit and SDL event mapping
     * must agree, not only the direct widget fixture above. */
    resize(1280,800,1);
    NkOverlayHost *host=nk_overlay_host_create(getenv("SR_UI_ROOT"),error,sizeof error);assert(host);
    nk_overlay_host_open(host,NK_OVERLAY_OPEN_USER);
    for(int i=0;i<3;i++)host_draw(host);
    SDL_Event ev={0};ev.type=SDL_EVENT_MOUSE_MOTION;ev.motion.x=165;ev.motion.y=148;nk_overlay_host_event(host,&ev);
    ev.type=SDL_EVENT_MOUSE_BUTTON_DOWN;ev.button.button=SDL_BUTTON_LEFT;ev.button.x=165;ev.button.y=148;ev.button.down=true;nk_overlay_host_event(host,&ev);
    host_draw(host);
    ev.type=SDL_EVENT_MOUSE_BUTTON_UP;ev.button.down=false;nk_overlay_host_event(host,&ev);
    for(int i=0;i<3;i++)host_draw(host);
    SDL_RenderPresent(renderer);snapshot("production-host-graphics");
    nk_overlay_host_unbind(host);
    resize(480,272,1);
    for(int i=0;i<3;i++)host_draw(host);
    assert(model.logical_width>=759&&model.logical_height>=519);
    SDL_RenderPresent(renderer);snapshot("production-host-small");
    nk_overlay_host_unbind(host);resize(2560,1440,1);
    for(int i=0;i<3;i++)host_draw(host);
    assert(fabsf(model.logical_width-1600)<1&&fabsf(model.logical_height-900)<1);
    SDL_RenderPresent(renderer);snapshot("production-host-1440p");
    benchmark(host,"1440p-graphics");
    host_click(host,ID(103));host_click(host,ID(1700+6));
    assert(request("audio","volume",-1)==90);
    assert(nk_ui_focused(last_frame_ui)==ID(1700+7));
    write_ack("audio",1);host_draw(host);host_draw(host);
    assert(nk_ui_focused(last_frame_ui)==ID(1700+7));snapshot("production-host-focus-1440p");
    nk_overlay_host_unbind(host);resize(3840,2160,1);
    for(int i=0;i<3;i++)host_draw(host);
    assert(fabsf(model.logical_width-1600)<1&&fabsf(model.logical_height-900)<1);
    SDL_RenderPresent(renderer);snapshot("production-host-4k");
    assert(nk_ui_focused(last_frame_ui)==ID(1700+7)); /* Retained across resize too. */
    benchmark(host,"4k-audio");
    host_click(host,ID(1700+9));assert(request("audio","volume",-1)==95);
    assert(nk_ui_focused(last_frame_ui)==ID(1700+7));write_ack("audio",1);host_draw(host);
    assert(nk_ui_focused(last_frame_ui)==ID(1700+7));
    host_click(host,ID(104));benchmark(host,"4k-controls");snapshot("production-host-controls-4k");
    nk_overlay_host_destroy(host);
    puts("PASS: all menu pages, stable focus through save/boundaries, ordered dots for 2/4/21 choices, mouse arrows, directional input, restart confirmation, device volume and 1440p/4K host scaling");
    nk_ui_sdlr_destroy(backend);SDL_DestroyRenderer(renderer);SDL_DestroySurface(surface);nk_ui_destroy(ui);nk_overlay_fonts_destroy(fonts);SDL_Quit();return 0;
}

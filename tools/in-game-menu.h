/* SPDX-License-Identifier: GPL-3.0-or-later
 * Title-owned F1 shell. The pinned host still owns input, pause and rendering. */
#ifndef LOA_IN_GAME_MENU_H
#define LOA_IN_GAME_MENU_H
enum { MENU_OVERVIEW, MENU_GRAPHICS, MENU_DISPLAY, MENU_AUDIO, MENU_CONTROLS,
       MENU_KEYBOARD, MENU_NETWORK, MENU_LANGUAGE, MENU_HELP, MENU_QUIT, MENU_PAGES };
#define MENU_ID(n) NK_OVERLAY_ID(0x020000u+(n))
static const char *menu_pages[MENU_PAGES]={"Overview","Graphics","Display","Audio","Controller","Mouse/Keyboard","Networking","Language","Help","Quit game"};
static const char *setting_help[COUNT]={
 "Select the text and game version for your next launch.",
 "Render the 3D scene at a higher resolution.",
 "Switch between a window and desktop fullscreen.",
 "Resize the game window. Fullscreen keeps your selected size for later.",
 "Choose how the image fits inside the window.",
 "Synchronise presentation with your monitor.",
 "Show frame rate and performance while playing.",
 "Upscale the final image with FSR 1.",
 "Keep angled surfaces clearer at a distance.",
 "Use mipmaps to reduce distant texture shimmer.",
 "Keep smoother colour gradients where supported.",
 "Render extra detail before reducing the image.",
 "Smooth original 3D textures. Higher levels cost more memory.",
 "Use the selected generated HD or custom pack for environments and models. Original UI is preserved.",
 "Movies keep their original timing. In co-op, choose the same rate on every PC before readying.",
 "Blend between automatic 3D mip levels. Original PSP keeps the game's filtering. UI and fixed mip levels are preserved.",
 "Custom uses private/custom-textures/textures.ini and PNGs. Unmapped textures use original artwork. Restart to switch packs."};
static int menu_page, menu_dirty, reset_controls;
static int audio_pending, audio_saved=-1, audio_previous=100;
static unsigned audio_sequence;
static ULONGLONG audio_deadline;
static char audio_notice[180]="Output volume applies immediately to gameplay and movies.";
/* Resolution-aware scale, with the OS scale as a floor. Drawing, logical size
 * and pointer coordinates all use this same viewport. */
static int menu_host_drawing;
static NkUiViewport menu_viewport(const NkUiViewport *vp) {
    NkUiViewport copy=*vp;
    if(menu_host_drawing) {
        float fit_w=copy.pixel_w/1600.0f,fit_h=copy.pixel_h/900.0f;
        float readable=fit_w<fit_h?fit_w:fit_h;
        if(readable>copy.display_scale)copy.display_scale=readable;
        copy.min_logical_w=760;copy.min_logical_h=520;
    }
    return copy;
}
NkUiScale __real_nk_ui_scale_for_viewport(const NkUiViewport *);
NkUiScale __wrap_nk_ui_scale_for_viewport(const NkUiViewport *vp) {
    if(!vp)return __real_nk_ui_scale_for_viewport(vp);
    NkUiViewport copy=menu_viewport(vp);return __real_nk_ui_scale_for_viewport(&copy);
}
void __real_nk_ui_set_viewport(NkUi *,const NkUiViewport *);
void __wrap_nk_ui_set_viewport(NkUi *ui,const NkUiViewport *vp) {
    if(!vp){__real_nk_ui_set_viewport(ui,vp);return;}
    NkUiViewport copy=menu_viewport(vp);__real_nk_ui_set_viewport(ui,&copy);
}
bool __real_nk_overlay_host_draw(NkOverlayHost *,struct SDL_Renderer *,float,float,NkOverlayModel *,NkOverlayAction *);
bool __wrap_nk_overlay_host_draw(NkOverlayHost *host,struct SDL_Renderer *renderer,float scale,float pixels,NkOverlayModel *model,NkOverlayAction *action) {
    int before=menu_host_drawing;menu_host_drawing=1;
    bool ok=__real_nk_overlay_host_draw(host,renderer,scale,pixels,model,action);
    menu_host_drawing=before;return ok;
}
const NkUiDrawList *__real_loa_overlay_host_frame(NkOverlayHost *,int,int,float,float,NkOverlayModel *,NkOverlayAction *,float *);
const NkUiDrawList *__wrap_loa_overlay_host_frame(NkOverlayHost *host,int w,int h,float scale,float points,NkOverlayModel *model,NkOverlayAction *action,float *density) {
    int before=menu_host_drawing;menu_host_drawing=1;
    const NkUiDrawList *list=__real_loa_overlay_host_frame(host,w,h,scale,points,model,action,density);
    menu_host_drawing=before;return list;
}

static int menu_due(void) {
    if(menu_dirty){menu_dirty--;return 1;}
    return audio_pending;
}
static void menu_words(NkUi *ui,NkUiId id,const char *words,int size,uint32_t color) {
    NkUiTextStyle t=nk_ui_type(NK_UI_TYPE_BODY,color);t.size_px=size;t.line_height=size+5;t.wrap=true;
    nk_ui_text(ui,id,words,&t);
}
/* Fixed-height buttons preserve mixed-case labels. Selection and focus are separate. */
static int menu_button_tinted(NkUi *ui,NkUiId id,const char *text,float width,int primary,int disabled,int arrows,uint32_t text_color) {
    const NkUiTheme *theme=nk_ui_theme(ui);
    unsigned flags=(disabled?NK_UI_BUTTON_DISABLED:0)|(arrows?NK_UI_BUTTON_OWNS_HORIZONTAL:0);
    nk_ui_register_button(ui,id,flags);
    float height=id>=MENU_ID(100)&&id<MENU_ID(100+MENU_PAGES)?32:36;
    NkUiLayout l=nk_overlay_layout(NK_UI_LAYOUT_ROW,width?nk_overlay_fixed(width):nk_overlay_grow(),nk_overlay_fixed(height),0);
    l.align_x=NK_UI_ALIGN_CENTER;l.align_y=NK_UI_ALIGN_CENTER;l.padding_left=l.padding_right=8;
    NkUiStyle s={0};s.corner_radius=5;s.border_width=1;
    s.fill_rgba=primary?theme->accent_dark:nk_ui_pressed(ui,id)?theme->pressed:
        nk_ui_hovered(ui,id)||nk_ui_button_focused(ui,id)?theme->surface_high:theme->surface_raised;
    s.border_rgba=primary?theme->accent_dark:theme->line_strong;
    if(!nk_ui_begin_container(ui,id,&l,&s))return 0;
    if(nk_ui_button_focused(ui,id))nk_ui_focus_ring(ui,id,5);
    NkUiTextStyle t=nk_ui_type(NK_UI_TYPE_BODY_S,disabled?theme->dim:text_color?text_color:primary?theme->ink:theme->paper);
    t.font=NK_UI_FONT_BODY_MEDIUM;t.size_px=13;t.line_height=17;t.wrap=false;
    nk_ui_text(ui,nk_ui_child_id(id,1),text,&t);
    nk_ui_end_container(ui);
    return !disabled&&nk_ui_take_activation(ui,id);
}
static int menu_button(NkUi *ui,NkUiId id,const char *text,float width,int primary,int disabled,int arrows) {
    return menu_button_tinted(ui,id,text,width,primary,disabled,arrows,0);
}
static int menu_action(NkUi *ui,NkUiId id,const char *label,uint32_t flags) {
    return menu_button(ui,id,label,0,!!(flags&NK_UI_BUTTON_PRIMARY),!!(flags&NK_UI_BUTTON_DISABLED),0);
}
static int menu_arrow(NkUi *ui,NkUiId id,const char *label,int disabled) {
    nk_ui_register_button(ui,id,NK_UI_BUTTON_OWNS_HORIZONTAL|(disabled?NK_UI_BUTTON_DISABLED:0));
    NkUiLayout box=nk_overlay_layout(NK_UI_LAYOUT_ROW,nk_overlay_fixed(32),nk_overlay_fixed(46),0);
    box.align_x=NK_UI_ALIGN_CENTER;box.align_y=NK_UI_ALIGN_CENTER;
    if(!nk_ui_begin_container(ui,id,&box,NULL))return 0;
    const NkUiTheme *theme=nk_ui_theme(ui);
    NkUiTextStyle t=nk_ui_type(NK_UI_TYPE_BODY,disabled?theme->dim:nk_ui_hovered(ui,id)?theme->accent_dark:theme->paper);
    t.size_px=18;t.line_height=22;t.wrap=false;nk_ui_text(ui,id,label,&t);
    nk_ui_end_container(ui);return !disabled&&nk_ui_take_activation(ui,id);
}
static void menu_value_text(NkUi *ui,NkUiId id,const char *text,float width,uint32_t color) {
    NkUiTextStyle t=nk_ui_type(NK_UI_TYPE_BODY,color);t.size_px=13;t.line_height=18;t.wrap=false;
    const char *clamped=nk_ui_text_clamp(ui,text,&t,width,2);
    char first[256];size_t cut=0;
    if(nk_ui_text_width(ui,clamped,&t)>width) {
        for(size_t i=0;clamped[i]&&i<sizeof(first)-1;i++)if(clamped[i]==' ') {
            memcpy(first,clamped,i);first[i]=0;
            if(nk_ui_text_width(ui,first,&t)<=width)cut=i;else break;
        }
    }
    if(cut) {
        memcpy(first,clamped,cut);first[cut]=0;nk_ui_text(ui,id,first,&t);
        nk_ui_text(ui,nk_ui_child_id(id,1),clamped+cut+1,&t);
    } else nk_ui_text(ui,id,clamped,&t);
}
/* Previous / value / next. Clicking the value focuses it; it never cycles.
 * Horizontal keys on any of the three controls change exactly one step. */
static int menu_choice(NkUi *ui,NkUiId id,const char *label,const char *help,
                       const char *const *options,int count,int chosen,const char *badge,int disabled,float room) {
    const NkUiTheme *theme=nk_ui_theme(ui);
    int next=chosen;float control_w=room<630?220:270;
    NkUiLayout row=nk_overlay_layout(NK_UI_LAYOUT_ROW,nk_overlay_grow(),nk_overlay_fit(),16);
    row.padding_top=row.padding_bottom=10;row.align_y=NK_UI_ALIGN_CENTER;
    if(!nk_ui_begin_container(ui,id,&row,NULL))return chosen;
    NkUiLayout words=nk_overlay_layout(NK_UI_LAYOUT_COLUMN,nk_overlay_grow(),nk_overlay_fit(),3);
    if(nk_ui_begin_container(ui,id+1,&words,NULL)) {
        menu_words(ui,id+2,label,14,theme->paper);
        if(help&&*help)menu_words(ui,id+3,help,12,theme->muted);
        if(badge&&*badge)menu_words(ui,id+4,badge,11,!strcmp(badge,"Applies immediately")?theme->accent_dark:theme->muted);
        nk_ui_end_container(ui);
    }
    NkUiLayout controls=nk_overlay_layout(NK_UI_LAYOUT_COLUMN,nk_overlay_fixed(control_w),nk_overlay_fit(),5);
    if(nk_ui_begin_container(ui,id+5,&controls,NULL)) {
        NkUiLayout track=nk_overlay_layout(NK_UI_LAYOUT_ROW,nk_overlay_grow(),nk_overlay_fit(),0);
        track.align_y=NK_UI_ALIGN_CENTER;
        int focused=nk_ui_button_focused(ui,id+6)||nk_ui_button_focused(ui,id+7)||nk_ui_button_focused(ui,id+9);
        NkUiStyle track_style={0};track_style.fill_rgba=theme->surface;
        track_style.border_rgba=focused?theme->accent_dark:theme->line_strong;track_style.border_width=1;track_style.corner_radius=6;
        if(nk_ui_begin_container(ui,id+11,&track,&track_style)) {
        if(focused)nk_ui_focus_ring(ui,id+11,6);
        if(menu_arrow(ui,id+6,"<",disabled||chosen==0))next--;
        /* Fit the complete value in the selector: a long choice may use two lines. */
        NkUiLayout value=nk_overlay_layout(NK_UI_LAYOUT_COLUMN,nk_overlay_grow(),nk_overlay_fixed(46),0);
        value.align_x=NK_UI_ALIGN_CENTER;value.align_y=NK_UI_ALIGN_CENTER;
        value.padding_left=value.padding_right=5;
        /* Remain focusable during the asynchronous save. Disabling every part
         * of the focused selector made the host fall back to Resume game. */
        nk_ui_register_button(ui,id+7,NK_UI_BUTTON_OWNS_HORIZONTAL);
        if(nk_ui_begin_container(ui,id+7,&value,NULL)) {
            menu_value_text(ui,id+8,options[chosen],control_w-76,disabled?theme->dim:theme->paper);
            (void)nk_ui_take_activation(ui,id+7);
            nk_ui_end_container(ui);
        }
        if(menu_arrow(ui,id+9,">",disabled||chosen==count-1))next++;
        nk_ui_end_container(ui);
        }
        /* Read-only carousel indicators: one dot per option, in value order.
         * They never add navigation stops or change settings when clicked. */
        NkUiLayout dots=nk_overlay_layout(NK_UI_LAYOUT_ROW,nk_overlay_grow(),nk_overlay_fixed(8),4);
        dots.align_x=NK_UI_ALIGN_CENTER;dots.align_y=NK_UI_ALIGN_CENTER;
        if(nk_ui_begin_container(ui,id+12,&dots,NULL)) {
            for(int i=0;i<count;i++) {
                NkUiLayout dot=nk_overlay_layout(NK_UI_LAYOUT_ROW,nk_overlay_fixed(6),nk_overlay_fixed(6),0);
                NkUiStyle dot_style={0};dot_style.corner_radius=3;
                dot_style.fill_rgba=i==chosen?theme->accent_dark:theme->dim;
                if(nk_ui_begin_container(ui,nk_ui_child_id(id+12,(uint32_t)i),&dot,&dot_style))nk_ui_end_container(ui);
            }
            nk_ui_end_container(ui);
        }
        nk_ui_end_container(ui);
    }
    if(!disabled&&(nk_ui_button_focused(ui,id+6)||nk_ui_button_focused(ui,id+7)||nk_ui_button_focused(ui,id+9))) {
        NkUiNavDir dir=NK_UI_DIR_NONE;
        if(nk_ui_take_event(ui,NK_UI_EV_NAV,&dir)) {
            if(dir==NK_UI_DIR_LEFT)next--;
            if(dir==NK_UI_DIR_RIGHT)next++;
        }
    }
    nk_ui_end_container(ui);
    nk_ui_divider(ui,id+10,true);
    next=next<0?0:next>=count?count-1:next;
    if(next!=chosen) {
        nk_ui_focus(ui,id+7);
        menu_dirty=2;
    }
    return next;
}
static void menu_setting(NkUi *ui,int index,const NkOverlayModel *model,float room,NkOverlayAction *action) {
    int live=setting_live(index);
    const char *badge=live?(live_failed[index]?"Live change failed - restart pending":index==3&&choices[2]?"Applies when leaving fullscreen":"Applies immediately"):
        choices[index]!=initial[index]?"Restart pending":
        index==0?"Restart required - game text is loaded into memory":
        index==1?"Restart required - rebuilds GPU render targets":
        index==10||index==11?"Restart required - rebuilds colour/depth targets":
        index==13?"Restart required - prepare and verify the texture pack":
        index==16?"Restart required - open the selected texture pack":
        index==14?"Restart required - gameplay and online timing":"Restart required on this renderer";
    int next=menu_choice(ui,MENU_ID(1000+index*32),labels[index],setting_help[index],values[index],lengths[index],choices[index],badge,pending||!folder[0]||(index==2&&model->fullscreen<=0),room);
    if(next!=choices[index]) {
        choices[index]=next;*action=changed(index,model);submit(0);menu_dirty=2;
        fprintf(stderr,"LOA_SETTINGS: changed index=%d choice=%d live=%d\n",index,next,live);
    }
}
static int menu_preset_current(void) {
    const int indices[]={1,4,7,8,9,10,11,12,15};
    for(int p=0;p<3;p++) {
        int temp[COUNT];memcpy(temp,choices,sizeof temp);loa_settings_preset(temp,p);int same=1;
        for(unsigned n=0;n<sizeof indices/sizeof *indices;n++)if(temp[indices[n]]!=choices[indices[n]])same=0;
        if(same)return p;
    }
    return 3;
}
static void menu_presets(NkUi *ui,float room) {
    static const char *names[]={"Original PSP","Balanced","High Quality","Custom"};
    int current=menu_preset_current();
    int next=menu_choice(ui,MENU_ID(1600),"Graphics preset","Preserves language, display, HD opt-in and frame-rate choices.",names,4,current,setting_live(1)&&setting_live(10)&&setting_live(11)?"Applies immediately":"Live options apply now; other changes need a restart",pending||!folder[0],room);
    if(next!=current&&next<3) {
        int old[COUNT];memcpy(old,choices,sizeof old);loa_settings_preset(choices,next);
        const int keep[]={0,2,3,5,6,13,14,16};
        for(unsigned n=0;n<sizeof keep/sizeof *keep;n++)choices[keep[n]]=old[keep[n]];
        if(!loa_live_capabilities||!loa_live_capabilities())live_apply=3;
        submit(0);
    }
}
static void menu_audio_poll(void) {
    if(audio_saved<0)audio_saved=loa_host_volume();
    if(!audio_pending)return;
    wchar_t target[32768];path(target,L"audio-ack.json");
    HANDLE file=CreateFileW(target,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file!=INVALID_HANDLE_VALUE) {
        char text[160]={0},error[80];DWORD got=0;ReadFile(file,text,sizeof text-1,&got,NULL);CloseHandle(file);
        NkJsonNode *ack=nk_json_parse(text,got,error,sizeof error);int64_t seq=0;bool ok=false;
        nk_json_get_int64(nk_json_obj_get(ack,"sequence"),&seq);
        if(seq==audio_sequence) {
            audio_pending=0;nk_json_get_bool(nk_json_obj_get(ack,"ok"),&ok);
            if(ok){audio_saved=loa_host_volume();strcpy(audio_notice,"Volume saved and applied to gameplay and movies.");}
            else{loa_host_volume_set(audio_saved);strcpy(audio_notice,"Volume could not be saved. Previous volume restored.");}
        }
        nk_json_free(ack);
    }
    if(audio_pending&&GetTickCount64()>audio_deadline) {
        audio_pending=0;loa_host_volume_set(audio_saved);strcpy(audio_notice,"Volume save timed out. Previous volume restored.");
    }
}
static void menu_audio_set(int volume) {
    if(!loa_host_volume_set(volume)){strcpy(audio_notice,"Audio device rejected the volume change.");return;}
    char data[100];snprintf(data,sizeof data,"{\"sequence\":%u,\"volume\":%d}",++audio_sequence,volume);
    if(!write_message(L"audio-request.json",data)){loa_host_volume_set(audio_saved);strcpy(audio_notice,"Could not save volume. Previous volume restored.");return;}
    audio_pending=1;audio_deadline=GetTickCount64()+10000;strcpy(audio_notice,"Saving volume...");
}
static void menu_audio(NkUi *ui,float room) {
    char numbers[21][8];const char *options[21];
    for(int i=0;i<=20;i++){snprintf(numbers[i],8,"%d%%",i*5);options[i]=numbers[i];}
    int current=loa_host_volume(),step=(current+2)/5;
    int next=menu_choice(ui,MENU_ID(1700),"Master volume","Controls this game's output, including video cutscenes.",options,21,step,"Applies immediately",audio_pending||!folder[0],room);
    if(next!=step)menu_audio_set(next*5);
    static const char *mute[]={"Off","On"};
    next=menu_choice(ui,MENU_ID(1740),"Mute","Keep the game running silently.",mute,2,current==0,"Applies immediately",audio_pending||!folder[0],room);
    if(next!=(current==0)) {
        if(next){audio_previous=current;menu_audio_set(0);}else menu_audio_set(audio_previous?audio_previous:100);
    }
    menu_words(ui,MENU_ID(1780),"Music, effects and voice balances are still controlled by the game's own sound settings. Japanese voice audio is unchanged.",12,nk_ui_theme(ui)->muted);
    menu_words(ui,MENU_ID(1781),audio_notice,12,nk_ui_theme(ui)->accent_dark);
}
/* Shared action descriptions follow the PSP controls; physical bindings can change. */
static const char *menu_binding_help[16]={
    "Guard / evade; back in menus.",
    "Magic / special action; interact / confirm.",
    "Attack with your equipped weapon.",
    "Battle Art; hold to revive allies.",
    "Lock on / reset the camera.",
    "Open the item menu.",
    "Open the game's pause / options menu.",
    "Toggle the small / full map.",
    "Camera up / target selection; menu up.",
    "Camera down / target selection; menu down.",
    "Camera left / target selection; select items / menus.",
    "Camera right / target selection; select items / menus.",
    "Move your character forward.",
    "Move your character backward.",
    "Move your character left.",
    "Move your character right."
};
static int menu_binding(NkUi *ui,NkUiId id,const char *label,const char *help,const char *primary,const char *secondary,int disabled,float room,int *clear) {
    NkUiLayout row=nk_overlay_layout(NK_UI_LAYOUT_ROW,nk_overlay_grow(),nk_overlay_fit(),10);row.align_y=NK_UI_ALIGN_CENTER;row.padding_top=row.padding_bottom=6;
    int selected=0;*clear=0;
    if(nk_ui_begin_container(ui,id+3,&row,NULL)) {
        NkUiLayout words=nk_overlay_layout(NK_UI_LAYOUT_COLUMN,nk_overlay_grow(),nk_overlay_fit(),3);
        if(nk_ui_begin_container(ui,id+4,&words,NULL)){
            menu_words(ui,id+1,label,13,nk_ui_theme(ui)->paper);
            menu_words(ui,id+6,help,12,nk_ui_theme(ui)->muted);
            nk_ui_end_container(ui);
        }
        float box=room<630?110:160;
        if(menu_button_tinted(ui,id,primary?primary:"Primary",box,0,!folder[0],0,primary?0:nk_ui_theme(ui)->dim)&&!disabled)selected=1;
        if(menu_button_tinted(ui,id+5,secondary?secondary:"Secondary",box,0,!folder[0],0,secondary?0:nk_ui_theme(ui)->dim)&&!disabled)selected=2;
        *clear=menu_button(ui,id+2,"Clear",60,0,!folder[0],0)&&!disabled;
        if((bind_restore_focus==id||bind_restore_focus==id+5)&&!bind_kind){nk_ui_focus(ui,bind_restore_focus);bind_restore_focus=0;}
        nk_ui_end_container(ui);
    }
    return selected;
}
static void menu_controls(NkUi *ui,float room) {
    const char *const *options[2]={loa_camera_modes,loa_camera_speeds};
    for(int r=0;r<2;r++) {
        int i=LOA_BINDING_CODES+r;
        int next=menu_choice(ui,MENU_ID(1800+r*32),r?"Rotation speed":"Camera mode",r?"Adjust the free-camera rotation speed.":"Smooth mode applies only while not locked onto a target.",options[r],r?5:2,control_codes[i],"Applies immediately",control_pending||!folder[0],room);
        if(next!=control_codes[i]){control_codes[i]=next;control_submit();}
    }
    const NkUiTheme *theme=nk_ui_theme(ui);
    menu_words(ui,MENU_ID(1870),"Controller bindings",18,theme->paper);
    menu_words(ui,MENU_ID(1871),"Both slots stay active. Assigning an input already in use clears its previous slot. Host-menu navigation stays available.",12,theme->muted);
    for(int i=0;i<LOA_BINDING_CODES;i+=2) {
        NkUiId id=MENU_ID(2000+i*32);int clear=0;
        int selected=menu_binding(ui,id,loa_control_labels[i/2],menu_binding_help[i/2],control_codes[i]?loa_control_sources[control_codes[i]]:NULL,control_codes[i+1]?loa_control_sources[control_codes[i+1]]:NULL,control_pending||!folder[0],room,&clear);
        if(selected) {
            bind_kind=1;bind_slot=i+selected-1;bind_restore_focus=id+(selected==2?5:0);loa_bind_begin(1);menu_dirty=2;
        }
        if(clear&&(control_codes[i]||control_codes[i+1])) {control_codes[i]=control_codes[i+1]=0;control_submit();}
    }
    if(menu_button(ui,MENU_ID(2790),reset_controls?"Confirm reset bindings":"Restore default bindings",0,0,control_pending||!folder[0],0)) {
        if(reset_controls){memcpy(control_codes,loa_control_defaults,sizeof control_codes);control_submit();reset_controls=0;}
        else reset_controls=1;
    }
    if(reset_controls&&menu_button(ui,MENU_ID(2791),"Cancel reset",0,0,0,0))reset_controls=0;
    menu_words(ui,MENU_ID(2792),control_notice,12,theme->muted);
}
static void menu_keyboard(NkUi *ui,float room) {
    static const char *enabled[]={"Off","On"},*sensitivity[]={"0.5x","0.75x","1x","1.5x","2x"};
    for(int i=0;i<3;i++) {
        int next=menu_choice(ui,MENU_ID(6000+i*32),i==0?"Mouse camera":i==1?"Mouse sensitivity":"Invert mouse Y",
            i==0?"Smooth free camera; movement changes targets while locked on.":"",i==1?sensitivity:enabled,i==1?5:2,key_codes[32+i],"Applies immediately",key_pending||!folder[0],room);
        if(next!=key_codes[32+i]){key_codes[32+i]=next;key_submit();}
    }
    menu_words(ui,MENU_ID(6100),"Select a binding and press a key or mouse button. Side buttons are supported. Escape cancels. F1/Escape remain available for the menu.",12,nk_ui_theme(ui)->muted);
    for(int i=0;i<32;i+=2) {
        char primary[90],secondary[90];
        if(key_codes[i])nk_host_key_words(key_codes[i],primary,sizeof primary);else strcpy(primary,"Primary");
        if(key_codes[i+1])nk_host_key_words(key_codes[i+1],secondary,sizeof secondary);else strcpy(secondary,"Secondary");
        NkUiId id=MENU_ID(6200+i*32);
        int clear=0;
        int selected=menu_binding(ui,id,key_labels[i/2],menu_binding_help[i/2],key_codes[i]?primary:NULL,key_codes[i+1]?secondary:NULL,key_pending||!folder[0],room,&clear);
        if(selected){bind_kind=2;bind_slot=i+selected-1;bind_restore_focus=id+(selected==2?5:0);loa_bind_begin(2);menu_dirty=2;}
        if(clear&&(key_codes[i]||key_codes[i+1])){key_codes[i]=key_codes[i+1]=0;key_submit();}
    }
    if(menu_button(ui,MENU_ID(7300),"Restore keyboard/mouse defaults",0,0,key_pending||!folder[0],0)){memcpy(key_codes,key_defaults,sizeof key_codes);key_submit();}
    menu_words(ui,MENU_ID(7301),key_notice,12,nk_ui_theme(ui)->muted);
}
static void menu_bind_prompt(NkUi *ui,const NkOverlayModel *model) {
    const NkUiTheme *theme=nk_ui_theme(ui);
    NkUiLayout root=nk_overlay_layout(NK_UI_LAYOUT_COLUMN,nk_overlay_fixed(model->logical_width>0?model->logical_width:960),nk_overlay_fixed(model->logical_height>0?model->logical_height:600),12);
    root.align_x=root.align_y=NK_UI_ALIGN_CENTER;
    NkUiStyle scrim={0};scrim.fill_rgba=theme->scrim;
    if(nk_ui_begin_container(ui,MENU_ID(7900),&root,&scrim)) {
        NkUiLayout card=nk_overlay_layout(NK_UI_LAYOUT_COLUMN,nk_overlay_fixed(540),nk_overlay_fit(),14);card.padding_left=card.padding_right=24;card.padding_top=card.padding_bottom=28;
        NkUiStyle style={0};style.fill_rgba=theme->surface;style.border_rgba=theme->accent_dark;style.border_width=1;style.corner_radius=8;
        if(nk_ui_begin_container(ui,MENU_ID(7901),&card,&style)) {
            menu_words(ui,MENU_ID(7902),bind_kind==1?"Press a controller input":"Press a key or mouse button",22,theme->paper);
            char label[120];snprintf(label,sizeof label,"%s / %s",bind_kind==1?loa_control_labels[bind_slot/2]:key_labels[bind_slot/2],bind_slot%2?"Secondary":"Primary");
            menu_words(ui,MENU_ID(7903),label,15,theme->accent_dark);
            menu_words(ui,MENU_ID(7904),"Escape cancels. An input already used elsewhere will move to this action.",13,theme->muted);
            nk_ui_end_container(ui);
        }nk_ui_end_container(ui);
    }
}
static void menu_status_card(NkUi *ui,NkUiId id,const char *label,const char *value) {
    NkUiLayout l=nk_overlay_layout(NK_UI_LAYOUT_COLUMN,nk_overlay_grow(),nk_overlay_fit(),5);
    l.padding_left=l.padding_right=l.padding_top=l.padding_bottom=12;
    NkUiStyle s={0};s.fill_rgba=nk_ui_theme(ui)->surface_raised;s.border_rgba=nk_ui_theme(ui)->line;s.border_width=1;s.corner_radius=6;
    if(nk_ui_begin_container(ui,id,&l,&s)) {
        menu_words(ui,id+1,label,11,nk_ui_theme(ui)->muted);
        menu_words(ui,id+2,value,14,nk_ui_theme(ui)->paper);nk_ui_end_container(ui);
    }
}
static void menu_overview(NkUi *ui,const NkOverlayModel *model,float room,NkOverlayAction *action) {
    network_poll();char display[100],net[100];
    snprintf(display,sizeof display,"%s / %d FPS",values[1][active[1]],active[14]?60:30);
    int64_t players=0;nk_json_get_int64(nk_json_obj_get(network_status,"players"),&players);
    snprintf(net,sizeof net,*network_string("lobby")?"Steam lobby / %d of 4":"No Steam lobby",(int)players);
    NkUiLayout row=nk_overlay_layout(NK_UI_LAYOUT_ROW,nk_overlay_grow(),nk_overlay_fit(),10);
    if(nk_ui_begin_container(ui,MENU_ID(4000),&row,NULL)) {
        menu_status_card(ui,MENU_ID(4010),"Rendering",display);
        menu_status_card(ui,MENU_ID(4020),"Input",model->pad_connected?"Controller connected":"Keyboard / mouse");
        menu_status_card(ui,MENU_ID(4030),"Multiplayer",net);nk_ui_end_container(ui);
    }
    menu_words(ui,MENU_ID(4040),"Quick settings",18,nk_ui_theme(ui)->paper);
    menu_setting(ui,2,model,room,action);menu_setting(ui,6,model,room,action);
    menu_presets(ui,room);
    menu_words(ui,MENU_ID(4050),"Your changes save automatically. Settings marked Restart required stay pending until you restart; save your progress in the game first.",12,nk_ui_theme(ui)->muted);
}
NkOverlayAction __real_nk_overlay_frame(NkUi *,NkOverlayState *,const NkOverlayModel *);
NkOverlayAction __wrap_nk_overlay_frame(NkUi *ui,NkOverlayState *state,const NkOverlayModel *model) {
    if(!ui||!state||!model||!state->open)return nk_overlay_action(NK_OVERLAY_ACT_NONE,0);
    /* Keep developer inspection pages intact and leave their host actions honest. */
    if(state->screen==NK_OVERLAY_SCREEN_VRAM||state->screen==NK_OVERLAY_SCREEN_PROFILE)
        return __real_nk_overlay_frame(ui,state,model);
    initialize();control_initialize();key_initialize();control_poll();key_poll();bind_poll();support_poll();menu_audio_poll();
    if(bind_kind){menu_bind_prompt(ui,model);return nk_overlay_action(NK_OVERLAY_ACT_NONE,0);}
    if(state->screen==NK_OVERLAY_SCREEN_SETTINGS)menu_page=MENU_GRAPHICS;
    if(state->screen==NK_OVERLAY_SCREEN_CONTROLS)menu_page=MENU_CONTROLS;
    state->screen=NK_OVERLAY_SCREEN_MENU;
    if(state->restore_focus){nk_ui_focus(ui,state->restore_focus);state->restore_focus=0;}
    int close=nk_ui_take_event(ui,NK_UI_EV_MENU,NULL);
    NkOverlayAction action=settings_poll(model);
    if(action.kind==NK_OVERLAY_ACT_QUIT)return action;
    const NkUiTheme *theme=nk_ui_theme(ui);
    float width=model->logical_width>80?model->logical_width:960;
    float height=model->logical_height>80?model->logical_height:600;
    float margin=width<900?16:24,gap=width<900?16:24;
    float sidebar_w=width<900?168:220;
    float room=width-2*margin-sidebar_w-gap-48;
    NkUiLayout root=nk_overlay_layout(NK_UI_LAYOUT_COLUMN,nk_overlay_fixed(width),nk_overlay_fixed(height),12);
    root.padding_left=root.padding_right=margin;root.padding_top=root.padding_bottom=16;
    NkUiStyle scrim={0};scrim.fill_rgba=theme->scrim;
    if(!nk_ui_begin_container(ui,MENU_ID(1),&root,&scrim))return action;
    NkUiLayout board=nk_overlay_layout(NK_UI_LAYOUT_ROW,nk_overlay_grow(),nk_overlay_grow(),gap);
    if(nk_ui_begin_container(ui,MENU_ID(8),&board,NULL)) {
        NkUiStyle surface={0};surface.fill_rgba=theme->surface;surface.border_rgba=theme->line_strong;
        surface.border_width=1;surface.corner_radius=8;
        NkUiLayout nav=nk_overlay_layout(NK_UI_LAYOUT_COLUMN,nk_overlay_fixed(sidebar_w),nk_overlay_grow(),12);
        nav.padding_left=nav.padding_right=16;nav.padding_top=nav.padding_bottom=18;
        if(nk_ui_begin_container(ui,MENU_ID(9),&nav,&surface)) {
            menu_words(ui,MENU_ID(5),"LORD OF APOCALYPSE",16,theme->paper);
            menu_words(ui,MENU_ID(6),"RECOMPILED",10,theme->accent_dark);
            nk_ui_divider(ui,MENU_ID(7),true);
            NkUiLayout links=nk_overlay_layout(NK_UI_LAYOUT_COLUMN,nk_overlay_grow(),nk_overlay_grow(),10);
            links.padding_left=links.padding_right=links.padding_top=links.padding_bottom=4;
            links.scroll=true;
            if(nk_ui_begin_container(ui,MENU_ID(10),&links,NULL)) {
                for(int i=0;i<MENU_PAGES;i++) {
                    if(menu_button(ui,MENU_ID(100+i),menu_pages[i],0,menu_page==i,0,0)) {
                        menu_page=i;confirmation=reset_controls=0;menu_dirty=2;nk_ui_cancel_press(ui);
                        nk_ui_focus(ui,MENU_ID(100+i));
                        fprintf(stderr,"LOA_MENU: page=%s\n",menu_pages[i]);
                    }
                }
                if(model->developer) {
                    if(menu_button(ui,MENU_ID(120),"VRAM viewer",0,0,0,0))nk_overlay_go(state,NK_OVERLAY_SCREEN_VRAM,0);
                    if(menu_button(ui,MENU_ID(121),"Performance",0,0,0,0))nk_overlay_go(state,NK_OVERLAY_SCREEN_PROFILE,0);
                }
                nk_ui_end_container(ui);
            }
            if(menu_button(ui,NK_OVERLAY_ID_RESUME,"Resume game",0,1,0,0))action=nk_overlay_action(NK_OVERLAY_ACT_RESUME,0);
            nk_ui_end_container(ui);
        }
        NkUiLayout options=nk_overlay_layout(NK_UI_LAYOUT_COLUMN,nk_overlay_grow(),nk_overlay_grow(),0);
        if(nk_ui_begin_container(ui,MENU_ID(2),&options,&surface)) {
            NkUiLayout content=nk_overlay_layout(NK_UI_LAYOUT_COLUMN,nk_overlay_grow(),nk_overlay_grow(),8);
            content.padding_left=content.padding_right=24;content.padding_top=content.padding_bottom=18;content.scroll=true;
            if(nk_ui_begin_container(ui,MENU_ID(20+menu_page),&content,NULL)) {
                menu_words(ui,MENU_ID(40),menu_pages[menu_page],25,theme->paper);
                static const char *intro[]={"Pick up where you left off. Your preferences stay with you.","Tune image quality and choose a graphics preset.","Make the game fit your screen.","Adjust game output without restarting.","Controller bindings and camera preferences.","Keyboard, mouse buttons and smooth mouse camera.","Host a Steam lobby or join your friends.","Choose the text version used when the game starts.","Find controls, logs and local bug-report tools.","Save your progress in the game before leaving."};
                menu_words(ui,MENU_ID(41),intro[menu_page],13,theme->muted);
                if(menu_page==MENU_OVERVIEW)menu_overview(ui,model,room,&action);
                if(menu_page==MENU_GRAPHICS) {
                    menu_presets(ui,room);const int items[]={1,7,8,9,15,10,11,12,13,16};
                    for(unsigned n=0;n<sizeof items/sizeof *items;n++)menu_setting(ui,items[n],model,room,&action);
                    menu_words(ui,MENU_ID(50),"The optional HD pack is generated locally from your own ISO. Building it can take a long time; original textures remain available.",12,theme->muted);
                    const wchar_t *custom_dir=_wgetenv(L"LOA_CUSTOM_TEXTURE_DIR");
                    if(custom_dir&&menu_button(ui,MENU_ID(5050),"Open custom texture folder",0,0,0,0)) {
                        DWORD attrs=GetFileAttributesW(custom_dir);
                        if(attrs==INVALID_FILE_ATTRIBUTES&&CreateDirectoryW(custom_dir,NULL))attrs=GetFileAttributesW(custom_dir);
                        if(attrs!=INVALID_FILE_ATTRIBUTES&&(attrs&FILE_ATTRIBUTE_DIRECTORY)) {
                            if((INT_PTR)ShellExecuteW(NULL,L"open",custom_dir,NULL,NULL,SW_SHOWNORMAL)<=32)strcpy(notice,"Windows could not open the custom texture folder.");
                        } else strcpy(notice,"The custom texture folder is unavailable. Use the normal launcher.");
                    }
                }
                if(menu_page==MENU_DISPLAY){const int items[]={2,3,4,5,6,14};for(unsigned n=0;n<sizeof items/sizeof *items;n++)menu_setting(ui,items[n],model,room,&action);}
                if(menu_page==MENU_AUDIO)menu_audio(ui,room);
                if(menu_page==MENU_CONTROLS)menu_controls(ui,room);
                if(menu_page==MENU_KEYBOARD)menu_keyboard(ui,room);
                if(menu_page==MENU_NETWORK)networking(ui,model);
                if(menu_page==MENU_LANGUAGE) {
                    menu_setting(ui,0,model,room,&action);
                    menu_words(ui,MENU_ID(51),"English includes the recomp's text and cutscene subtitles. Both languages use Japanese voices.",12,theme->muted);
                }
                if(menu_page==MENU_HELP) {
                    menu_words(ui,MENU_ID(52),"F1 or Escape opens this menu. Use the mouse, keyboard arrows or controller directions to navigate. Left / Right adjusts a selected setting; the on-screen arrows work in both directions.",13,theme->paper);
                    menu_words(ui,MENU_ID(53),"Controller disconnected? Gameplay continues and keyboard controls remain available. Reconnect the pad to use it again.",12,theme->muted);
                    for(size_t i=0;model->controls&&i<model->control_count&&i<NK_OVERLAY_MAX_CONTROL_ROWS;i++) {
                        char mapping[240];const NkOverlayControlRow *r=&model->controls[i];
                        snprintf(mapping,sizeof mapping,"%s  /  Keyboard: %s  /  Pad: %s",r->psp?r->psp:"Control",r->keyboard?r->keyboard:"Unbound",r->controller?r->controller:"Unbound");
                        menu_words(ui,MENU_ID(4200+i),mapping,12,theme->paper);
                    }
                    support_menu(ui);
                }
                if(menu_page==MENU_QUIT) {
                    menu_words(ui,MENU_ID(54),model->saving?"A save is in progress. Wait for it to finish.":"Unsaved progress will be lost. Your saved settings are kept.",14,theme->muted);
                    if(menu_button(ui,MENU_ID(55),"Confirm quit game",0,0,model->saving,0))action=nk_overlay_action(NK_OVERLAY_ACT_QUIT,0);
                    if(menu_button(ui,MENU_ID(56),"Keep playing",0,1,0,0))action=nk_overlay_action(NK_OVERLAY_ACT_RESUME,0);
                }
                nk_ui_end_container(ui);
            }
        nk_ui_divider(ui,MENU_ID(60),true);
        NkUiLayout foot=nk_overlay_layout(NK_UI_LAYOUT_ROW,nk_overlay_grow(),nk_overlay_fixed(54),12);
        foot.padding_left=foot.padding_right=20;foot.align_y=NK_UI_ALIGN_CENTER;
        if(nk_ui_begin_container(ui,MENU_ID(61),&foot,NULL)) {
            NkUiLayout text=nk_overlay_layout(NK_UI_LAYOUT_COLUMN,nk_overlay_grow(),nk_overlay_fit(),0);
            if(nk_ui_begin_container(ui,MENU_ID(62),&text,NULL)) {
                menu_words(ui,MENU_ID(63),!folder[0]?"Launch with LordOfApocalypse.exe to save preferences.":notice,12,pending?theme->accent_dark:theme->muted);
                NkUiScrollState scroll;
                if(nk_ui_scroll_state(ui,MENU_ID(20+menu_page),&scroll)&&scroll.max_offset>1)
                    menu_words(ui,MENU_ID(66),"Scrollable page: mouse wheel or Up / Down",11,theme->muted);
                nk_ui_end_container(ui);
            }
            if(needs_restart()||confirmation) {
                if(menu_button(ui,MENU_ID(64),confirmation?"Confirm restart":"Restart to apply",180,1,pending||model->saving||!folder[0],0)) {
                    if(confirmation)submit(1);
                    else{confirmation=1;strcpy(notice,"Save first. Restarting will discard unsaved progress.");}
                }
                if(confirmation&&menu_button(ui,MENU_ID(65),"Cancel",70,0,pending,0)) {
                    confirmation=0;strcpy(notice,"Settings saved. Restart when you are ready to apply pending changes.");
                }
            }
            nk_ui_end_container(ui);
        }
            nk_ui_end_container(ui);
        }
        nk_ui_end_container(ui);
    }
    static const NkUiPromptItem prompts[]={{NK_UI_PROMPT_ACT_MOVE,"Navigate"},{NK_UI_PROMPT_ACT_CONFIRM,"Select"},{NK_UI_PROMPT_ACT_BACK,"Resume"}};
    nk_ui_prompt_bar(ui,MENU_ID(70),"Left / Right: change value",prompts,3);
    nk_ui_end_container(ui);
    networking_page=menu_page==MENU_NETWORK||menu_page==MENU_OVERVIEW;support_page=menu_page==MENU_HELP;
    if(nk_ui_take_event(ui,NK_UI_EV_BACK,NULL)) {
        if(confirmation||reset_controls){confirmation=reset_controls=0;menu_dirty=2;}
        else close=1;
    }
    return close?nk_overlay_action(NK_OVERLAY_ACT_RESUME,0):action;
}
void __real_nk_overlay_host_open(NkOverlayHost *,NkOverlayOpenReason);
void __wrap_nk_overlay_host_open(NkOverlayHost *host,NkOverlayOpenReason reason) {
    menu_page=MENU_OVERVIEW;confirmation=reset_controls=0;menu_dirty=2;
    __real_nk_overlay_host_open(host,reason);
}
#endif

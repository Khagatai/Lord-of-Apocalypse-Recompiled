/* SPDX-License-Identifier: GPL-3.0-or-later
 * Title-owned host UI, written with Codex. No guest patches or game data.
 * GNU ld wrappers extend the pinned overlay without editing upstream sources. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include "overlay/overlay_host.h"
#include "online_runtime.h"
#include "nk_ui_theme.h"
#include "title_settings_menu.h"
#include "host_audio.h"

/* Apply the title palette through the public getter, without changing upstream. */
const NkUiTheme *__real_nk_ui_theme_n1(void);
const NkUiTheme *__wrap_nk_ui_theme_n1(void){
    static NkUiTheme theme;static int ready;
    if(!ready){
        theme=*__real_nk_ui_theme_n1();ready=1;
        theme.ink=0x1D1C18FFu;theme.paper=0xEEF2F7FFu;theme.surface=0x0D121AFFu;
        theme.surface_raised=0x151D28FFu;theme.surface_high=0x1B2634FFu;
        theme.accent_dark=theme.focus=0xDABA7BFFu;theme.accent_light=0x92713BFFu;
        theme.accent_pressed=0xB6965BFFu;theme.accent_hover=0xEBCD91FFu;
        theme.muted=0x929FB1FFu;theme.dim=0x596777FFu;theme.error=0xF19D8BFFu;
        theme.line=0x222E3DFFu;theme.line_strong=0x2B3747FFu;theme.pressed=0x263344FFu;
        theme.scrim=0x0D121AC7u;theme.art_scrim=0x0D121AB8u;theme.art_label=0xEEF2F7FFu;
    }
    return &theme;
}
NkUiTextStyle __real_nk_ui_type(NkUiTypeRole role,uint32_t rgba);
NkUiTextStyle __wrap_nk_ui_type(NkUiTypeRole role,uint32_t rgba){
    NkUiTextStyle style=__real_nk_ui_type(role,rgba);
    if(role==NK_UI_TYPE_LABEL||role==NK_UI_TYPE_LABEL_L||role==NK_UI_TYPE_LABEL_S){
        style.font=NK_UI_FONT_BODY_SEMIBOLD;style.size_px=role==NK_UI_TYPE_LABEL_L?16:14;
        style.letter_spacing=0.0f;style.line_height=role==NK_UI_TYPE_LABEL_L?22.0f:20.0f;
    }
    return style;
}

#define ID(n) NK_OVERLAY_ID(0x00a000u+(n))
#define COUNT LOA_SETTINGS_COUNT
#define lengths loa_setting_lengths
#define labels loa_setting_labels
#define values loa_setting_values
static int choices[COUNT], saved[COUNT], initial[COUNT], initialized, pending, restart, confirmation, live_apply;
static int active[COUNT],live_failed[COUNT];
extern unsigned loa_live_capabilities(void) __attribute__((weak));
extern int loa_live_apply(int,int,char *,size_t) __attribute__((weak));
static int setting_live(int index) {
    return index==2||index==4||index==6||(loa_live_capabilities&&(loa_live_capabilities()&(1u<<index)));
}
static unsigned sequence;
static ULONGLONG deadline;
static char notice[200]="Changes are saved automatically.";
static wchar_t folder[32768];
/* A title-owned subpage of the pause menu keeps the framework ABI/pin intact. */
static int networking_page;
static char network_notice[200];
static NkJsonNode *network_status;
static ULONGLONG network_polled;
#define NETWORK_BUTTON ID(400)
static void initialize(void);
static int menu_due(void);
static int menu_action(NkUi *,NkUiId,const char *,uint32_t);
static int write_message(const wchar_t *name,const char *data);
static int support_page,support_pending;
static unsigned support_sequence;
static ULONGLONG support_deadline;
static char support_notice[200]="Reports are saved locally. Nothing is uploaded.";
#define SUPPORT_BUTTON ID(500)
static void support_send(const char *operation) {
    char data[120];
    snprintf(data,sizeof data,"{\"sequence\":%u,\"op\":\"%s\"}",++support_sequence,operation);
    if(!write_message(L"support-request.json",data)) {
        strcpy(support_notice,"Could not send the request. No action was completed.");return;
    }
    support_pending=1;support_deadline=GetTickCount64()+30000;
    strcpy(support_notice,"Working...");
}
static void support_poll(void) {
    if(!support_pending)return;
    wchar_t target[32768];swprintf(target,32768,L"%ls\\support-ack.json",folder);
    HANDLE file=CreateFileW(target,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
        NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file!=INVALID_HANDLE_VALUE) {
        char text[512],error[80];DWORD got=0;
        if(ReadFile(file,text,sizeof(text)-1,&got,NULL)) {
            text[got]=0;NkJsonNode *ack=nk_json_parse(text,got,error,sizeof error);
            int64_t seq=0;nk_json_get_int64(nk_json_obj_get(ack,"sequence"),&seq);
            if(seq==support_sequence) {
                const char *message=nk_json_get_string(nk_json_obj_get(ack,"message"));
                snprintf(support_notice,sizeof support_notice,"%s",message?message:"No result message was returned.");
                support_pending=0;
            }
            nk_json_free(ack);
        }
        CloseHandle(file);
    }
    if(support_pending && GetTickCount64()>support_deadline) {
        support_pending=0;strcpy(support_notice,"No response. Start through LordOfApocalypse.exe to use tester support.");
    }
}
static void support_menu(NkUi *ui) {
    support_poll();
    const NkUiTheme *theme=nk_ui_theme(ui);
    NkUiTextStyle foot=nk_ui_type(NK_UI_TYPE_FOOTNOTE,theme->muted);foot.wrap=true;
    unsigned flags=NK_UI_BUTTON_SMALL|NK_UI_BUTTON_GROW|(!folder[0]?NK_UI_BUTTON_DISABLED:0);
    if(menu_action(ui,ID(501),"Export bug report",flags) && !support_pending)support_send("export");
    if(menu_action(ui,ID(502),"Mark audio problem",flags) && !support_pending)support_send("mark-audio");
    if(menu_action(ui,ID(503),"Open report folder",flags) && !support_pending)support_send("open-reports");
    if(menu_action(ui,ID(504),"Open save folder",flags) && !support_pending)support_send("open-saves");
    nk_ui_text(ui,ID(505),"Reports include build/settings and numeric audio diagnostics. Saves, game files, screenshots, audio recordings and network identities are excluded.",&foot);
    nk_ui_text(ui,ID(506),"Before play, up to five different save snapshots are kept per language. Unchanged saves are not duplicated. Backups do not include unsaved progress.",&foot);
    nk_ui_text(ui,ID(507),support_notice,&foot);
}
static const char *network_string(const char *key) {
    const char *text=nk_json_get_string(nk_json_obj_get(network_status,key));return text?text:"";
}
static void network_send(const char *fields) {
    NkJsonNode *result=loa_online_request(fields);
    const char *error=nk_json_get_string(nk_json_obj_get(result,"error"));
    snprintf(network_notice,sizeof network_notice,"%s",error?error:loa_online_result(result)==0?"":"The online helper is unavailable. Start through LordOfApocalypse.exe.");
    nk_json_free(result);network_polled=0;
}
static void network_command(const char *op) {
    char fields[160];snprintf(fields,sizeof fields,"\"op\":\"%s\"",op);network_send(fields);
}
static void steam_networking(NkUi *ui,bool configured,const char *state) {
    const NkUiTheme *theme=nk_ui_theme(ui);NkUiTextStyle foot=nk_ui_type(NK_UI_TYPE_FOOTNOTE,theme->muted);foot.wrap=true;
    const char *lobby=network_string("lobby");int in_room=*lobby!=0,busy=!strcmp(state,"creating") || !strcmp(state,"joining");
    nk_ui_text_role(ui,ID(403),!configured?"Steam test connection unavailable":busy?"Waiting for Steam...":in_room?"Steam lobby open":"Steam friends - Spacewar development test",NK_UI_TYPE_BODY,theme->paper);
    if(!configured) {
        if(menu_action(ui,ID(404),"Retry Steam connection",NK_UI_BUTTON_SMALL|NK_UI_BUTTON_GROW))network_send("\"op\":\"backend\",\"backend\":\"steam\"");
    } else if(in_room) {
        int64_t players=0,connected=0;char text[140];nk_json_get_int64(nk_json_obj_get(network_status,"players"),&players);nk_json_get_int64(nk_json_obj_get(network_status,"connected"),&connected);
        snprintf(text,sizeof text,"Players: %d / 4    Confirmed peer connections: %d",(int)players,(int)connected);
        nk_ui_text_role(ui,ID(411),text,NK_UI_TYPE_BODY,theme->paper);
        bool overlay=false;nk_json_get_bool(nk_json_obj_get(network_status,"overlay_available"),&overlay);
        if(menu_action(ui,ID(410),"Invite friends (Steam overlay)",NK_UI_BUTTON_SMALL|NK_UI_BUTTON_GROW|(overlay?0:NK_UI_BUTTON_DISABLED)))network_command("invite");
        if(menu_action(ui,ID(412),"Leave lobby",NK_UI_BUTTON_SMALL|NK_UI_BUTTON_GROW))network_command("leave");
        nk_ui_text(ui,ID(413),"Friends can join through Steam or refresh their friend lobbies here. Once connected, use Room Select in the game. Shared missions remain experimental.",&foot);
    } else {
        unsigned disabled=busy?NK_UI_BUTTON_DISABLED:0;
        if(menu_action(ui,ID(404),"Host Steam lobby",NK_UI_BUTTON_SMALL|NK_UI_BUTTON_GROW|disabled))network_command("create");
        if(menu_action(ui,ID(430),"Refresh friends' lobbies",NK_UI_BUTTON_SMALL|NK_UI_BUTTON_GROW|disabled))network_command("refresh");
        NkJsonNode *rooms=nk_json_obj_get(network_status,"rooms");size_t count=nk_json_array_count(rooms);if(count>16)count=16;
        for(size_t i=0;i<count;i++) {
            NkJsonNode *room=nk_json_array_get(rooms,i);const char *id=nk_json_get_string(nk_json_obj_get(room,"lobby"));
            const char *name=nk_json_get_string(nk_json_obj_get(room,"name"));int64_t players=0;nk_json_get_int64(nk_json_obj_get(room,"players"),&players);
            if(!id || !*id || strlen(id)>20 || strspn(id,"0123456789")!=strlen(id))continue;
            char label[160];snprintf(label,sizeof label,"Join %s (%d / 4)",name?name:"friend",(int)players);
            if(menu_action(ui,ID(440+i),label,NK_UI_BUTTON_SMALL|NK_UI_BUTTON_GROW|disabled)) {
                char fields[100];snprintf(fields,sizeof fields,"\"op\":\"join\",\"lobby\":\"%s\"",id);network_send(fields);
            }
        }
        if(!count)nk_ui_text(ui,ID(431),"No compatible friend lobbies found. Ask your friend to host, then refresh, or accept their Steam invitation.",&foot);
    }
    nk_ui_text(ui,ID(432),"Test App ID 480. Steam may show Spacewar as running. No five-digit code or server address is required.",&foot);
}
static void network_poll(void) {
    if(!network_polled || GetTickCount64()-network_polled>1500) {
        nk_json_free(network_status);network_status=loa_online_request("\"op\":\"status\"");network_polled=GetTickCount64();
    }
}
static void networking(NkUi *ui,const NkOverlayModel *model) {
    (void)model;network_poll();
    bool configured=false;nk_json_get_bool(nk_json_obj_get(network_status,"service_configured"),&configured);
    steam_networking(ui,configured,network_string("state"));
    const NkUiTheme *theme=nk_ui_theme(ui);
    NkUiTextStyle foot=nk_ui_type(NK_UI_TYPE_FOOTNOTE,theme->muted);foot.wrap=true;
    const char *error=network_string("error");
    if(*error)nk_ui_text(ui,ID(407),error,&foot);
    if(*network_notice)nk_ui_text(ui,ID(416),network_notice,&foot);
}
static int path(wchar_t *out, const wchar_t *name) {
    return swprintf(out,32768,L"%ls\\%ls",folder,name)>0;
}
static int write_message(const wchar_t *name, const char *data) {
    wchar_t target[32768], temporary[32768];
    path(target,name); path(temporary,L"settings-native.tmp");
    FILE *file=_wfopen(temporary,L"wb");
    if(!file) return 0;
    int ok=fputs(data,file)>=0;
    if(fclose(file)!=0) ok=0;
    if(!ok) { DeleteFileW(temporary); return 0; }
    if(!MoveFileExW(temporary,target,MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) {
        DeleteFileW(temporary); return 0;
    }
    return 1;
}
#include "in-game-controls.h"
#include "keyboard-settings-menu.h"
static void initialize(void) {
    if(initialized) return;
    initialized=1; choices[5]=1;
    const char *text=getenv("LOA_SETTINGS_CODES");
    int parsed[COUNT];
    if(text && sscanf(text,"%d %d %d %d %d %d %d %d %d %d %d %d %d %d %d",
      &parsed[0],&parsed[1],&parsed[2],&parsed[3],&parsed[4],&parsed[5],&parsed[6],
      &parsed[7],&parsed[8],&parsed[9],&parsed[10],&parsed[11],&parsed[12],&parsed[13],&parsed[14])==COUNT) {
        int valid=1; for(int i=0;i<COUNT;i++) if(parsed[i]<0 || parsed[i]>=lengths[i]) valid=0;
        if(valid) memcpy(choices,parsed,sizeof choices);
    }
    memcpy(saved,choices,sizeof choices); memcpy(initial,choices,sizeof choices);
    memcpy(active,choices,sizeof choices);
    DWORD length=GetEnvironmentVariableW(L"LOA_SETTINGS_DIR",folder,32768);
    if(!length || length>=32768) folder[0]=0;
}
static int needs_restart(void) {
    for(int i=0;i<COUNT;i++) if((setting_live(i)?live_failed[i]&&choices[i]!=active[i]:choices[i]!=initial[i])) return 1;
    return 0;
}
static void submit(int want_restart) {
    char data[400];
    if(!folder[0]) { strcpy(notice,"Start through LordOfApocalypse.exe to save preferences or restart."); return; }
    sequence++;
    snprintf(data,sizeof data,"{\"sequence\":%u,\"restart\":%s,\"codes\":[%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d]}",
      sequence,want_restart?"true":"false",choices[0],choices[1],choices[2],choices[3],choices[4],choices[5],
      choices[6],choices[7],choices[8],choices[9],choices[10],choices[11],choices[12],choices[13],choices[14]);
    if(!write_message(L"settings-request.json",data)) { strcpy(notice,"Could not write settings request. Preferences were not saved."); return; }
    pending=1; restart=want_restart; deadline=GetTickCount64()+10000;
    strcpy(notice,"Saving settings...");
}

bool __real_nk_overlay_host_due(NkOverlayHost *host, double now);
bool __wrap_nk_overlay_host_due(NkOverlayHost *host, double now) {
    int was_pending=support_pending||control_pending||key_pending;
    support_poll();
    control_poll();
    key_poll();
    return was_pending || menu_due() || bind_kind || key_pending || control_pending || pending || live_apply || (networking_page && GetTickCount64()-network_polled>1500) || support_pending || __real_nk_overlay_host_due(host,now);
}

/* Stock fallback is retained for legacy diagnostic builds without live seams. */
static NkOverlayAction changed(int index, const NkOverlayModel *model) {
    confirmation=0;
    if(loa_live_capabilities&&loa_live_capabilities())return nk_overlay_action(NK_OVERLAY_ACT_NONE,0);
    if(index==2 && model->fullscreen>0) return nk_overlay_action(NK_OVERLAY_ACT_SET_FULLSCREEN,choices[2]);
    if(index==4) return nk_overlay_action(NK_OVERLAY_ACT_SET_SCALING,choices[4]);
    if(index==6) return nk_overlay_action(NK_OVERLAY_ACT_SET_HUD,choices[6]);
    return nk_overlay_action(NK_OVERLAY_ACT_NONE,0);
}

static NkOverlayAction settings_poll(const NkOverlayModel *model) {
    NkOverlayAction action=nk_overlay_action(NK_OVERLAY_ACT_NONE,0);
    if(live_apply==3 && model->fullscreen>0)action=nk_overlay_action(NK_OVERLAY_ACT_SET_FULLSCREEN,choices[2]);
    if(live_apply==2)action=nk_overlay_action(NK_OVERLAY_ACT_SET_SCALING,choices[4]);
    if(live_apply==1)action=nk_overlay_action(NK_OVERLAY_ACT_SET_HUD,choices[6]);
    if(live_apply)live_apply--;
    if(pending) {
        wchar_t ack[32768]; path(ack,L"settings-ack.json");
        char text[160]={0}; unsigned seq=0;
        /* The supervisor atomically replaces this mailbox. A CRT fopen on
         * Windows denies deletion and can make that replacement fail. */
        HANDLE file=CreateFileW(ack,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
                               NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
        if(file!=INVALID_HANDLE_VALUE) {
            DWORD got=0; ReadFile(file,text,sizeof(text)-1,&got,NULL); CloseHandle(file);
        }
        /* The supervisor writes the compact, ASCII acknowledgement. */
        if(sscanf(text,"{\"sequence\": %u",&seq)==1 && seq==sequence) {
            pending=0;
            if(strstr(text,"\"ok\": true")) {
                int any_failed=0;char failure[180]="";
                for(int i=0;i<COUNT;i++)if(choices[i]==active[i])live_failed[i]=0;
                for(int i=0;i<COUNT;i++)if(setting_live(i)&&choices[i]!=active[i]) {
                    char error[180]="The runtime could not apply this option.";
                    if(loa_live_apply&&loa_live_capabilities&&loa_live_capabilities()) {
                        if(loa_live_apply(i,choices[i],error,sizeof error)) {
                            active[i]=choices[i];live_failed[i]=0;
                            /* A window size selected in fullscreen takes effect on exit. */
                            if(i==2&&!choices[2]) {
                                if(!loa_live_apply(3,choices[3],error,sizeof error)) {
                                    active[3]=-1;live_failed[3]=1;any_failed=1;snprintf(failure,sizeof failure,"%s",error);
                                }
                            }
                            fprintf(stderr,"LOA_LIVE: applied index=%d choice=%d\n",i,choices[i]);
                        } else {
                            live_failed[i]=1;any_failed=1;snprintf(failure,sizeof failure,"%s",error);
                            fprintf(stderr,"LOA_LIVE: FAILED index=%d choice=%d reason=%s\n",i,choices[i],error);
                        }
                    } else active[i]=choices[i];
                }
                memcpy(saved,choices,sizeof choices);
                strcpy(notice,needs_restart()?"Settings saved. Restart to apply pending changes.":"Settings saved.");
                if(any_failed)snprintf(notice,sizeof notice,"Saved; live change failed: %.140s",failure);
                fprintf(stderr,"LOA_SETTINGS: saved sequence=%u restart=%d\n",sequence,restart);
                if(restart && !model->saving) {
                    char ready[80]; snprintf(ready,sizeof ready,"{\"sequence\":%u}",sequence);
                    if(write_message(L"restart-ready.json",ready)) {
                        fprintf(stderr,"LOA_SETTINGS: restart confirmed sequence=%u\n",sequence);
                        return nk_overlay_action(NK_OVERLAY_ACT_QUIT,0);
                    }
                    strcpy(notice,"Could not confirm restart. The game is still running.");
                } else if(restart) strcpy(notice,"Settings saved. Wait for the game to finish saving, then restart.");
            } else strcpy(notice,"Settings could not be saved. See this run's settings-error.txt.");
            restart=0;
        } else if(GetTickCount64()>deadline) {
            pending=restart=0; strcpy(notice,"Settings supervisor did not respond. Restart was cancelled.");
        }
    }
    return action;
}
#include "in-game-menu.h"

/* SPDX-License-Identifier: GPL-3.0-or-later
 * Controller editing uses the supervisor; reload only after an acknowledged save. */
#include "controller-settings-contract.h"
static int control_codes[LOA_CONTROL_CODES],control_saved[LOA_CONTROL_CODES],control_ready,control_pending;
static unsigned control_sequence;
static ULONGLONG control_deadline;
static char control_notice[180]="Select a binding, then press a controller input. Escape cancels.";
extern void sdl3vk_reset_input_profile(void) __attribute__((weak));
extern void sdl3vk_init_input_profile(void) __attribute__((weak));
extern void loa_camera_set_options(int,int);
static void control_initialize(void){
    if(control_ready)return;
    control_ready=1;
    memcpy(control_codes,loa_control_defaults,sizeof control_codes);
    const char *text=getenv("LOA_CONTROLLER_CODES");int parsed[LOA_CONTROL_CODES],valid=text!=NULL;
    for(int i=0;valid&&i<LOA_CONTROL_CODES;i++){
        char *end;long n=strtol(text,&end,10);
        int limit=i<LOA_BINDING_CODES?LOA_CONTROL_SOURCES:i==LOA_BINDING_CODES?2:5;
        if(end==text||n<0||n>=limit){valid=0;break;}
        parsed[i]=(int)n;text=end;
    }
    if(valid)memcpy(control_codes,parsed,sizeof parsed);
    memcpy(control_saved,control_codes,sizeof control_saved);
}
static void control_submit(void){
    if(!folder[0]){strcpy(control_notice,"Start through LordOfApocalypse.exe to save controls.");return;}
    char data[512];int used=snprintf(data,sizeof data,"{\"sequence\":%u,\"codes\":[",++control_sequence);
    for(int i=0;i<LOA_CONTROL_CODES;i++)used+=snprintf(data+used,sizeof data-used,"%s%d",i?",":"",control_codes[i]);
    snprintf(data+used,sizeof data-used,"]}");
    if(!write_message(L"controller-request.json",data)){strcpy(control_notice,"Could not request a controller save.");return;}
    control_pending=1;control_deadline=GetTickCount64()+10000;strcpy(control_notice,"Saving controller bindings...");
}
static void control_poll(void){
    if(!control_pending)return;
    wchar_t target[32768];swprintf(target,32768,L"%ls\\controller-ack.json",folder);
    HANDLE file=CreateFileW(target,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file!=INVALID_HANDLE_VALUE){
        char text[160]={0};DWORD got=0;ReadFile(file,text,sizeof text-1,&got,NULL);CloseHandle(file);
        char error[80];NkJsonNode *ack=nk_json_parse(text,got,error,sizeof error);int64_t seq=0;
        nk_json_get_int64(nk_json_obj_get(ack,"sequence"),&seq);
        if(seq==control_sequence){
            control_pending=0;bool ok=false;nk_json_get_bool(nk_json_obj_get(ack,"ok"),&ok);
            if(ok){
                memcpy(control_saved,control_codes,sizeof control_codes);
                loa_camera_set_options(control_codes[LOA_BINDING_CODES],control_codes[LOA_BINDING_CODES+1]);
                if(sdl3vk_reset_input_profile&&sdl3vk_init_input_profile){sdl3vk_reset_input_profile();sdl3vk_init_input_profile();strcpy(control_notice,"Bindings saved and applied. Host-menu navigation is unchanged.");}
                else strcpy(control_notice,"Bindings saved. Restart to apply in this renderer.");
                if(getenv("LOA_SETTINGS_TRACE"))fprintf(stderr,"LOA_CONTROLS: saved sequence=%u reloaded=%d\n",control_sequence,sdl3vk_reset_input_profile&&sdl3vk_init_input_profile);
            }else{memcpy(control_codes,control_saved,sizeof control_codes);strcpy(control_notice,"Controller save failed. Previous bindings are kept.");}
        }
        nk_json_free(ack);
    }
    if(control_pending&&GetTickCount64()>control_deadline){control_pending=0;strcpy(control_notice,"Controller save timed out. Check this run's controller-error.txt.");}
}

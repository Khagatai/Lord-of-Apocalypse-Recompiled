/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "input_runtime.h"
#include "nk_input_profile.h"
#define LOA_KEYBOARD_COUNT 35
static int key_codes[35],key_saved[35],key_ready,key_pending;
static unsigned key_sequence;
static ULONGLONG key_deadline;
static char key_notice[180]="Select a binding, then press a key or mouse button. Escape cancels.";
static const int key_defaults[35]={27,0,29,0,4,0,22,0,20,0,26,0,40,0,225,229,82,0,81,0,80,0,79,0,12,0,14,0,13,0,15,0,1,2,0};
static const char *key_labels[16]={"Cross","Circle","Square","Triangle","L shoulder","R shoulder","Start","Select","D-pad up","D-pad down","D-pad left","D-pad right","Move forward","Move backward","Move left","Move right"};
static int bind_kind,bind_slot;
static NkUiId bind_restore_focus;
static void key_initialize(void) {
    if(key_ready)return;key_ready=1;memcpy(key_codes,key_defaults,sizeof key_codes);
    const char *p=getenv("LOA_KEYBOARD_CODES");int parsed[35],valid=p!=NULL;
    for(int i=0;valid&&i<35;i++) {
        char *end;long value=strtol(p,&end,10);int limit=i==33?5:2;
        if(end==p||value<0||(i<32?!nk_host_key_name((int)value)&&value!=0:value>=limit)){valid=0;break;}
        parsed[i]=(int)value;p=end;
    }
    if(valid)memcpy(key_codes,parsed,sizeof key_codes);memcpy(key_saved,key_codes,sizeof key_codes);
    loa_mouse_options(key_codes[32],key_codes[33],key_codes[34]);
}
static void key_submit(void) {
    if(!folder[0])return;
    char data[700];int used=snprintf(data,sizeof data,"{\"sequence\":%u,\"codes\":[",++key_sequence);
    for(int i=0;i<35;i++)used+=snprintf(data+used,sizeof data-used,"%s%d",i?",":"",key_codes[i]);
    snprintf(data+used,sizeof data-used,"]}");
    if(!write_message(L"keyboard-request.json",data)){strcpy(key_notice,"Could not request a keyboard save.");return;}
    key_pending=1;key_deadline=GetTickCount64()+10000;strcpy(key_notice,"Saving keyboard/mouse settings...");
}
static void key_poll(void) {
    if(!key_pending)return;
    wchar_t target[32768];path(target,L"keyboard-ack.json");
    HANDLE file=CreateFileW(target,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,NULL,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,NULL);
    if(file!=INVALID_HANDLE_VALUE) {
        char text[160]={0},error[80];DWORD got=0;ReadFile(file,text,sizeof text-1,&got,NULL);CloseHandle(file);
        NkJsonNode *ack=nk_json_parse(text,got,error,sizeof error);int64_t seq=0;bool ok=false;
        nk_json_get_int64(nk_json_obj_get(ack,"sequence"),&seq);
        if(seq==key_sequence) {
            key_pending=0;nk_json_get_bool(nk_json_obj_get(ack,"ok"),&ok);
            if(ok) {
                memcpy(key_saved,key_codes,sizeof key_codes);loa_mouse_options(key_codes[32],key_codes[33],key_codes[34]);
                if(sdl3vk_reset_input_profile&&sdl3vk_init_input_profile){sdl3vk_reset_input_profile();sdl3vk_init_input_profile();}
                strcpy(key_notice,"Keyboard/mouse settings saved and applied.");
            } else {memcpy(key_codes,key_saved,sizeof key_codes);strcpy(key_notice,"Save failed. Previous keyboard/mouse settings remain active.");}
        }
        nk_json_free(ack);
    }
    if(key_pending&&GetTickCount64()>key_deadline){key_pending=0;memcpy(key_codes,key_saved,sizeof key_codes);strcpy(key_notice,"Save timed out. Previous keyboard/mouse settings remain active.");}
}
static void bind_poll(void) {
    if(!bind_kind)return;
    int source=0,result=loa_bind_take(&source);if(!result)return;
    if(result>0) {
        int *codes=bind_kind==1?control_codes:key_codes,count=bind_kind==1?LOA_BINDING_CODES:32;
        if(source)for(int i=0;i<count;i++)if(codes[i]==source)codes[i]=0;
        codes[bind_slot]=source;if(bind_kind==1)control_submit();else key_submit();
    }
    bind_kind=0;
}

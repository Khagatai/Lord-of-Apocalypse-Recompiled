/* SPDX-License-Identifier: GPL-3.0-or-later
 * Native launcher settings page. Persistence stays in graphics_settings.py. */
static const wchar_t *settings_tab_names[]={L"Graphics",L"Display",L"Textures",L"Language",L"Controller",L"Build",L"Locations"};
static const int settings_tab_items[4][7]={{1,4,7,8,14,10,11},{2,3,5,6,-1,-1,-1},{16,13,15,9,12,-1,-1},{0,-1,-1,-1,-1,-1,-1}};
static const char *build_labels[]={"Compiler jobs","Build memory cap","HD processing"};
static const int build_lengths[]={17,8,3};
static const char *build_values[BUILD_SETTINGS_COUNT][17]={
    {"Auto","1","2","3","4","5","6","7","8","9","10","11","12","13","14","15","16"},
    {"Auto (no hard cap)","4 GiB","6 GiB","8 GiB","12 GiB","16 GiB","24 GiB","32 GiB"},
    {"Standard","Low memory","Fast"}};
static const char *setting_label(int i){return i<LOA_SETTINGS_COUNT?loa_setting_labels[i]:build_labels[i-LOA_SETTINGS_COUNT];}
static const char *setting_value(int i,int code){return i<LOA_SETTINGS_COUNT?loa_setting_values[i][code]:build_values[i-LOA_SETTINGS_COUNT][code];}
static int setting_length(int i){return i<LOA_SETTINGS_COUNT?loa_setting_lengths[i]:build_lengths[i-LOA_SETTINGS_COUNT];}
static int settings_dirty(void){return settings_loaded&&memcmp(settings_codes,settings_saved,sizeof settings_codes)!=0;}
static void settings_text(const char *in,wchar_t *out,int capacity){if(!MultiByteToWideChar(CP_UTF8,0,in,-1,out,capacity))out[0]=0;}
static void settings_fonts(void){
    HWND buttons[]={settings_button,settings_back,settings_save};
    for(unsigned i=0;i<sizeof buttons/sizeof buttons[0];i++)if(buttons[i])SendMessageW(buttons[i],WM_SETFONT,(WPARAM)font,TRUE);
    for(int i=0;i<LAUNCH_TAB_COUNT;i++)if(settings_tabs[i])SendMessageW(settings_tabs[i],WM_SETFONT,(WPARAM)font,TRUE);
    for(int i=0;i<LAUNCH_SETTINGS_COUNT;i++)if(settings_rows[i])SendMessageW(settings_rows[i],WM_SETFONT,(WPARAM)font,TRUE);
    for(int i=0;i<3;i++)if(preset_buttons[i])SendMessageW(preset_buttons[i],WM_SETFONT,(WPARAM)font,TRUE);
    for(int i=0;i<2;i++)if(location_buttons[i])SendMessageW(location_buttons[i],WM_SETFONT,(WPARAM)font,TRUE);
    if(controls_edit_button)SendMessageW(controls_edit_button,WM_SETFONT,(WPARAM)font,TRUE);
    if(texture_open_button)SendMessageW(texture_open_button,WM_SETFONT,(WPARAM)font,TRUE);
}
static HWND settings_new_button(HWND parent,int id,const wchar_t *text){
    HWND h=CreateWindowW(L"BUTTON",text,WS_CHILD|WS_TABSTOP|BS_OWNERDRAW,0,0,0,0,parent,(HMENU)(INT_PTR)id,NULL,NULL);
    SetWindowLongPtrW(h,GWLP_WNDPROC,(LONG_PTR)styled_button_proc);return h;
}
static void settings_create(HWND parent){
    settings_back=settings_new_button(parent,ID_SETTINGS_BACK,L"Back");settings_save=settings_new_button(parent,ID_SETTINGS_SAVE,L"Save settings");
    for(int i=0;i<LAUNCH_TAB_COUNT;i++)settings_tabs[i]=settings_new_button(parent,ID_SETTINGS_TAB+i,settings_tab_names[i]);
    for(int i=0;i<LAUNCH_SETTINGS_COUNT;i++){
        wchar_t text[128];settings_text(setting_label(i),text,128);settings_rows[i]=settings_new_button(parent,ID_SETTING_ROW+i,text);
    }
    const wchar_t *presets[]={L"Original",L"Balanced",L"High Quality"};
    for(int i=0;i<3;i++)preset_buttons[i]=settings_new_button(parent,ID_PRESET+i,presets[i]);
    location_buttons[0]=settings_new_button(parent,ID_LOCATION_ISO,L"Select ISO...");
    location_buttons[1]=settings_new_button(parent,ID_LOCATION_GAME,L"Select game folder...");
    controls_edit_button=settings_new_button(parent,ID_EDIT_CONTROLS,L"Edit controller bindings...");
    texture_open_button=settings_new_button(parent,ID_TEXTURE_OPEN,L"Open folder");
}
static void settings_layout(void){
    int x=content_x(),w=content_width();
    ShowWindow(settings_back,settings_page?SW_SHOW:SW_HIDE);ShowWindow(settings_save,settings_page?SW_SHOW:SW_HIDE);
    EnableWindow(settings_back,!child);EnableWindow(settings_save,!child&&settings_dirty());
    SetWindowTextW(settings_back,settings_dirty()?L"Cancel":L"Back");
    MoveWindow(settings_back,x,vertical(490),px(90),vertical(34),TRUE);
    MoveWindow(settings_save,x+w-px(148),vertical(490),px(148),vertical(34),TRUE);
    int gap=px(4),tab_width=(w-gap*(LAUNCH_TAB_COUNT-1))/LAUNCH_TAB_COUNT;
    for(int i=0;i<LAUNCH_TAB_COUNT;i++){
        MoveWindow(settings_tabs[i],x+i*(tab_width+gap),vertical(198),tab_width,vertical(34),TRUE);
        ShowWindow(settings_tabs[i],settings_page?SW_SHOW:SW_HIDE);EnableWindow(settings_tabs[i],!child&&(settings_loaded||i==6));
    }
    for(int i=0;i<LAUNCH_SETTINGS_COUNT;i++){
        if(settings_loaded){char text[256];wchar_t visible[256];snprintf(text,sizeof text,"%s: %s",setting_label(i),setting_value(i,settings_codes[i]));settings_text(text,visible,256);SetWindowTextW(settings_rows[i],visible);}
        ShowWindow(settings_rows[i],SW_HIDE);
    }
    if(settings_page&&settings_tab==5){
        for(int i=0;i<BUILD_SETTINGS_COUNT;i++){
            HWND row=settings_rows[LOA_SETTINGS_COUNT+i];
            MoveWindow(row,x,vertical(244+i*43),w,vertical(38),TRUE);
            ShowWindow(row,SW_SHOW);EnableWindow(row,!child&&settings_loaded);
        }
    }
    if(settings_page&&settings_tab<4){
        for(int row=0;row<7;row++){
            int i=settings_tab_items[settings_tab][row];if(i<0)continue;
            int step=settings_tab==0?30:43;
            MoveWindow(settings_rows[i],x,vertical(244+row*step),w-(i==16?px(120):0),vertical(settings_tab==0?27:38),TRUE);
            ShowWindow(settings_rows[i],SW_SHOW);EnableWindow(settings_rows[i],!child&&settings_loaded&&!(i==3&&settings_codes[2]));
        }
    }
    for(int i=0;i<3;i++){
        int width=(w-px(16))/3;MoveWindow(preset_buttons[i],x+i*(width+px(8)),vertical(317),width,vertical(38),TRUE);
        ShowWindow(preset_buttons[i],settings_page&&settings_tab==3?SW_SHOW:SW_HIDE);EnableWindow(preset_buttons[i],!child&&settings_loaded);
    }
    for(int i=0;i<2;i++){
        MoveWindow(location_buttons[i],x,vertical(298+i*106),w,vertical(36),TRUE);
        ShowWindow(location_buttons[i],settings_page&&settings_tab==6?SW_SHOW:SW_HIDE);
        EnableWindow(location_buttons[i],!child&&!settings_dirty());
    }
    MoveWindow(controls_edit_button,x,vertical(429),w,vertical(32),TRUE);
    ShowWindow(controls_edit_button,settings_page&&settings_tab==4?SW_SHOW:SW_HIDE);
    EnableWindow(controls_edit_button,!child&&settings_loaded&&!settings_dirty());
    MoveWindow(texture_open_button,x+w-px(110),vertical(244),px(110),vertical(38),TRUE);
    ShowWindow(texture_open_button,settings_page&&settings_tab==2?SW_SHOW:SW_HIDE);EnableWindow(texture_open_button,!child);
}
static void settings_paint(HDC dc,int x,int width){
    RECT title={x,vertical(94),x+width,vertical(141)};label(dc,title_font,INK,title,L"Settings",DT_SINGLELINE|DT_VCENTER);
    if(settings_tab==4){
        wchar_t copy[4096];wcscpy(copy,settings_controls);wchar_t *current=copy;int y=247,row=0;
        while(current&&*current&&row<7){
            wchar_t *next=wcschr(current,L'\n');if(next)*next++=0;
            wchar_t *split=wcsstr(current,L"  ");
            if(split){
                *split=0;split++;while(*split==L' ')split++;
                RECT left={x+px(4),vertical(y),x+width/2,vertical(y+25)},right={x+width/2,vertical(y),x+width-px(4),vertical(y+25)};
                label(dc,font,MUTED,left,current,DT_SINGLELINE|DT_VCENTER);label(dc,font,INK,right,split,DT_SINGLELINE|DT_VCENTER|DT_RIGHT);y+=25;
            }else if(*current){
                RECT text={x+px(4),vertical(y),x+width-px(4),vertical(y+18)};
                label(dc,small_font,row==0?GOLD:MUTED,text,current,DT_SINGLELINE|DT_VCENTER);y+=row==0?23:16;
            }else y+=6;
            row++;current=next;
        }
    }
    if(settings_tab==3){
        RECT info={x,vertical(374),x+width,vertical(447)};
        label(dc,font,MUTED,info,L"Versions keep separate saves.\nJapanese voices and music stay unchanged.",DT_WORDBREAK);
    }
    if(settings_tab==5){
        RECT info={x,vertical(382),x+width,vertical(447)};
        label(dc,font,MUTED,info,L"Compiler jobs are a maximum. The memory cap applies to Windows build processes. HD processing also uses GPU memory.",DT_WORDBREAK);
    }
    if(settings_tab==6){
        const wchar_t *names[]={L"Original Japanese ISO",L"Existing game installation"};
        const wchar_t *paths[]={location_iso,location_game};
        for(int i=0;i<2;i++){
            int y=244+i*106;
            RECT name={x,vertical(y),x+width,vertical(y+20)},path={x,vertical(y+23),x+width,vertical(y+48)};
            label(dc,font,GOLD,name,names[i],DT_SINGLELINE|DT_VCENTER);
            label(dc,font,INK,path,paths[i][0]?paths[i]:L"Not selected",DT_SINGLELINE|DT_VCENTER|DT_PATH_ELLIPSIS|DT_NOPREFIX);
        }
    }
    const wchar_t *notes[]={L"FPS can also change live in F1. Movies keep their original timing.",L"Window resolution is used in windowed mode.",L"Custom folder uses textures.ini + PNGs; changing pack source needs a restart.",L"Presets keep the selected language.",L"F1 also has press-to-bind Controller and Mouse/Keyboard pages.",L"Setup reports peak committed memory in the launch log.",L"Select existing files. Nothing is moved or copied."};
    RECT foot={x,vertical(465),x+width,vertical(483)};label(dc,small_font,MUTED,foot,notes[settings_tab],DT_SINGLELINE|DT_VCENTER);
    RECT hint={x,vertical(534),x+width,vertical(554)};
    label(dc,small_font,MUTED,hint,settings_tab==6?L"The selected game's saves and settings will be used.":settings_tab==5?L"Build choices apply when setup next runs.":L"Graphics and language are also available in the in-game F1 menu.",DT_SINGLELINE|DT_VCENTER);
}
static int settings_draw_button(const DRAWITEMSTRUCT *item){
    int id=(int)item->CtlID;
    if(!((id>=ID_SETTINGS_TAB&&id<ID_SETTINGS_TAB+LAUNCH_TAB_COUNT)||(id>=ID_SETTING_ROW&&id<ID_SETTING_ROW+LAUNCH_SETTINGS_COUNT)||(id>=ID_PRESET&&id<ID_PRESET+3)||id==ID_SETTINGS_SAVE||id==ID_LOCATION_ISO||id==ID_LOCATION_GAME||id==ID_EDIT_CONTROLS))return 0;
    RECT r=item->rcItem;HDC dc=item->hDC;int disabled=(item->itemState&ODS_DISABLED)!=0,hover=hover_button==item->hwndItem;
    int selected=id>=ID_SETTINGS_TAB&&id<ID_SETTINGS_TAB+LAUNCH_TAB_COUNT&&id-ID_SETTINGS_TAB==settings_tab;
    int primary=selected||id==ID_SETTINGS_SAVE;fill(dc,r,BG);
    COLORREF fill_color=primary?(disabled?RGB(75,75,67):GOLD):hover?RGB(27,38,52):PANEL;
    box(dc,r,fill_color,primary?fill_color:EDGE,8);
    COLORREF color=disabled?RGB(113,124,139):primary?RGB(29,28,24):INK;
    if(id>=ID_SETTING_ROW&&id<ID_SETTING_ROW+LAUNCH_SETTINGS_COUNT){
        int index=id-ID_SETTING_ROW;wchar_t text[160];settings_text(setting_label(index),text,160);
        RECT left=r;left.left+=px(12);left.right=r.left+(r.right-r.left)*55/100;
        label(dc,font,color,left,text,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);
        RECT right=r;right.left=left.right;right.right-=px(12);settings_text(setting_value(index,settings_codes[index]),text,160);
        label(dc,font,disabled?MUTED:GOLD,right,text,DT_RIGHT|DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS);
    }else{
        wchar_t text[80];GetWindowTextW(item->hwndItem,text,80);label(dc,font,color,r,text,DT_CENTER|DT_SINGLELINE|DT_VCENTER);
    }
    if(item->itemState&ODS_FOCUS)focus_frame(dc,r,primary?RGB(145,119,70):MUTED);
    return 1;
}
static void settings_changed(void){
    set_status(settings_dirty()?L"Unsaved changes. Save to use these settings on your next launch.":L"These settings are shared with the in-game menu.",0);
    layout();RedrawWindow(main_window,NULL,NULL,RDW_INVALIDATE|RDW_ALLCHILDREN|RDW_UPDATENOW);
}
static void settings_change(int index,int direction){
    if(!settings_page||!settings_loaded||child||index<0||index>=LAUNCH_SETTINGS_COUNT)return;
    if(index==3&&settings_codes[2])return;
    int next=settings_codes[index]+direction;
    if(direction==0)next=(settings_codes[index]+1)%setting_length(index);
    if(next<0||next>=setting_length(index))return;
    settings_codes[index]=next;settings_changed();
}
static void settings_start(const wchar_t *python,wchar_t *command,int mode,const wchar_t *status){
    SECURITY_ATTRIBUTES security={sizeof security,NULL,TRUE};HANDLE write_pipe=NULL;
    if(!CreatePipe(&read_pipe,&write_pipe,&security,0)){set_status(L"Could not open the settings helper.",1);return;}
    SetHandleInformation(read_pipe,HANDLE_FLAG_INHERIT,0);
    HANDLE input=CreateFileW(L"NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&security,OPEN_EXISTING,0,NULL);
    STARTUPINFOW start={0};start.cb=sizeof start;start.dwFlags=STARTF_USESTDHANDLES;start.hStdInput=input;start.hStdOutput=write_pipe;start.hStdError=write_pipe;
    PROCESS_INFORMATION process={0};BOOL opened=CreateProcessW(python,command,NULL,NULL,TRUE,CREATE_NO_WINDOW,NULL,root,&start,&process);
    CloseHandle(write_pipe);if(input!=INVALID_HANDLE_VALUE)CloseHandle(input);
    if(!opened){CloseHandle(read_pipe);read_pipe=NULL;set_status(L"Could not load settings. Keep all launcher files together.",1);return;}
    child=process.hProcess;CloseHandle(process.hThread);child_mode=mode;settings_output_length=0;settings_output[0]=0;
    EnableWindow(play_button,FALSE);EnableWindow(safe_box,FALSE);
    set_status(status,0);layout();
}
static void settings_request(int save){
    wchar_t python[32768],script[32768],command[32768]={0};size_t used=0;
    swprintf(python,32768,L"%ls\\private\\tools\\python314\\python.exe",root);swprintf(script,32768,L"%ls\\tools\\launcher_locations.py",root);
    int ok=argument(command,32768,&used,python)&&argument(command,32768,&used,L"-u")&&argument(command,32768,&used,script)&&argument(command,32768,&used,L"--settings")&&argument(command,32768,&used,save?L"--save":L"--read");
    if(save){
        for(int i=0;i<LOA_SETTINGS_COUNT;i++){wchar_t code[16];swprintf(code,16,L"%d",settings_codes[i]);ok=ok&&argument(command,32768,&used,code);}
        wchar_t token[65];MultiByteToWideChar(CP_UTF8,0,settings_token,-1,token,65);ok=ok&&argument(command,32768,&used,L"--expected")&&argument(command,32768,&used,token);
        ok=ok&&argument(command,32768,&used,L"--build-codes");
        for(int i=LOA_SETTINGS_COUNT;i<LAUNCH_SETTINGS_COUNT;i++){wchar_t code[16];swprintf(code,16,L"%d",settings_codes[i]);ok=ok&&argument(command,32768,&used,code);}
    }
    ok=ok&&argument(command,32768,&used,L"--include-build");
    if(!ok){set_status(L"The settings command is too long.",1);return;}
    settings_start(python,command,save?2:1,save?L"Saving your settings...":L"Loading your saved settings...");
}
static void locations_request(int action){
    wchar_t python[32768],script[32768],command[32768]={0};size_t used=0;
    swprintf(python,32768,L"%ls\\private\\tools\\python314\\python.exe",root);swprintf(script,32768,L"%ls\\tools\\launcher_locations.py",root);
    const wchar_t *actions[]={L"read",L"iso",L"game"};
    int ok=argument(command,32768,&used,python)&&argument(command,32768,&used,L"-u")&&argument(command,32768,&used,script)&&argument(command,32768,&used,actions[action]);
    if(!ok){set_status(L"The location command is too long.",1);return;}
    settings_start(python,command,3+action,action==1?L"Select your ISO. Its full SHA256 will be checked before saving.":action==2?L"Select the existing game folder. Nothing will be moved.":L"Reading your saved file locations...");
}
static void controls_request(void){
    wchar_t python[32768],script[32768],command[32768]={0};size_t used=0;
    swprintf(python,32768,L"%ls\\private\\tools\\python314\\python.exe",root);swprintf(script,32768,L"%ls\\tools\\launcher_locations.py",root);
    int ok=argument(command,32768,&used,python)&&argument(command,32768,&used,L"-u")&&argument(command,32768,&used,script)&&argument(command,32768,&used,L"--settings")&&argument(command,32768,&used,L"--edit-controls")&&argument(command,32768,&used,L"--include-build");
    if(!ok){set_status(L"The controller editor command is too long.",1);return;}
    settings_start(python,command,6,L"Edit your controller bindings in the controller window.");
}
static int locations_line(const char **cursor,wchar_t *out,int capacity){
    const char *end=strchr(*cursor,'\n');if(!end)return 0;
    int bytes=(int)(end-*cursor);if(bytes&&(*cursor)[bytes-1]=='\r')bytes--;
    if(!bytes)out[0]=0;
    else{int count=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,*cursor,bytes,out,capacity-1);if(!count)return 0;out[count]=0;}
    *cursor=end+1;return 1;
}
static int locations_parse(const char *packet,wchar_t *game,wchar_t *iso,wchar_t *message){
    wchar_t version[32];
    return locations_line(&packet,version,32)&&!wcscmp(version,L"LOA_LOCATIONS 1")&&
        locations_line(&packet,game,32768)&&game[0]&&locations_line(&packet,iso,32768)&&locations_line(&packet,message,1024)&&!*packet;
}
static int settings_parse(const char *packet,int parsed[LAUNCH_SETTINGS_COUNT],char token[65],const char **controls){
    int end=0;
    int count=sscanf(packet,"LOA_SETTINGS 1 %64s%n",token,&end);
    if(count!=1)return 0;
    int valid_token=!strcmp(token,"missing")||(strlen(token)==64&&strspn(token,"0123456789abcdef")==64);
    if(!valid_token)return 0;
    const char *cursor=packet+end;
    for(int i=0;i<LOA_SETTINGS_COUNT;i++) {
        while(*cursor==' '||*cursor=='\t')cursor++;
        if(*cursor<'0'||*cursor>'9')return 0;
        unsigned value=0;
        do {value=value*10u+(unsigned)(*cursor++-'0');if(value>64)return 0;}while(*cursor>='0'&&*cursor<='9');
        parsed[i]=(int)value;
    }
    while(*cursor==' '||*cursor=='\t'||*cursor=='\r')cursor++;
    if(*cursor!='\n')return 0;end=(int)(cursor-packet);
    const char *build=strchr(packet+end,'\n');
    if(!build||sscanf(build+1,"LOA_BUILD %d %d %d",&parsed[LOA_SETTINGS_COUNT],&parsed[LOA_SETTINGS_COUNT+1],&parsed[LOA_SETTINGS_COUNT+2])!=3)return 0;
    for(int i=0;i<LAUNCH_SETTINGS_COUNT;i++)if(parsed[i]<0||parsed[i]>=setting_length(i))return 0;
    const char *text=strchr(build+1,'\n');*controls=text?text+1:"";
    return 1;
}
static void settings_finish(DWORD code){
    int operation=child_mode;child_mode=0;int parsed[LAUNCH_SETTINGS_COUNT];char token[65]={0};const char *controls;
    EnableWindow(play_button,TRUE);EnableWindow(safe_box,TRUE);
    if(operation>=3&&operation<=5){
        wchar_t game[32768],iso[32768],message[1024];
        if(code||!locations_parse(settings_output,game,iso,message)){
            wchar_t error[2048];settings_text(settings_output,error,2048);set_status(error[0]?error:L"Could not read locations. Your previous selection is kept.",1);
        }else{
            wcscpy(location_game,game);wcscpy(location_iso,iso);
            set_status(message[0]?message:L"Choose the original ISO or an existing game installation folder.",0);
            if(operation==5){settings_loaded=0;settings_request(0);}
        }
        layout();RedrawWindow(main_window,NULL,NULL,RDW_INVALIDATE|RDW_ALLCHILDREN|RDW_UPDATENOW);return;
    }
    if(code||!settings_parse(settings_output,parsed,token,&controls)){
        settings_loaded=0;wchar_t error[2048];settings_text(settings_output,error,2048);set_status(error[0]?error:L"Settings could not be read. No changes were saved.",1);
    }else{
        memcpy(settings_codes,parsed,sizeof parsed);memcpy(settings_saved,parsed,sizeof parsed);strcpy(settings_token,token);settings_loaded=1;
        settings_text(controls,settings_controls,4096);
        set_status(operation==6?L"Controller editor closed. Saved bindings apply on your next launch.":operation==2?L"Settings saved. They will be used the next time you launch.":L"Change options with Left / Right or select a row to cycle.",0);
    }
    layout();RedrawWindow(main_window,NULL,NULL,RDW_INVALIDATE|RDW_ALLCHILDREN|RDW_UPDATENOW);
}
static int settings_command(int id){
    if(id==ID_SETTINGS){
        if(!child){settings_page=1;settings_tab=0;settings_loaded=0;expanded=0;layout();settings_request(0);}return 1;
    }
    if(!settings_page)return 0;
    if(id==ID_TEXTURE_OPEN&&!child) {
        wchar_t path[32768];swprintf(path,32768,L"%ls\\private\\custom-textures",root);
        DWORD attrs=GetFileAttributesW(path);if(attrs==INVALID_FILE_ATTRIBUTES&&CreateDirectoryW(path,NULL))attrs=GetFileAttributesW(path);
        if(attrs!=INVALID_FILE_ATTRIBUTES&&(attrs&FILE_ATTRIBUTE_DIRECTORY)) {
            if((INT_PTR)ShellExecuteW(main_window,L"open",path,NULL,NULL,SW_SHOWNORMAL)<=32)set_status(L"Windows could not open the custom texture folder.",1);
        } else set_status(L"The custom texture folder could not be created.",1);
        return 1;
    }
    if(id==ID_SETTINGS_BACK){
        if(!child){memcpy(settings_codes,settings_saved,sizeof settings_codes);settings_page=0;set_status(L"Game files will be checked before launch.",0);layout();RedrawWindow(main_window,NULL,NULL,RDW_INVALIDATE|RDW_ALLCHILDREN|RDW_UPDATENOW);SetFocus(play_button);}return 1;
    }
    if(id==ID_SETTINGS_SAVE){if(!child&&settings_dirty())settings_request(1);return 1;}
    if(id>=ID_SETTINGS_TAB&&id<ID_SETTINGS_TAB+LAUNCH_TAB_COUNT){if(!child&&(settings_loaded||id==ID_SETTINGS_TAB+6)){settings_tab=id-ID_SETTINGS_TAB;if(settings_tab==6)locations_request(0);layout();RedrawWindow(main_window,NULL,NULL,RDW_INVALIDATE|RDW_ALLCHILDREN|RDW_UPDATENOW);}return 1;}
    if(id==ID_LOCATION_ISO||id==ID_LOCATION_GAME){if(!child&&settings_tab==6&&!settings_dirty())locations_request(id==ID_LOCATION_ISO?1:2);return 1;}
    if(id==ID_EDIT_CONTROLS){if(!child&&settings_tab==4&&settings_loaded&&!settings_dirty())controls_request();return 1;}
    if(id>=ID_SETTING_ROW&&id<ID_SETTING_ROW+LAUNCH_SETTINGS_COUNT){if(IsWindowVisible(settings_rows[id-ID_SETTING_ROW]))settings_change(id-ID_SETTING_ROW,0);return 1;}
    if(id>=ID_PRESET&&id<ID_PRESET+3){if(!child&&settings_loaded&&settings_tab==3){loa_settings_preset(settings_codes,id-ID_PRESET);settings_changed();}return 1;}
    return 0;
}

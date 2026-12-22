#ifndef VICELAN_SOCIAL25
#define VICELAN_SOCIAL25
/* Kerosene tick and ViceHook keyboard events. Capture only explicit drafts.
   No idle input polling. Check only a held Backspace in an active draft. */
typedef void (*Key25)(uint32_t,uint16_t,uint8_t,int,int,int,int);
static void (*key_unreg25)(Key25),(*key_reg251)(Key25);
static int keys_active251;
static void (*block_key25)(int);
static int (*to_text25)(uint32_t,char*,int);
static uint64_t since25,commands_until254;
static uint32_t sid25;
static char draft25[DRAFT253+1];
static int typing25,enter25,hotkey25=1,draft_len25,invalid25;
/* ViceHook builds differ in forwarding WM_KEYDOWN repeats. Start only on
   the local down edge. Repeating needs the game in the foreground and
   the same key still physically held. Never synthesize input. */
static int16_t (*back_state258)(int);
static uint64_t back_start258,back_tick258,back_due258;
static void back_reset258(void){back_start258=back_tick258=back_due258=0;}
static void erase258(void){
    if(draft_len25)draft25[--draft_len25]=0;
    if(!draft_len25)back_reset258();
    invalid25=0;
}
static void back_repeat258(uint64_t now){
    if(!back_due258)return;
    uint32_t pid=0;
    HANDLE h=foreground25?foreground25():0;
    if(!typing25||enter25||!draft_len25||now<back_tick258||now-back_tick258>250||
       !h||!window_pid25||!window_pid25(h,&pid)||pid!=GetCurrentProcessId()||
       !back_state258||!(back_state258(8)&0x8000)){
        back_reset258();return;
    }
    back_tick258=now;
    if(now<back_due258)return;
    uint64_t age=now-back_start258;
    unsigned delay=age<850?64:age<1600?35:24;
    /* At most two characters even if the render thread fell behind. */
    erase258();
    if(back_due258&&now-back_due258>=delay)erase258();
    if(back_due258){
        back_due258+=delay;
        if(back_due258<=now)back_due258=now+delay;
    }
}
static void cancel25(void){
    back_reset258();
    for(int i=0;i<draft_len25;i++)draft25[i]=0;
    typing25=enter25=draft_len25=invalid25=0;
}
static int online25(void){
    return block&&block->magic==MAGIC&&!block->cmd&&(block->state==4||block->state==8);
}
static int chat_shortcut256(void){
    return hotkey25&&key_reg251&&key_unreg25;
}
static int available25(void){
    return online25()&&!busy253();
}
static void key25(uint32_t key,uint16_t repeat,uint8_t scan,int extended,int alt,int wasDown,int up){
    (void)repeat;(void)scan;(void)extended;
    if((key==8&&up)||(!up&&key!=8)||alt)back_reset258();
    if(up||!hotkey25||!online25()||block->menu_open||alt||enter25||key>0xfe)return;
    if(!typing25){
        if(key!='T'||wasDown||!available25())return;
        if(!draw_text||!draw_rect||!to_text25||!block_key25){
            __atomic_store_n(&block->chat_cmd,6,__ATOMIC_RELEASE);return;
        }
        cancel25();typing25=1;block_key25(84);return;
    }
    block_key25((int)key);
    if(key==27){cancel25();return;}
    if(key==8){
        int timed=back_state258&&foreground25&&window_pid25;
        if(wasDown&&timed)return;
        erase258();
        if(timed&&draft_len25){
            back_start258=back_tick258=GetTickCount64();
            back_due258=back_start258+310;
        }
        return;
    }
    if(wasDown)return;
    if(key==13){enter25=1;return;}
    if(key<32)return;
    char text[12]={0};int n=to_text25(key,text,12);
    if(n<=0)return;
    char x=text[0];
    if(n!=1||x<32||x>126||x=='~'||x=='<'||x=='>'||x=='&'||draft_len25>=DRAFT253){invalid25=1;return;}
    draft25[draft_len25++]=x;draft25[draft_len25]=0;invalid25=0;
}
static void social_init25(HANDLE h){
    key_reg251=GetProcAddress(h,"keyboardHandlerRegister");
    key_unreg25=GetProcAddress(h,"keyboardHandlerUnregister");
    to_text25=GetProcAddress(h,"keyToText");block_key25=GetProcAddress(h,"blockGameKey");
    tag_import25(h);
    HANDLE win=GetModuleHandleA("user32.dll");
    back_state258=win?GetProcAddress(win,"GetAsyncKeyState"):0;
}
static void listen251(int active){
    if(active==keys_active251||!key_reg251||!key_unreg25)return;
    if(active)key_reg251(key25);else key_unreg25(key25);
    keys_active251=active;
}
static void social_stop25(void){
    listen251(0);key_reg251=0;back_state258=0;
    key_unreg25=0;commands_until254=since25=sid25=0;cancel25();forget253();
}
static void hotkey_toggle25(void*u,int32_t on){(void)u;hotkey25=!!on;if(!on)cancel25();}
static void duration25(void*u,char*out,uint32_t cap){
    (void)u;uint64_t now=GetTickCount64();
    if(!online25()||!since25||now<since25){copy(out,cap,"--:--:--");return;}
    uint32_t s=(uint32_t)((now-since25)/1000);
    char b[28]="",v[12],mmss[16];clock_format(mmss,s%3600);
    if(s<36000)cat(b,sizeof(b),"0");
    decimal(v,s/3600);cat(b,sizeof(b),v);cat(b,sizeof(b),mmss+2);copy(out,cap,b);
}
static void message25(void*u,char*out,uint32_t cap){
    uint32_t i=(uint32_t)(uintptr_t)u;
    if(!online25()||i>=6){copy(out,cap,"--");return;}
    uint32_t seq=__atomic_load_n(&block->history_seq25,__ATOMIC_ACQUIRE);
    if(!(seq&1)&&i<block->history_count25){
        shared_text(out,cap,block->history25[i],112);
        __atomic_thread_fence(__ATOMIC_ACQUIRE);
        if(seq==block->history_seq25)return;
    }
    copy(out,cap,"--");
}
/* 756 is published by the local runner, independent of server logging.
   Never assume logging is enabled before the runner has joined. */
static uint32_t report_mode258(void){
    if(!online25())return 2;
    uint32_t mode=__atomic_load_n(&block->reserved25,__ATOMIC_ACQUIRE);
    return mode<2?mode:2;
}
static void logging253(void*u,char*out,uint32_t cap){
    (void)u;
    uint32_t mode=report_mode258();
    copy(out,cap,mode==2?"Off | Tools/PC-Logging.cmd":mode?"Off | /log on":"On | /log off");
}
static void world_info25(void*u){(void)u;typed_chat(0,"/world");}
static void world_action25(void*u){if(u)typed_chat(0,(const char*)u);}
static void time_input25(void*u,const char*text){
    (void)u;
    if(!text)return;
    unsigned n=0;while(n<=8&&text[n])n++;
    if(n<5||n>8||text[2]!=':'){
        if(notify)notify(api_context,"ViceLAN | Use HH:MM or HH:MM 0-60");
        return;
    }
    char cmd[24]="/time ";cat(cmd,sizeof(cmd),text);typed_chat(0,cmd);
}
static void world_items25(const Api*a,void*c,Menu m){
    Menu w=0;
    if(a->add_link){
        typedef Item(*Link25)(void*,Menu,const char*,const char*,Menu);
        Menu h=a->menu_create(c,"Time and weather");
        if(h&&((Link25)a->add_link)(c,m,"Time and weather","Shared LAN settings. The PS5 host can lock changes.",h))w=h;
    }
    if(!w){
        a->add_action(c,m,"Time and weather","Show settings. Chat /time 18:30 or /weather rain.",world_info25,0);
        return;
    }
    a->add_info(c,w,"PC time","Current in-game time on this PC.",pc_clock_text,0);
    a->add_info(c,w,"PC weather","Current weather on this PC. Live codes are unnamed presets.",pc_weather_text258,0);
    a->add_info(c,w,"LAN time","Clock received from the server.",clock_text,0);
    a->add_info(c,w,"LAN weather","Weather received from the server.",weather_text,0);
    a->add_info(c,w,"Time sync","Matched within 3 game seconds. Tracking allows normal clock drift.",world_state_text258,0);
    a->add_info(c,w,"Weather sync","Matched when both local weather readings agree with the LAN preset.",world_state_text258,(void*)1);
    a->add_info(c,w,"Last time update","Last time change observed on this PC in this session.",world_last_text258,0);
    a->add_info(c,w,"Last weather update","Last weather change observed on this PC in this session.",world_last_text258,(void*)1);
    a->add_action(c,w,"Show session settings","Ask the server for time, weather and host permissions.",world_info25,0);
    if(a->size>=offsetof(Api,add_text_input)+sizeof(a->add_text_input)&&a->add_text_input)
        a->add_text_input(c,w,"Set time","HH:MM for natural time, or append speed 0-60. Zero holds time.","Time (HH:MM)","",time_input25,0);
    a->add_action(c,w,"Natural clock","Follow the PC game clock.",world_action25,"/time auto");
    a->add_action(c,w,"Morning","07:00, then natural progression.",world_action25,"/time 07:00");
    a->add_action(c,w,"Sunset","18:30, then natural progression.",world_action25,"/time 18:30");
    a->add_action(c,w,"Night","23:00, then natural progression.",world_action25,"/time 23:00");
    a->add_action(c,w,"Automatic weather","Follow the PS5 weather report.",world_action25,"/weather auto");
    a->add_action(c,w,"Clear sky","Set shared weather.",world_action25,"/weather clear");
    a->add_action(c,w,"Sunny","Set shared weather.",world_action25,"/weather sunny");
    a->add_action(c,w,"Clouds","Set shared weather.",world_action25,"/weather clouds");
    a->add_action(c,w,"Rain","Set shared weather.",world_action25,"/weather rain");
    a->add_action(c,w,"Drizzle","Set shared weather.",world_action25,"/weather drizzle");
    a->add_action(c,w,"Showers","Set shared weather.",world_action25,"/weather showers");
    a->add_action(c,w,"Heavy rain","Set shared weather.",world_action25,"/weather heavy");
    a->add_action(c,w,"Misty","Set shared weather.",world_action25,"/weather misty");
    a->add_action(c,w,"Thunderstorm","Set shared weather.",world_action25,"/weather storm");
}
/* Only the local runner raises this flag for an explicit help command.
   Do not parse received chat, register keys or enable the regular HUD here. */
static void commands_tick254(uint32_t flags){
    if(typing25){commands_until254=0;return;}
    if(flags&3){commands_until254=0;return;}
    if(__atomic_load_n(&block->commands254,__ATOMIC_ACQUIRE)==1){
        __atomic_store_n(&block->commands254,0,__ATOMIC_RELEASE);
        if(draw_rect&&draw_text)commands_until254=GetTickCount64()+8000;
    }
    if(!commands_until254)return;
    if(!draw_rect||!draw_text||GetTickCount64()>=commands_until254){commands_until254=0;return;}
    hud_flags252|=CHAT_DRAW252;
    draw_rect(.036f,.215f,.365f,.244f,0x101824ED);
    draw_rect(.036f,.215f,.003f,.244f,0x7CE6DFFF);
    draw_text("ViceLAN   |   Commands",.049f,.229f,.017f,0x7CE6DFFF,0);
    static const char* const lines[]={
        "/tp player   Both on foot, 5 to 750 m",
        "/marker   Toggle all player blips",
        "/log on   /log off   Local chat report",
        "/world   Check time and permissions",
        "/time 18:30   /time auto   /weather rain",
        "More in the ViceLAN Commands menu"
    };
    for(unsigned i=0;i<sizeof(lines)/sizeof(lines[0]);i++)
        draw_text(i==2&&report_mode258()==2?"/log   PC logs off  |  Tools/PC-Logging.cmd":lines[i],
                  .049f,.266f+.029f*i,.014f,i==5?0x7CE6DFFF:0xF4FAFFFF,0);
}
static void social_tick25(void){
    if(!online25()){listen251(0);commands_until254=since25=sid25=0;cancel25();forget253();return;}
    advance253();
    listen251(hotkey25);
    uint32_t flags=ui_flags251;
    if(typing25&&((flags&3)||block->menu_open||!hotkey25))cancel25();
    int new_session=!since25||sid25!=block->session;
    int tags=(tag_enabled25||group_enabled251)&&!(flags&3);
    uint64_t now=new_session||typing25||tags?GetTickCount64():0;
    if(new_session){
        commands_until254=0;since25=now;sid25=block->session;cancel25();
        camera_ready251=0;tag_sample_at251=0;
    }
    commands_tick254(flags);
    publish_option252(&block->tag_status25,tags?(uint32_t)tag_draw25(now):4u);
    if(!typing25)return;
    if(!available25()){cancel25();return;}
    if(enter25){
        if(draft_len25)typed_chat(0,draft25);
        cancel25();return;
    }
    if(!block_key25||!draw_rect||!draw_text){cancel25();return;}
    back_repeat258(now);
    /* Keep movement and common shortcuts from firing while typing.
       The handler also consumes each individual key as it arrives. */
    for(int i='A';i<='Z';i++)block_key25(i);
    for(int i='0';i<='9';i++)block_key25(i);
    block_key25(32);block_key25(13);block_key25(8);block_key25(27);
    char line[64]="";copy(line,sizeof(line),draft25+(draft_len25>52?draft_len25-52:0));
    if(now%1000<600)cat(line,sizeof(line),"_");
    hud_flags252|=CHAT_DRAW252;
    draw_rect(.036f,.722f,.48f,.087f,0x0C1626F0);
    draw_rect(.036f,.722f,.003f,.087f,0x7CE6DFFF);
    char help[96]="LAN CHAT   ";
    char count[12];decimal(count,(uint32_t)draft_len25);
    cat(help,sizeof(help),count);cat(help,sizeof(help),"/224   ENTER send  ESC cancel   ");
    uint32_t report=report_mode258();
    cat(help,sizeof(help),report==2?"PC logs off":report?"Chat log off":"Log on  /log off");
    draw_text(invalid25?"LAN CHAT   |   Plain text, max 224   |   No < > & ~":help,.049f,.731f,.015f,invalid25?0xffbe83ff:0x7CE6DFFF,0);
    draw_text(line,.049f,.762f,.019f,0xF4FAFFFF,0);
}
static Menu page254(const Api*a,void*c,Menu m,const char*label,const char*desc){
    if(a->add_link){
        typedef Item(*Link25)(void*,Menu,const char*,const char*,Menu);
        Menu h=a->menu_create(c,label);
        if(h&&((Link25)a->add_link)(c,m,label,desc,h))return h;
    }
    return m;
}
/* Read-only list. Browsing examples must never teleport or change a
   player's shared world. Actual actions remain on their gameplay pages. */
typedef struct { const char *label,*summary,*details; } Command254;
static const char log_on258[]="Save new messages";
static const Command254 commands254[]={
    {"/commands","Quick guide","Open a short guide in game. /help and /? also work."},
    {"/marker","Player blips","Toggle all player blips on your map. Use /marker on or /marker off to choose explicitly."},
    {"/tp player","Both on foot","5 to 750 m. PS5 walks 2 m on level ground, then both stand still. /tp also works."},
    {"/log","Chat report status","Check whether this PC saves chat in its local report."},
    {"/log on",log_on258,"To save new messages, first enable PC reports with Tools/PC-Logging.cmd and restart the game."},
    {"/log off","Stop saving","Exclude new messages from PC reports. In-game chat remains available."},
    {"/world","World settings","Check time, weather and permissions for the linked PS5 and PC. Changes may be locked."},
    {"/time 18:30","Set time","Use HH:MM to set the clock for your pair. Example: /time 07:00."},
    {"/time 18:30 0","Hold time","Append a speed from 0 to 60. Zero freezes the clock. Example: /time 07:00 10."},
    {"/time auto","Natural clock","Return to the automatic clock for the linked pair."},
    {"/weather rain","Set weather","Choose clear, sunny, clouds, rain, drizzle, showers, storm, heavy or misty."},
    {"/weather auto","Live weather","Follow the linked PS5 weather again."}
};
static void command_summary254(void*u,char*out,uint32_t cap){
    copy(out,cap,u==log_on258&&report_mode258()==2?"Requires Tools/PC-Logging.cmd":(const char*)u);
}
static void command_items254(const Api*a,void*c,Menu m){
    Menu page=page254(a,c,m,"Commands","Type these in chat with T or Send message. Select a row to read its usage.");
    for(unsigned i=0;i<sizeof(commands254)/sizeof(commands254[0]);i++){
        const Command254 *cmd=&commands254[i];
        a->add_info(c,page,cmd->label,cmd->details,command_summary254,(void*)cmd->summary);
    }
}
/* A receiver confirmation only indicates a local map marker handle, not a
   3D replica. HUD and floating name tags are separate, optional settings. */
static void blip_text256(void*u,char*out,uint32_t cap){
    (void)u;
    if(!online25()){copy(out,cap,"On by default");return;}
    uint32_t v=__atomic_load_n(&block->blips256,__ATOMIC_ACQUIRE);
    if(!(v&128u)){copy(out,cap,"Waiting");return;}
    if(!(v&64u)){copy(out,cap,"Off");return;}
    if(v&32u){copy(out,cap,"Map unavailable");return;}
    char line[48]="On | ",count[12];
    decimal(count,v&7u);cat(line,sizeof(line),count);
    cat(line,sizeof(line),(v&16u)?" active | Retrying":" active");
    copy(out,cap,line);
}
static void social_items25(const Api*a,void*c,Menu m){
    command_items254(a,c,m);
    Menu hist=page254(a,c,m,"Chat history","Recent messages and delivery status.");
    a->add_info(c,hist,"Chat status","Delivery status of your last message.",chat_status,0);
    a->add_action(c,hist,"Retry last message","Retry after a timeout.",quick_chat,(void*)4);
    static const char*labels[6]={"Latest","Previous","3","4","5","6"};
    for(unsigned i=0;i<6;i++)a->add_info(c,hist,labels[i],"Recent messages in this session.",message25,(void*)(uintptr_t)i);
    a->add_info(c,hist,"Local chat report","Off by default. To enable PC reports, run Tools/PC-Logging.cmd and restart. In-game history works without files.",logging253,0);
    world_items25(a,c,m);
    Menu session=page254(a,c,m,"Session","Players, connection and teleport.");
    a->add_info(c,session,"Activity","Latest connection, vehicle or player update.",activity_text256,0);
    a->add_info(c,session,"Session time","Time since joining.",duration25,0);
    a->add_info(c,session,"PCs","PCs in this LAN group.",group_slots251,0);
    a->add_info(c,session,"Consoles","Consoles in this LAN group.",group_slots251,(void*)1);
    a->add_info(c,session,"Other players","Nearby players and vehicles. Tracking includes players loading, sharing seats or out of range.",extra_info255,0);
    a->add_info(c,session,"Linked player","Share seats in selected cars with this player only. Extra cars are for display.",remote_text,0);
    a->add_info(c,session,"Player blips","Local map markers for all other players with a recent position. Separate from name tags.",blip_text256,0);
    a->add_action(c,session,"Show or hide player blips","Blips are on when you join. Use /marker on or /marker off in chat.",world_action25,"/marker");
    a->add_action(c,session,"Teleport to player","Both on foot, 5 to 750 m. PS5 walks 2 m on level ground, then both stop.",world_action25,"/tp player");
    a->add_info(c,session,"Latency","Round-trip time to the linked player.",ping_text,0);
    a->add_info(c,session,"Vehicle","Vehicle and seat status.",vehicle_text,0);
    if(a->add_toggle){
        Menu prefs=page254(a,c,m,"Preferences","Chat key, labels, display and shared world.");
        typedef Item(*Toggle25)(void*,Menu,const char*,const char*,int32_t,void(*)(void*,int32_t),void*);
        Toggle25 toggle=(Toggle25)a->add_toggle;
        toggle(c,prefs,"T to chat","Press T to type. Hold Backspace to erase faster. Enter sends and Esc cancels.",1,hotkey_toggle25,0);
        toggle(c,prefs,"Show ViceLAN HUD","Show status, latency and session time.",0,toggle_hud,0);
        toggle(c,prefs,"Group labels","Show other players and distance.",0,group_toggle251,0);
        toggle(c,prefs,"Show PS5 name tag","Show the linked player's name above them.",0,tag_toggle25,0);
        toggle(c,prefs,"Follow host time","Follow shared time changes.",1,toggle_clock,0);
        toggle(c,prefs,"Follow host weather","Apply the host's weather locally.",1,toggle_weather,0);
    }
    a->add_info(c,m,"Crossplay","PS5 / PC private LAN",build_text,0);
    a->add_info(c,m,"Credits","Thanks to the modding and homebrew scene.",author_text,0);
}
#endif

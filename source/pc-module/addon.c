/* ViceLAN 08B, Kerosene API 1.1 prefix, x64 only.
 * ABI reference: https://github.com/ACDevkit/Kerosene/blob/main/include/kerosene_addon.h
 * Kerosene API by NaVAWU / ACDevkit contributors (MIT). No game hooks in this addon.
 * All callbacks nonblocking; network runs in the separate local runner. */
#include <stdint.h>
#define VICELAN_VERSION "v0.4.0"
#include <stddef.h>
#define EXPORT __declspec(dllexport)
typedef void* HANDLE;
#define IMP __declspec(dllimport)
IMP HANDLE __stdcall OpenFileMappingA(uint32_t,int,const char*);
IMP void* __stdcall MapViewOfFile(HANDLE,uint32_t,uint32_t,uint32_t,uint64_t);
IMP int __stdcall UnmapViewOfFile(const void*);
IMP int __stdcall CloseHandle(HANDLE);
IMP uint64_t __stdcall GetTickCount64(void);
IMP HANDLE __stdcall GetModuleHandleA(const char*);
IMP void* __stdcall GetProcAddress(HANDLE,const char*);
IMP uint32_t __stdcall GetCurrentProcessId(void);
int _fltused=0;
IMP uint32_t __stdcall GetModuleFileNameW(HANDLE,uint16_t*,uint32_t);
typedef struct {uint32_t cb;uint16_t *reserved,*desktop,*title;uint32_t x,y,xsize,ysize,xchars,ychars,fill,flags;uint16_t show,cbreserved;void *reserved2;HANDLE in,out,err;} Startup;
typedef struct {HANDLE process,thread;uint32_t pid,tid;} Process;
IMP int __stdcall CreateProcessW(const uint16_t*,uint16_t*,void*,void*,int,uint32_t,void*,const uint16_t*,Startup*,Process*);
#include "timing251.h"
_Static_assert(sizeof(Startup)==104,"STARTUPINFO x64");
static uint16_t root[1024],exe[1024],line[2304];
static int append16(uint16_t *dst,uint32_t cap,uint32_t *n,const uint16_t *s){while(*s){if(*n+1>=cap)return 0;dst[(*n)++]=*s++;}dst[*n]=0;return 1;}
static int append8(uint16_t *dst,uint32_t cap,uint32_t *n,const char *s){while(*s){if(*n+1>=cap)return 0;dst[(*n)++]=(uint16_t)(unsigned char)*s++;}dst[*n]=0;return 1;}
static void decimal(char *dst,uint32_t n){char rev[11];uint32_t i=0,j=0;do{rev[i++]=(char)('0'+n%10);n/=10;}while(n);while(i)dst[j++]=rev[--i];dst[j]=0;}
static int launch(void){HANDLE h=GetModuleHandleA("ViceLAN-08B-Menu.asi");if(!h)return 0;uint32_t n=GetModuleFileNameW(h,root,1024);if(!n||n>=1000)return 0;while(n&&root[n-1]!=92)n--;if(!n)return 0;root[n]=0;if(!append8(root,1024,&n,"..\\ViceLAN-08B"))return 0;
 uint32_t k=0,l=0;if(!append16(exe,1024,&k,root)||!append8(exe,1024,&k,"\\.venv\\Scripts\\pythonw.exe"))return 0;
 if(!append8(line,2304,&l,"\"")||!append16(line,2304,&l,exe)||!append8(line,2304,&l,"\" -B \"")||!append16(line,2304,&l,root)||!append8(line,2304,&l,"\\runner.py\""))return 0;
 char pid[12];decimal(pid,GetCurrentProcessId());if(!append8(line,2304,&l," ")||!append8(line,2304,&l,pid))return 0;
 Startup si={0};Process pi={0};si.cb=sizeof(si);if(!CreateProcessW(exe,line,0,0,0,0x08000000,0,root,&si,&pi))return 0;CloseHandle(pi.thread);CloseHandle(pi.process);return 1;}


/* The first Python startup blocked a Kerosene action for 38.8 ms.
   Only build the local command and call CreateProcessW from a worker. It
   never touches the menu, native game functions or mapped control block.
   Own a temporary module reference until the worker has completely exited. */
typedef uint32_t (*LaunchEntry251)(void*);
typedef void (*ExitWorker251)(HANDLE,uint32_t);
static struct {HANDLE module; ExitWorker251 finish;} launch_job251;
enum {LAUNCH_NONE251,LAUNCH_BUSY251,LAUNCH_OK251,LAUNCH_FAIL251};
static uint32_t launch_state251;
static uint32_t launch_worker251(void* unused){
    (void)unused;
    HANDLE module=launch_job251.module;
    ExitWorker251 finish=launch_job251.finish;
    int ok=launch();
    __atomic_store_n(&launch_state251,ok?LAUNCH_OK251:LAUNCH_FAIL251,__ATOMIC_RELEASE);
    finish(module,0);
    return 0; /* only reached by unit test doubles */
}
static int start_worker251(void){
    if(__atomic_load_n(&launch_state251,__ATOMIC_ACQUIRE)==LAUNCH_BUSY251)return 1;
    HANDLE k=GetModuleHandleA("kernel32.dll"),module=0;
    if(!k)return 0;
    int (*hold)(uint32_t,const char*,HANDLE*)=GetProcAddress(k,"GetModuleHandleExA");
    int (*drop)(HANDLE)=GetProcAddress(k,"FreeLibrary");
    ExitWorker251 finish=GetProcAddress(k,"FreeLibraryAndExitThread");
    HANDLE (*start)(void*,uint64_t,LaunchEntry251,void*,uint32_t,uint32_t*)=GetProcAddress(k,"CreateThread");
    /* FROM_ADDRESS, without UNCHANGED_REFCOUNT. Never call this in DllMain. */
    if(!hold||!drop||!finish||!start||!hold(4,(const char*)root,&module))return 0;
    launch_job251.module=module;launch_job251.finish=finish;
    __atomic_store_n(&launch_state251,LAUNCH_BUSY251,__ATOMIC_RELEASE);
    HANDLE job=start(0,0,launch_worker251,0,0,0);
    if(!job){
        __atomic_store_n(&launch_state251,LAUNCH_NONE251,__ATOMIC_RELEASE);
        drop(module);return 0;
    }
    CloseHandle(job);return 1;
}

typedef uint32_t Menu,Item;
typedef void(*Tick)(void*,double); typedef void(*Action)(void*); typedef void(*Text)(void*,char*,uint32_t);
typedef struct {uint32_t size,major,minor,flags;char id[65],name[97],version[33];} Info;
/* Only fields through add_info are used. Unused x64 pointer slots preserved. */
typedef struct {
 uint32_t size,major,minor,reason,kmajor,kminor,kpatch,build;
 const char *version;void *context;
 int32_t(*register_tick)(void*,Tick,void*);
 void *unregister_addon,*post_job;
 Menu(*menu_create)(void*,const char*);void *menu_set_visible;
 Item(*add_action)(void*,Menu,const char*,const char*,Action,void*);
 void *add_toggle,*add_int,*add_float,*add_list,*add_link;
 Item(*add_info)(void*,Menu,const char*,const char*,Text,void*);
 void *set_label,*set_badge,*set_toggle,*set_int,*set_float,*set_list,*remove;
 void(*notify)(void*,const char*);void *log,*subscribe,*unsubscribe,*menu_clear,*item_visible,*item_description,*get_data_dir;
 uint32_t(*get_state)(void*);
 void *add_data,*add_location,*add_header;
 Item(*add_text_input)(void*,Menu,const char*,const char*,const char*,const char*,void(*)(void*,const char*),void*);
 int32_t(*set_text)(void*,Item,const char*);
} Api;
_Static_assert(offsetof(Api,add_info)==136,"API x64 prefix");
_Static_assert(offsetof(Api,notify)==200 && offsetof(Api,get_state)==264 && offsetof(Api,add_text_input)==296,"API optional fields");
_Static_assert(sizeof(Info)==212,"Info ABI");
#define MAP "Local\\ViceLAN251_network_v5"
#define MAGIC 0x564c3048u
/* The LAN runner publishes this block only on authenticated group links.
   Slots 0,2,...14 represent PCs. Odd slots represent their console peers. */
typedef struct {
    uint64_t stamp;
    float pos[3];
    uint32_t slot,flags,view255;
} GroupPoint251;
typedef struct {
    uint32_t seq,joined,own,active;
    float origin[3];
    uint32_t pad;
    GroupPoint251 points[7];
} Group251;
_Static_assert(sizeof(GroupPoint251)==32&&offsetof(GroupPoint251,slot)==20&&
               offsetof(Group251,points)==32&&sizeof(Group251)==256,"group ABI");
/* Shared block: magic,command,state,rx,tx,corrections, model(lo,hi), heartbeat (u64). */
typedef struct {uint32_t magic,cmd,state,rx,tx,corrections,model_lo,model_hi;uint64_t heartbeat;uint32_t test_cmd,test_state,test_count,session_count,stage,rtt,players,session;char remote[32],error[144];uint32_t world_flags,host_clock,host_weather,pc_clock,clock_event,weather_event,clock_value,weather_value,chat_cmd,chat_event,clock_notice,weather_notice,clock_active,weather_active;char chat[112];uint32_t chat_state,chat_sent,capture_elapsed,capture_remaining,capture_step,capture_total,capture_event,capture_flags;char capture_instruction[64];char outgoing[60];uint32_t menu_open,adaptive,delay_ms,options,vehicle_state,max_gap_ms,foot_error_mm;uint32_t net_cmd,net_status;char server_ip[16],peer_ip[16],net_address[16],net_notice[96];uint32_t stop_source;
 uint32_t reserved25,history_seq25,history_count25;
 char history25[6][112];
 uint32_t commands254,blips256,pc_weather258,world_state258,reserved_cam25[2];uint32_t tag_status25,spare25,pose25,pad25;
 uint64_t at25;float pos25[3];uint32_t visible25;
 Group251 group;
} Control;
_Static_assert(offsetof(Control,pc_weather258)==1448&&offsetof(Control,world_state258)==1452,"world status");
_Static_assert(offsetof(Control,group)==1504&&offsetof(Control,group.points[6])==1728,"group offset");
_Static_assert(offsetof(Control,reserved25)==756&&offsetof(Control,history_seq25)==760&&offsetof(Control,history25)==768&&offsetof(Control,commands254)==1440&&offsetof(Control,blips256)==1444&&offsetof(Control,tag_status25)==1464&&offsetof(Control,spare25)==1468&&offsetof(Control,pose25)==1472&&offsetof(Control,at25)==1480&&offsetof(Control,visible25)==1500,"menu v4");
_Static_assert(offsetof(Control,stage)==56 && offsetof(Control,remote)==72 && offsetof(Control,error)==104 && offsetof(Control,world_flags)==248 && offsetof(Control,chat)==304 && offsetof(Control,chat_state)==416 && offsetof(Control,capture_elapsed)==424 && offsetof(Control,capture_instruction)==448 && offsetof(Control,outgoing)==512 && offsetof(Control,menu_open)==572 && offsetof(Control,adaptive)==576 && offsetof(Control,options)==584 && offsetof(Control,vehicle_state)==588 && offsetof(Control,net_cmd)==600 && offsetof(Control,net_notice)==656 && offsetof(Control,stop_source)==752 && sizeof(Control)==1760,"shared ABI");
static volatile Control *block;static HANDLE mapping;static uint64_t last_open,launch_at;static int pending,launch_error,joined,show_hud;static uint32_t previous_state=0,world_flags=3,seen_clock,seen_weather,seen_chat,seen_chat_sent,seen_capture;
static uint32_t adaptive=1,options=245,last_vehicle_state=0;static Item chat_item;
static void *api_context;static uint32_t(*get_state)(void*);static void(*notify)(void*,const char*);
static void(*draw_text)(const char*,float,float,float,uint32_t,int);static void(*draw_rect)(float,float,float,float,uint32_t);
static void copy(char*,uint32_t,const char*);
static void status(void*,char*,uint32_t);
static void join_notice(void);
static void hud(void);
static void world_notices(void);
static void capture_notices(void);
static void comparison_hud(void);
static void close_map(void){if(block)UnmapViewOfFile((const void*)block);if(mapping)CloseHandle(mapping);block=0;mapping=0;}
static uint32_t ui_flags251;
/* Observed work, independent of user settings. Leave this zero unless the
   corresponding drawing or sampling operation actually runs on this tick. */
static uint32_t hud_flags252;
enum { HUD_DRAW252=1, PRIMARY_DRAW252=2, GROUP_DRAW252=4,
       CAMERA_READ252=8, CHAT_DRAW252=16, MENU_OPEN252=32 };
static int tag_enabled25,group_enabled251;
#define HUD_OPTIONS252 0x564c2500u
static void publish_option252(volatile uint32_t* p,uint32_t value){
    if(__atomic_load_n(p,__ATOMIC_RELAXED)!=value)__atomic_store_n(p,value,__ATOMIC_RELEASE);
}
static void attach251(void){
    if(block)return;
    mapping=OpenFileMappingA(6,0,MAP);
    if(mapping){
        block=(volatile Control*)MapViewOfFile(mapping,6,0,0,sizeof(Control));
        if(!block||block->magic!=MAGIC)close_map();
    }
}
/* The runner owns config.json. Queue one server change while its worker
   starts. Join must not race the save and accidentally use the old server. */
enum { SERVER_IDLE254, SERVER_READY254, SERVER_SENT254, SERVER_FAILED254 };
static int server_phase254,join_after_save254;
static char server_input254[16];
static const char join_help253[]="ViceLAN | Joining... Enable Ghost Town in the PS5 mod menu";
static void server_failed254(void){
    pending=join_after_save254=0;
    server_phase254=SERVER_FAILED254;
    if(notify)notify(api_context,"ViceLAN | Server not saved. Check the address and try again.");
}
static void refresh(void){
    if(block&&block->magic!=MAGIC)close_map();
    if(!block&&!pending)return;
    uint64_t now=GetTickCount64();
    if(pending){
        uint32_t worker=__atomic_load_n(&launch_state251,__ATOMIC_ACQUIRE);
        if(worker==LAUNCH_FAIL251||now-launch_at>20000){
            pending=0;launch_error=1;
            if(worker==LAUNCH_FAIL251)__atomic_store_n(&launch_state251,LAUNCH_NONE251,__ATOMIC_RELEASE);
            if(server_phase254==SERVER_READY254||server_phase254==SERVER_SENT254)server_failed254();
            else if(notify)notify(api_context,"ViceLAN | Local engine did not start. Run Tools/PC-Check.cmd.");
            return;
        }
        if(!block&&server_phase254==SERVER_SENT254){
            server_failed254();
            return;
        }
        if(!block&&worker!=LAUNCH_BUSY251&&now-last_open>=120){
            last_open=now;attach251();
        }
    }
    if(!block)return;
    uint32_t state=block->state;
    int active=(state>=2&&state<=5)||state==8;
    if(!active&&!pending&&now-block->heartbeat<200)return;
    ui_flags251=active&&get_state?get_state(api_context):0;
    if(ui_flags251&1)hud_flags252|=MENU_OPEN252;
    /* The engine waits up to three seconds for a heartbeat. Avoid writing
       stable settings into its shared cache lines on every frame. */
    if(!block->heartbeat||now-block->heartbeat>=80)
        __atomic_store_n(&block->heartbeat,now,__ATOMIC_RELEASE);
    publish_option252(&block->world_flags,world_flags);
    publish_option252(&block->menu_open,ui_flags251&1);
    publish_option252(&block->adaptive,adaptive);
    publish_option252(&block->options,options);
    publish_option252(&block->spare25,HUD_OPTIONS252|(show_hud?1u:0u)|
                      (tag_enabled25?2u:0u)|(group_enabled251?4u:0u));
    if(!pending)return;
    if((state!=1&&state!=6)||block->cmd){
        if(state==7||active){
            if(server_phase254==SERVER_READY254||server_phase254==SERVER_SENT254)server_failed254();
            else pending=0;
        }
        return;
    }
    if(__atomic_load_n(&block->net_cmd,__ATOMIC_ACQUIRE))return;
    if(server_phase254==SERVER_READY254){
        for(unsigned i=0;i<16;i++)block->net_address[i]=server_input254[i];
        block->net_status=0;
        server_phase254=SERVER_SENT254;
        __atomic_store_n(&block->net_cmd,1,__ATOMIC_RELEASE);
        return;
    }
    if(server_phase254==SERVER_SENT254){
        if(block->net_status!=1){server_failed254();return;}
        for(unsigned i=0;i<16;i++){
            if(block->server_ip[i]!=server_input254[i]){server_failed254();return;}
            if(!server_input254[i])break;
        }
        server_phase254=SERVER_IDLE254;
        pending=join_after_save254?1:2;
        join_after_save254=0;
        if(notify)notify(api_context,pending==1?join_help253:"ViceLAN | Server saved. Select Join LAN Session.");
    }
    if(pending==1)__atomic_store_n(&block->cmd,1,__ATOMIC_RELEASE);
    pending=0;launch_error=0;
}
static void social_tick25(void);
/* Keep real-time vehicle state available on the status page, but suppress
   brief repeats of "waiting" while a door opens or a seat is transferred. */
static uint32_t vehicle_pending252;
static uint64_t vehicle_changed252;
static void vehicle_notice252(uint32_t state){
    if(!block||!notify||(state!=4&&state!=8)){
        last_vehicle_state=vehicle_pending252=0;vehicle_changed252=0;
        return;
    }
    uint32_t v=block->vehicle_state;
    if(v>=1&&v<=3)v=1;
    if(v==last_vehicle_state){vehicle_pending252=v;return;}
    uint64_t now=GetTickCount64();
    if(v!=vehicle_pending252||now<vehicle_changed252){
        vehicle_pending252=v;vehicle_changed252=now;
        return;
    }
    if(now-vehicle_changed252<((v==4||v==6)?700u:200u))return;
    if(v==5)notify(api_context,"ViceLAN | Remote vehicle / seat active");
    else if(v==6)notify(api_context,"ViceLAN | Waiting for the remote vehicle");
    else if(v==1)notify(api_context,"ViceLAN | Vehicle mode");
    else if(v==4)notify(api_context,"ViceLAN | Waiting for the player to reappear");
    else if(!v&&last_vehicle_state)notify(api_context,"ViceLAN | Foot sync resumed");
    last_vehicle_state=v;
}
static void tick_do251(void*u,double dt){
 (void)u;(void)dt;
 /* Completely idle before a user action. No 250 ms map-open timer,
    draw calls, camera reads, keyboard callback or settings poll. */
 if(!block&&!pending&&!previous_state)return;
 refresh();uint32_t state=block?block->state:0;
 if((state==0||state==1||state==6||state==7)&&state==previous_state&&!pending)return;
 if((state==4||state==8)&&!joined){joined=1;join_notice();}
 if((state==1||state==6||state==7||state==0)&&!pending){if(joined&&notify)notify(api_context,"ViceLAN | Session ended");joined=0;}
 if((state==6||state==7)&&state!=previous_state&&notify)notify(api_context,state==6?"ViceLAN | Join ended. Open Status for reason, then retry.":"ViceLAN | Cleanup not verified - see status");
 vehicle_notice252(state);
 if(block&&block->test_state!=seen_capture){if(block->test_state==21&&notify)notify(api_context,"ViceLAN | Movement comparison saved - settings restored");seen_capture=block->test_state;}else if(!block)seen_capture=0;
 world_notices();previous_state=state;
 social_tick25();
 if(show_hud&&((state>=2&&state<=5)||state==8)){hud();comparison_hud();}
}
static void tick(void*u,double dt){
    timing_start251();
    hud_flags252=0;
    tick_do251(u,dt);
#ifdef VL_HUD_SAMPLE252
    VL_HUD_SAMPLE252(hud_flags252);
#endif
    timing_end251();
}
static int idle_for_join(void){
    return block&&(block->state==1||block->state==6)&&!block->cmd&&!block->net_cmd;
}
static void request_engine251(int command){
    refresh();
    if(command==1&&server_phase254==SERVER_FAILED254)return;
    if(pending){
        if(command==1&&pending!=1){
            if(server_phase254==SERVER_READY254||server_phase254==SERVER_SENT254){
                join_after_save254=1;
                if(notify)notify(api_context,"ViceLAN | Joining when the server address is saved...");
            }else{
                pending=1;
                if(notify)notify(api_context,join_help253);
            }
        }
        return;
    }
    if(!block){attach251();refresh();}
    if(!block){
        launch_at=GetTickCount64();last_open=launch_at;launch_error=0;
        if(!start_worker251()){
            launch_error=1;
            if(command==2)server_phase254=SERVER_FAILED254;
            if(notify)notify(api_context,"ViceLAN | Unable to start local engine. Run Tools/PC-Check.cmd.");
            return;
        }
        pending=command;
        if(notify)notify(api_context,command==1?join_help253:"ViceLAN | Saving server address...");
    }else if(command==2){
        if(!idle_for_join()){server_failed254();return;}
        launch_at=GetTickCount64();pending=2;launch_error=0;
        refresh();
    }else if(idle_for_join()){
        publish_option252(&block->options,options);
        __atomic_store_n(&block->cmd,1,__ATOMIC_RELEASE);
        if(notify)notify(api_context,join_help253);
    }else if(block->state==7&&notify)notify(api_context,"ViceLAN | Unable to rejoin. Restart the game.");
}
static void join(void*u){
    (void)u;
    if(server_phase254==SERVER_FAILED254){
        if(notify)notify(api_context,"ViceLAN | Save a valid server address before joining.");
        return;
    }
    options&=~256u;
    request_engine251(1);
}
/* Mirror the LAN and loopback ranges accepted by the runner. Four decimal
   octets without leading zeroes also keep the saved-address check exact. */
static int lan_server254(const char *text){
    unsigned octets[4];
    for(unsigned n=0;n<4;n++){
        const char*start=text;
        unsigned v=0;
        while(*text>='0'&&*text<='9'){
            if(text-start==3)return 0;
            v=v*10+(unsigned)(*text++-'0');
        }
        if(text==start||v>255||(text-start>1&&*start=='0'))return 0;
        octets[n]=v;
        if(n==3){if(*text)return 0;}
        else if(*text++!='.')return 0;
    }
    return octets[0]==10||octets[0]==127||
           (octets[0]==192&&octets[1]==168)||
           (octets[0]==172&&octets[1]>=16&&octets[1]<=31);
}
static void edit_address(void*u,const char*msg){
    (void)u;
    if(!msg||!*msg)return;
    refresh();
    if(pending||(block&&!idle_for_join())){
        if(notify)notify(api_context,"ViceLAN | Finish connecting or leave before changing the server.");
        return;
    }
    if(!lan_server254(msg)){
        server_phase254=SERVER_FAILED254;
        if(notify)notify(api_context,"ViceLAN | Enter the server PC's private IPv4 address.");
        return;
    }
    unsigned n=0;
    while(msg[n]){server_input254[n]=msg[n];n++;}
    while(n<16)server_input254[n++]=0;
    server_phase254=SERVER_READY254;
    join_after_save254=0;
    request_engine251(2);
}
static void network_ip(void*u,char*out,uint32_t cap){
    (void)u;
    if(server_phase254==SERVER_READY254||server_phase254==SERVER_SENT254){
        copy(out,cap,server_input254);return;
    }
    if(!block){copy(out,cap,"Loaded on Join");return;}
    char b[16];
    for(unsigned i=0;i<15;i++)b[i]=block->server_ip[i];
    b[15]=0;
    copy(out,cap,b[0]?b:"Set server IP");
}
static void leave(void*u){
    (void)u;
    join_after_save254=0;
    if(pending==1)pending=2;
    refresh();
    if(block&&((block->state>=2&&block->state<=4)||block->state==8)){
        __atomic_store_n(&block->stop_source,1,__ATOMIC_RELEASE);
        __atomic_store_n(&block->cmd,2,__ATOMIC_RELEASE);
    }else if(block&&(block->state==1||block->state==6))__atomic_store_n(&block->cmd,0,__ATOMIC_RELEASE);
}
static void copy(char*out,uint32_t cap,const char*s){if(!cap)return;uint32_t i=0;while(i+1<cap&&s[i]){out[i]=s[i];i++;}out[i]=0;}
static void shared_text(char*out,uint32_t cap,volatile const char*s,uint32_t size);
static void build_text(void*u,char*out,uint32_t cap){(void)u;copy(out,cap,VICELAN_VERSION);}
static void author_text(void*u,char*out,uint32_t cap){(void)u;copy(out,cap,"Made by delfaras185");}
static void status(void*u,char*out,uint32_t cap){(void)u;
    if(server_phase254==SERVER_FAILED254){copy(out,cap,"Server not saved - set server IP");return;}
    if(server_phase254==SERVER_READY254||server_phase254==SERVER_SENT254){
        copy(out,cap,join_after_save254?"Saving server and joining...":"Saving server...");return;
    }
    if(!block){
        copy(out,cap,pending?"Starting local engine...":launch_error?"Engine failed - run Tools/PC-Check.cmd":"Offline - select Join");
        return;
    }
    const uint32_t n=block->state;
    if((n==1||n==6)&&block->cmd==1){copy(out,cap,"Joining LAN...");return;}
    if(block->cmd==2||n==5){copy(out,cap,"Leaving session...");return;}
    if((n==3||n==6||n==7)&&block->error[0]){
        shared_text(out,cap,block->error,144);return;
    }
    if(n==3){
        static const char*ph[]={"Joining...","Connecting to matchmaking...","Checking server...",
            "Joining lobby...","LAN joined - waiting for players","LAN joined - connecting players",
            "LAN joined - syncing players"};
        uint32_t stage=block->stage;
        copy(out,cap,stage<=6?ph[stage]:ph[0]);return;
    }
    if(n==1&&block->net_status==2&&block->net_notice[0]){
        shared_text(out,cap,block->net_notice,96);return;
    }
    /* The engine also uses error for rapidly changing live hints. Keep
       those in Session, away from the connection indicator. */
    if(n==4&&block->players==1&&!block->remote[0]){
        copy(out,cap,"Connected - waiting for players");return;
    }
    static const char*s[]={"Offline - select Join","Ready - select Join","Checking your character...",
        "Joining...","Connected - free play","Leaving session...","Join failed - please retry",
        "Restart the game to rejoin","Connected - syncing gameplay"};
    copy(out,cap,n<=8?s[n]:"Unknown");
}
static int roster_visible254(void){
    if(!block)return 0;
    uint32_t n=block->state;
    return block->cmd!=2&&(n==3||n==4||n==8);
}
static void model(void*u,char*out,uint32_t cap){(void)u;char b[19]="0x0000000000000000";uint64_t v=block?((uint64_t)block->model_hi<<32)|block->model_lo:0;if(!v){copy(out,cap,"Not verified");return;}for(int i=17;i>=2;i--){b[i]="0123456789ABCDEF"[v&15];v>>=4;}copy(out,cap,b);}
static void number(void*u,char*out,uint32_t cap){char b[12],rev[11];uint32_t n=block?(u==(void*)1?block->rx:u==(void*)2?block->tx:u==(void*)4?block->test_count:u==(void*)5?block->session_count:block->corrections):0;uint32_t i=0,j=0;do{rev[i++]=(char)('0'+n%10);n/=10;}while(n);while(i)b[j++]=rev[--i];b[j]=0;copy(out,cap,b);}
static void test(void*u){refresh();if(block&&(block->state==4||block->state==8))__atomic_store_n(&block->test_cmd,(uint32_t)(uintptr_t)u,__ATOMIC_RELEASE);}
static void test_status(void*u,char*out,uint32_t cap){(void)u;static const char *names[]={"Not recording","Free movement","PS5 walk","PS5 run","PS5 jump / land","PC movement","Turn / idle","Stopped - file saved","Capture error / limit","PS5 chat protocol","Vehicle research"};uint32_t n=block?block->test_state:0;copy(out,cap,n<=10?names[n]:"Unknown");}
static void cat(char*b,uint32_t cap,const char*s){uint32_t n=0;while(n<cap&&b[n])n++;if(n<cap)copy(b+n,cap-n,s);}
static void shared_text(char*out,uint32_t cap,volatile const char*s,uint32_t size){if(!cap)return;uint32_t i=0;for(;i+1<cap&&i<size&&s[i];i++){unsigned char c=s[i];out[i]=c>=32&&c<=126?(char)c:'?';}out[i]=0;}
static void ping_text(void*u,char*out,uint32_t cap){(void)u;char b[24];if(!block||(block->state!=4&&block->state!=8&&block->state!=3)||block->rtt==0xffffffffu){copy(out,cap,"-- ms");return;}decimal(b,block->rtt);cat(b,sizeof(b)," ms");copy(out,cap,b);}
static void player_text(void*u,char*out,uint32_t cap){
    (void)u;
    uint32_t count=roster_visible254()?block->players:0;
    if(!count||count>8){copy(out,cap,"--");return;}
    char b[24];decimal(b,count);cat(b,sizeof(b),count==1?"/8 player":"/8 players");
    copy(out,cap,b);
}
/* Roster bytes already converted to ASCII by the PC engine. Avoid showing
   undecodable names, formatting controls and punctuation-only placeholders. */
static int remote_name253(char*out,uint32_t cap){
    char name[33];shared_text(name,sizeof(name),block->remote,32);
    uint32_t first=0,n=0;int letters=0;
    while(name[first]==' ')first++;
    while(name[n]){
        char ch=name[n++];
        if(ch=='?'||ch=='~'||ch=='<'||ch=='>'||ch=='&'){letters=0;break;}
        if((ch>='A'&&ch<='Z')||(ch>='a'&&ch<='z')||(ch>='0'&&ch<='9'))letters=1;
    }
    if(!letters){copy(out,cap,"PS5");return 0;}
    while(n>first&&name[n-1]==' ')name[--n]=0;
    copy(out,cap,name+first);
    return !(n-first==3&&name[first]=='P'&&name[first+1]=='S'&&name[first+2]=='5');
}
static void remote_text(void*u,char*out,uint32_t cap){
    (void)u;
    if(!roster_visible254()){copy(out,cap,"--");return;}
    if(!block->remote[0]){copy(out,cap,block->players>1?"Group session":"Waiting for players");return;}
    remote_name253(out,cap);
}
static void session_text(void*u,char*out,uint32_t cap){(void)u;char b[11]="0x00000000";uint32_t v=block?block->session:0;if(!v){copy(out,cap,"--");return;}for(int i=9;i>=2;i--){b[i]="0123456789ABCDEF"[v&15];v>>=4;}copy(out,cap,b);}
static void activity_text256(void*u,char*out,uint32_t cap){
    (void)u;
    if(!roster_visible254()||!block->error[0]){copy(out,cap,"--");return;}
    shared_text(out,cap,block->error,144);
}
static int chat_shortcut256(void);
static void join_notice(void){
    if(!notify||!block||block->cmd)return;
    char b[128]="ViceLAN | Connected",v[40];
    if(block->players&&block->players<=8){
        player_text(0,v,sizeof(v));cat(b,sizeof(b)," | ");cat(b,sizeof(b),v);
    }
    if(!block->remote[0]&&block->players<=1)cat(b,sizeof(b)," | Waiting for players");
    cat(b,sizeof(b),chat_shortcut256()?" | T to chat | /commands":" | Send message | /commands");
    notify(api_context,b);
}
static void clock_format(char*b,uint32_t v){if(v>=86400){copy(b,16,"--:--:--");return;}uint32_t h=v/3600,m=v/60%60,s=v%60;b[0]='0'+h/10;b[1]='0'+h%10;b[2]=':';b[3]='0'+m/10;b[4]='0'+m%10;b[5]=':';b[6]='0'+s/10;b[7]='0'+s%10;b[8]=0;}
static const char*weather_name(uint32_t v){switch(v){case 0x065B91AE:return "Live #065B91AE";case 0xE7392360:return "Live #E7392360";case 0x84AFB8DC:return "Live #84AFB8DC";case 0x839EF13C:return "Live #839EF13C";case 0x4965BB04:return "Live #4965BB04";case 0x93874CE2:return "Live #93874CE2";case 0x1A537E25:return "Drizzle";case 0x2F55E2BE:return "Rain";case 0x45FE30AC:return "Showers";case 0x57F53C65:return "Sunny";case 0x600EB461:return "Misty";case 0x744768B7:return "Clouds";case 0xA3B49346:return "Mixed heavy";case 0xCF3A0F21:return "Clear";case 0xFA4D667F:return "Thunderstorm";default:return "Waiting / transition";}}
static void clock_text(void*u,char*out,uint32_t cap){(void)u;char b[16];if(!(world_flags&1)){copy(out,cap,"Off");return;}clock_format(b,roster_visible254()&&block->clock_active?block->host_clock:0xffffffffu);copy(out,cap,b);}
static void weather_text(void*u,char*out,uint32_t cap){(void)u;copy(out,cap,!(world_flags&2)?"Off":weather_name(roster_visible254()&&block->weather_active?block->host_weather:0));}
/* The LAN target and the PC sampler are independent. Never infer a
   successful local write from the presence of a target. */
static int world_visible258(void){return roster_visible254()&&(block->state==4||block->state==8);}
static void pc_clock_text(void*u,char*out,uint32_t cap){
    (void)u;char b[16];
    clock_format(b,world_visible258()?block->pc_clock:0xffffffffu);
    copy(out,cap,b);
}
static void pc_weather_text258(void*u,char*out,uint32_t cap){
    (void)u;copy(out,cap,world_visible258()?weather_name(block->pc_weather258):"--");
}
static void world_state_text258(void*u,char*out,uint32_t cap){
    const char* const states[]={"Waiting","Matched","Applying","Different","Readback unavailable","Off","Tracking"};
    if(!world_visible258()){copy(out,cap,"--");return;}
    uint32_t v=(block->world_state258>>(u?4:0))&15u;
    copy(out,cap,states[v<sizeof(states)/sizeof(*states)?v:0]);
}
static void world_last_text258(void*u,char*out,uint32_t cap){
    if(!world_visible258()){copy(out,cap,"--");return;}
    if(u)copy(out,cap,block->weather_event?weather_name(block->weather_value):"--");
    else{char b[16];clock_format(b,block->clock_event?block->clock_value:0xffffffffu);copy(out,cap,b);}
}
static void toggle_clock(void*u,int32_t on){(void)u;if(on)world_flags|=1;else world_flags&=~1u;}
static void toggle_weather(void*u,int32_t on){(void)u;if(on)world_flags|=2;else world_flags&=~2u;}
static void chat_status(void*u,char*out,uint32_t cap){(void)u;if(!block||(block->state!=4&&block->state!=8)){copy(out,cap,"Join to chat");return;}uint32_t s=block->chat_state;copy(out,cap,s==1?"Sending - waiting for confirmation":s==2?"Message confirmed":s==3?"Unconfirmed - retry last message":s==4?"Invalid message":s==5?"Text box open":s==6?"Text box unavailable":s==7?"Preparing message":"Ready - type a message");}
static void quick_chat(void*u){refresh();if(!block||(block->state!=4&&block->state!=8))return;uint32_t cmd=(uint32_t)(uintptr_t)u;if(block->chat_cmd||block->chat_state==7)return;if((block->chat_state==1||block->chat_state==3)&&cmd!=4)return;if(cmd==4&&block->chat_state!=3)return;__atomic_store_n(&block->chat_cmd,cmd,__ATOMIC_RELEASE);if(notify)notify(api_context,"ViceLAN | Retrying message...");}
/* Keep the 60-byte mailbox and gameplay wire unchanged. Commands 7,8,9
   only stage a bounded draft on this PC. Never post another fragment until
   the engine has copied and cleared the previous one. */
enum { DRAFT253=224, PART253=56, INPUT253=7 };
static char transfer253[DRAFT253+1];
static uint32_t length253,offset253,session253;
static void forget253(void){
    for(uint32_t i=0;i<length253;i++)transfer253[i]=0;
    length253=offset253=session253=0;
}
static void post253(const char*msg,uint32_t n,uint32_t cmd){
    for(uint32_t i=0;i<60;i++)block->outgoing[i]=i<n?msg[i]:0;
    __atomic_store_n(&block->chat_cmd,cmd,__ATOMIC_RELEASE);
}
static void advance253(void){
    if(!length253)return;
    if(!block||block->session!=session253||block->cmd){forget253();return;}
    if(__atomic_load_n(&block->chat_cmd,__ATOMIC_ACQUIRE))return;
    if(block->chat_state!=INPUT253){forget253();return;}
    uint32_t n=length253-offset253;
    if(n>PART253)n=PART253;
    post253(transfer253+offset253,n,offset253+n==length253?9:8);
    offset253+=n;
    if(offset253==length253)forget253();
}
static int busy253(void){
    return length253||block->chat_cmd||block->chat_state==1||block->chat_state==3||
           block->chat_state==5||block->chat_state==INPUT253;
}
static void typed_chat(void*u,const char*msg){
    (void)u;refresh();
    if(!block||block->cmd||(block->state!=4&&block->state!=8)){
        if(notify)notify(api_context,"ViceLAN | Connect before sending");
        return;
    }
    if(busy253()){
        if(notify)notify(api_context,"ViceLAN | Previous message pending");
        return;
    }
    uint32_t n=0,first=DRAFT253;
    while(msg&&n<=DRAFT253&&msg[n]){
        unsigned char c=msg[n];
        if(c<32||c>125||c=='<'||c=='>'||c=='&'){
            if(notify)notify(api_context,"ViceLAN | Plain ASCII only. No < > & ~");
            return;
        }
        if(c!=' '&&first==DRAFT253)first=n;
        n++;
    }
    if(!n||n>DRAFT253||first==DRAFT253||(n>PART253&&msg[first]=='/')){
        if(notify)notify(api_context,"ViceLAN | Up to 224 characters, 56 for commands");
        return;
    }
    if(n<=PART253)post253(msg,n,5);
    else{
        length253=n;offset253=PART253;session253=block->session;
        for(uint32_t i=PART253;i<n;i++)transfer253[i]=msg[i];
        post253(msg,PART253,7);
    }
    if(notify&&msg[first]!='/')notify(api_context,n>PART253?"ViceLAN | Sending in parts...":"ViceLAN | Sending message...");
}
static void fallback_chat(void*u){(void)u;refresh();if(!block||(block->state!=4&&block->state!=8)||busy253())return;__atomic_store_n(&block->chat_cmd,6,__ATOMIC_RELEASE);if(notify)notify(api_context,"ViceLAN | Opening text box...");}
static void toggle_adaptive(void*u,int32_t on){(void)u;adaptive=!!on;}
static void toggle_vehicle(void*u,int32_t on){(void)u;if(on)options|=1;else options&=~1u;}
static void toggle_curves(void*u,int32_t on){(void)u;if(on)options|=8;else options&=~8u;}
static void toggle_controller(void*u,int32_t on){(void)u;if(on)options|=4;else options&=~4u;}
static void toggle_direct(void*u,int32_t on){(void)u;if(on)options|=16;else options&=~16u;}
static void toggle_jump(void*u,int32_t on){(void)u;if(on)options|=32;else options&=~32u;}
static void toggle_tx_jump(void*u,int32_t on){(void)u;if(on)options|=128;else options&=~128u;}
static void toggle_car(void*u,int32_t on){(void)u;if(on)options|=64;else options&=~64u;}
static void toggle_smooth(void*u,int32_t on){(void)u;if(on)options|=2;else options&=~2u;}
static void vehicle_text(void*u,char*out,uint32_t cap){
    (void)u;
    if(!roster_visible254()){copy(out,cap,"--");return;}
    uint32_t v=block->vehicle_state;
    const char* text=v==5?"PS5 vehicle - seat active":v==6?"Vehicle loading or out of range":
        v==3?"Both in vehicles":v==2?"PS5 in vehicle":v==1?"PC in vehicle":
        v==4?"Waiting to resume on foot":options&64?"On foot - auto sync":
        options&1?"On foot":"Vehicle sync off";
    copy(out,cap,text);
}
static void gap_text(void*u,char*out,uint32_t cap){(void)u;char b[32];if(!block||!block->max_gap_ms){copy(out,cap,"-- ms");return;}decimal(b,block->max_gap_ms);cat(b,sizeof(b)," ms");copy(out,cap,b);}
static void error_mm_text(void*u,char*out,uint32_t cap){(void)u;char b[32];if(!block||block->foot_error_mm==0xffffffffu){copy(out,cap,"--");return;}decimal(b,block->foot_error_mm);cat(b,sizeof(b)," milli-units");copy(out,cap,b);}
static void buffer_text(void*u,char*out,uint32_t cap){(void)u;char b[32];if(!block||!block->delay_ms){copy(out,cap,"-- ms");return;}decimal(b,block->delay_ms);cat(b,sizeof(b)," ms");copy(out,cap,b);}
static void world_notices(void){
    if(!world_visible258()){seen_clock=seen_weather=seen_chat=seen_chat_sent=0;return;}
    if(!notify)return;
    uint32_t sent=block->chat_sent;
    if(sent&&sent!=seen_chat_sent){seen_chat_sent=sent;notify(api_context,"ViceLAN | Message acknowledged by peer");}
    char b[180],v[16];
    uint32_t n=__atomic_load_n(&block->clock_event,__ATOMIC_ACQUIRE);
    int time_changed=n&&n!=seen_clock;
    if(time_changed){
        seen_clock=n;
        copy(b,sizeof(b),block->clock_notice==1?"ViceLAN | PC time synced to ":"ViceLAN | PC time changed to ");
        clock_format(v,block->clock_value);cat(b,sizeof(b),v);
    }
    n=__atomic_load_n(&block->weather_event,__ATOMIC_ACQUIRE);
    int weather_changed=n&&n!=seen_weather;
    if(weather_changed){
        seen_weather=n;
        if(time_changed)cat(b,sizeof(b)," | Weather ");
        else copy(b,sizeof(b),block->weather_notice==1?"ViceLAN | PC weather synced to ":"ViceLAN | PC weather changed to ");
        cat(b,sizeof(b),weather_name(block->weather_value));
    }
    if(time_changed||weather_changed)notify(api_context,b);
    n=block->chat_event;if(n&&n!=seen_chat){seen_chat=n;char msg[112];shared_text(msg,sizeof(msg),block->chat,112);int labeled=msg[0]=='['&&((msg[1]=='L'&&msg[2]=='A'&&msg[3]=='N'&&msg[4]==']')||
        (msg[1]=='P'&&msg[2]=='C'&&msg[3]==']')||
        (block->group.seq&&msg[1]=='P'&&((msg[2]=='C'&&msg[3]>='1'&&msg[3]<='8'&&msg[4]==']')||
        (msg[2]=='S'&&msg[3]=='5'&&msg[4]=='-'&&msg[5]>='A'&&msg[5]<='H'&&msg[6]==']'))));
    copy(b,sizeof(b),labeled?"":"ViceLAN | PS5: ");cat(b,sizeof(b),msg);notify(api_context,b);
}}
static int recording(uint32_t s){return (s>=1&&s<=6)||s==9||s==10;}
static void capture_notices(void){if(!block||!block->capture_event){seen_capture=0;return;}if(block->capture_event==seen_capture)return;seen_capture=block->capture_event;if(!notify)return;uint32_t n=block->test_state;if(recording(n))notify(api_context,"ViceLAN | Recording started - see instructions on HUD");else if(n==7)notify(api_context,"ViceLAN | Recording saved - keep playing");else if(n==8)notify(api_context,"ViceLAN | Recording error / limit - see reports");}
static void capture_instruction(void*u,char*out,uint32_t cap){(void)u;if(!block||!block->capture_instruction[0])copy(out,cap,"Select a free or guided capture");else shared_text(out,cap,block->capture_instruction,64);}
static void capture_hud(void){if(!block||!recording(block->test_state))return;char line[128]="REC  |  ",v[16],instruction[64];test_status(0,instruction,sizeof(instruction));cat(line,sizeof(line),instruction);cat(line,sizeof(line),"  |  ");decimal(v,block->capture_elapsed);cat(line,sizeof(line),v);cat(line,sizeof(line),"s");draw_rect(.035f,.055f,.57f,.105f,0x151522E0);draw_rect(.035f,.055f,.004f,.105f,0xFF5757FF);draw_text(line,.045f,.06f,.019f,0xFF8080FF,0);capture_instruction(0,instruction,sizeof(instruction));draw_text(instruction,.045f,.092f,.017f,0xFFFFFFFF,0);line[0]=0;if(block->capture_flags&1){if(block->capture_flags&2)cat(line,sizeof(line),"CLOSE MENU / WAIT FOR LIVE DATA | ");cat(line,sizeof(line),"Step ");decimal(v,block->capture_step);cat(line,sizeof(line),v);cat(line,sizeof(line)," / ");decimal(v,block->capture_total);cat(line,sizeof(line),v);cat(line,sizeof(line),"  |  ");decimal(v,block->capture_remaining);cat(line,sizeof(line),v);cat(line,sizeof(line),"s left");}else{cat(line,sizeof(line),"Manual capture | Stop recording when ready");}draw_text(line,.045f,.125f,.015f,0xE2E2E8FF,0);}
static void compare_action(void*u){refresh();if(!block||(block->state!=4&&block->state!=8)){if(notify)notify(api_context,"ViceLAN | Join first");return;}uint32_t cmd=(uint32_t)(uintptr_t)u;if(cmd==20&&block->test_state==20)return;__atomic_store_n(&block->test_cmd,cmd,__ATOMIC_RELEASE);if(notify)notify(api_context,cmd==20?"ViceLAN | Close menu; follow comparison HUD":cmd==22?"ViceLAN | Checking selected local car":"ViceLAN | Cancelling movement comparison");}
static void research_text(void*u,char*out,uint32_t cap){(void)u;char b[80]="",v[16];if(!block||!block->capture_event){copy(out,cap,"Starts automatically on Join");return;}cat(b,sizeof(b),block->capture_event==1?"Active | ":"Stopped / limit | ");decimal(v,block->test_count);cat(b,sizeof(b),v);cat(b,sizeof(b)," records");copy(out,cap,b);}
static void compare_text(void*u,char*out,uint32_t cap){(void)u;if(!block||!block->capture_instruction[0])copy(out,cap,"Waiting for automatic vehicle match");else shared_text(out,cap,block->capture_instruction,64);}
static void comparison_hud(void){if(!block||!draw_text||!draw_rect||!show_hud||(ui_flags251&2))return;if(block->test_state!=20)return;hud_flags252|=HUD_DRAW252;char label[64],line[96]="MOVEMENT COMPARISON  |  ",v[16];shared_text(label,sizeof(label),block->capture_instruction,64);decimal(v,block->capture_step);cat(line,sizeof(line),v);cat(line,sizeof(line)," / 3  |  ");decimal(v,block->capture_remaining);cat(line,sizeof(line),v);cat(line,sizeof(line),"s");draw_rect(.035f,.055f,.62f,.075f,0x151522E0);draw_rect(.035f,.055f,.004f,.075f,0xF09ACFFF);draw_text(line,.045f,.06f,.018f,0xF09ACFFF,0);draw_text(label,.045f,.095f,.016f,0xFFFFFFFF,0);}
static void toggle_hud(void*u,int32_t on){(void)u;show_hud=!!on;}
#include "tag25.h"
#include "social25.h"
static void hud(void){if(!draw_text||!draw_rect||(ui_flags251&2))return;if(!show_hud)return;hud_flags252|=HUD_DRAW252;char st[96],line[128]="",v[40];status(0,st,sizeof(st));uint32_t n=block?block->state:0;
 draw_rect(.72f,.025f,.26f,.075f,0x151522C8);draw_rect(.72f,.025f,.003f,.075f,0xF09ACFFF);
 draw_text("ViceLAN Crossplay  |  " VICELAN_VERSION,.73f,.03f,.015f,0xF09ACFFF,0);
 draw_text(st,.73f,.053f,.015f,n==4?0x9FE5ADFF:n==6||n==7?0xFF9A8AFF:0xFFFFFFFF,0);
 if(n==4||n==8){player_text(0,v,sizeof(v));cat(line,sizeof(line),v);cat(line,sizeof(line),"   |   ");ping_text(0,v,sizeof(v));cat(line,sizeof(line),v);cat(line,sizeof(line),"   |   ");duration25(0,v,sizeof(v));cat(line,sizeof(line),v);if(keys_active251)cat(line,sizeof(line),"   T  Chat");draw_text(line,.73f,.074f,.014f,0xE2E2E8FF,0);}}
EXPORT int32_t kerosene_addon_info(Info*out){if(!out||out->size<sizeof(Info))return 2;out->major=1;out->minor=1;out->flags=0;copy(out->id,65,"vicelan.preview08b");copy(out->name,97,"ViceLAN | LAN Crossplay Mod");copy(out->version,33,VICELAN_VERSION);return 0;}
EXPORT int32_t kerosene_addon_init(const Api*a){if(!a||a->major!=1||a->minor<1||a->size<offsetof(Api,set_label)||!a->register_tick||!a->menu_create||!a->add_action||!a->add_info)return 5;void*c=a->context;api_context=c;show_hud=tag_enabled25=group_enabled251=0;if(a->size>=offsetof(Api,notify)+sizeof(a->notify))notify=a->notify;if(a->size>=offsetof(Api,get_state)+sizeof(a->get_state))get_state=a->get_state;
 HANDLE h=GetModuleHandleA("ViceHook.dll");if(h){draw_text=(void*)GetProcAddress(h,"drawText");draw_rect=(void*)GetProcAddress(h,"drawRect");}
 Menu m=a->menu_create(c,"ViceLAN | LAN Crossplay Mod");
 if(!m)return 1;
 int inputs=a->size>=offsetof(Api,add_text_input)+sizeof(a->add_text_input)&&a->add_text_input;
 if(!a->add_info(c,m,"Status","Private LAN only. Open Session for live connection details.",status,0)||
    !a->add_action(c,m,"Join LAN Session","Use the in-game character switch to choose Jason or Lucia first. Enable Ghost Town on PS5.",join,0)||
    !a->add_action(c,m,"Leave Session","Disconnect or cancel a pending Join.",leave,0)||
    !a->add_info(c,m,"Matchmaking server IP","Use the LAN address of the PC running the server.",network_ip,0))return 1;
 if(inputs&&!a->add_text_input(c,m,"Set server IP","Offline only. Enter the server PC's private IPv4 address.",
                               "Matchmaking server IPv4","",edit_address,0))return 1;
 if(!a->add_info(c,m,"Players","Everyone in the LAN session, including you.",player_text,0))return 1;
 if(inputs)chat_item=a->add_text_input(c,m,"Send message","Press T in game or type here. Hold Backspace in T chat. Up to 224 characters. Use /commands for help.",
                                     "ViceLAN chat","",typed_chat,0);
 if(!chat_item)a->add_action(c,m,"Send message","Open LAN chat. Type /commands for help.",fallback_chat,0);
 social_items25(a,c,m);
 int rc=a->register_tick(c,tick,0);
 if(!rc){timing_init251();if(h)social_init25(h);}
 return rc;
}
EXPORT void kerosene_addon_shutdown(void){timing_stop251();social_stop25();vehicle_notice252(0);seen_clock=seen_weather=seen_chat=seen_chat_sent=0;pending=join_after_save254=server_phase254=0;joined=0;chat_item=0;previous_state=0;notify=0;get_state=0;draw_text=0;draw_rect=0;if(block&&((block->state>=2&&block->state<=4)||block->state==8)){__atomic_store_n(&block->stop_source,2,__ATOMIC_RELEASE);__atomic_store_n(&block->cmd,2,__ATOMIC_RELEASE);}else if(block&&(block->state==1||block->state==6))__atomic_store_n(&block->cmd,0,__ATOMIC_RELEASE);close_map();}

int __stdcall DllMain(HANDLE module,uint32_t reason,void*reserved){(void)module;(void)reason;(void)reserved;return 1;}

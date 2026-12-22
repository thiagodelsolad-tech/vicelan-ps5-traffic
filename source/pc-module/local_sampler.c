/* Native PC player/vehicle sampler; optional local clock/weather only. No entity manipulation or network. */
typedef unsigned int u32; typedef unsigned long long u64; typedef void *HANDLE;
int _fltused=0;
#define IMP __declspec(dllimport)
IMP HANDLE __stdcall GetModuleHandleA(const char*);
IMP void* __stdcall GetProcAddress(HANDLE,const char*);
IMP HANDLE __stdcall OpenFileMappingA(u32,int,const char*);
IMP void* __stdcall MapViewOfFile(HANDLE,u32,u32,u32,u64);
IMP int __stdcall UnmapViewOfFile(const void*);
IMP int __stdcall CloseHandle(HANDLE);
IMP u64 __stdcall GetTickCount64(void);
static void (*reg)(HANDLE,void(*)(void)); static void (*unreg)(HANDLE); static void (*waitms)(u32);
static void (*init)(u64); static void (*push)(u64); static u64* (*call)(void); static unsigned char (*native_exists)(u64);
#define EX 0xD1F0E9882BD42914ULL
#define POS 0x6C660BB25792A0F9ULL
#define ME 0x6471F11FF69D8A77ULL
#define WALK 0xD464F8E521B3E7B4ULL
#define RUN 0xE890D75D3AD79003ULL
/* Optional native IDs from GTA VI native database, gated by nativeExists. */
#define HEADING 0x91D0AAF83DCF226AULL
#define VELOCITY 0x27306B56B7FA2D4EULL
#define JUMP 0xFF5F4068312543A6ULL
#define AIR 0xB68DFF497791C813ULL
#define FALL 0x0E3B205C046D5EFDULL
#define HOUR 0x3D4E6E6637D30DF7ULL
#define MINUTE 0x47DC2440B1E9DDCEULL
#define SECOND 0x9D4A0F7F49EFE541ULL
#define SETCLOCK 0x04D21127C5AD3A60ULL
#define PREVWEATHER 0x4358CD16B414BD51ULL
#define NEXTWEATHER 0x09D5557CAEFDE2C9ULL
#define SETWEATHER 0x01F6A4A5A6E8B0E5ULL /* Kerosene static call: hbbbfbb */
/* Build 1.0.2.1: 128-bit vehicle GUIDs, not GTA V handles. Read-only. */
#define VEHICLE_IN 0xE5D157829F6B52FEULL
#define VEHICLE_SEAT 0xDDD5FF1AB18934A8ULL
#define VEHICLE_ENTER 0x27C85A0306D96E51ULL
#define SEAT_ENTER 0x29BE432D90B37A53ULL
#define SITTING 0x86DCF03D57F755E2ULL
#define SEAT_OCCUPANT 0x8F49AC9944BF22DDULL
#define SPEED_VECTOR 0x95BE623A0D24F67EULL
#define MODEL 0x6DEF2C9A2589560CULL
#define ROTATION 0x3CD34B701F635079ULL
#define FORWARD 0xA44F6468DBED263FULL
#define MAPNAME "Local\\ViceLAN07GR_capture_v1"
#define READY_NAME26 "Local\\ViceLAN25_TX_ready"
#include "ready26.h"
typedef struct {u64 a,b;} Ent;
typedef struct {u32 seq,mode;u64 tick;u32 clock_cmd,clock_seconds,weather_cmd,weather_hash;} In;
typedef struct {u64 model,a,b;u32 state;int seat;float pos[3],vel[3],heading,rot[3],forward[3];u32 caps;} Vehicle;
typedef struct {u32 seq,status,ack,flags;u64 tick;float x,y,z;u32 error;float heading,vx,vy,vz;u32 caps,clock_seconds,weather0,weather1,clock_ack,clock_writes,weather_ack,weather_status,weather_writes,reserved;Vehicle vehicle;u64 local_model;} Out;
_Static_assert(sizeof(In)==32 && sizeof(Vehicle)==88 && sizeof(Out)==192,"ABI");
_Static_assert(128+__builtin_offsetof(Out,local_model)==312,"local model offset");
static Ent tracked_vehicle,sampled_player26;
static u64 model_at26,sampled_model26;
static u32 vehicle_diag;
static volatile In *input; static volatile Out *output; static HANDLE mapping; static u32 generation,last_clock_cmd,clock_writes;static u64 last_clock_write,last_weather_write;static u32 last_weather_cmd,weather_status,weather_writes;
/* Cache successful nativeExists checks for this attached mailbox only.
   Fold the top five bits into the low six (distinct slots for these 27 IDs).
   Always check the full key, so a future collision only costs a fresh lookup.
   Native invocations and all entity, seat and result checks stay live. */
#ifdef WIN
static u64 sampler_found26[64];
static inline int sampler_has26(u64 id){
 u32 slot=(u32)(id^(id>>59))&63u;
 if(id&&sampler_found26[slot]==id)return 1;
 if(!native_exists(id))return 0;
 sampler_found26[slot]=id;
 return 1;
}
static void sampler_reset26(void){
 for(u32 i=0;i<64;i++)sampler_found26[i]=0;
}
#else
#define sampler_has26 native_exists
static void sampler_reset26(void){}
#endif
static void closemap(void){sampler_reset26();if(input)UnmapViewOfFile((const void*)input);if(mapping)CloseHandle(mapping);input=0;output=0;mapping=0;generation=0;last_clock_cmd=0;clock_writes=0;last_clock_write=0;last_weather_write=0;last_weather_cmd=weather_status=weather_writes=0;tracked_vehicle=(Ent){0,0};sampled_player26=(Ent){0,0};model_at26=sampled_model26=0;}
static float uf(u32 u){union{u32 u;float f;}x;x.u=u;return x.f;}
static int sane(float a){return a>-100000&&a<100000;}
static void ent(Ent e){push(e.a);push(e.b);}
static int query(u64 id,Ent e){init(id);ent(e);u64 *r=call();return r&&((u32)r[0])!=0;}
static u32 scalar(u64 id){init(id);u64 *r=call();return r?(u32)r[0]:0xffffffffu;}
static int clock_read(u32 *out){if(!sampler_has26(HOUR)||!sampler_has26(MINUTE)||!sampler_has26(SECOND))return 0;u32 h=scalar(HOUR),m=scalar(MINUTE),s=scalar(SECOND);if(h>=24||m>=60||s>=60)return 0;*out=h*3600+m*60+s;return 1;}
static int allowed_weather(u32 h){const u32 a[]={0x1A537E25,0xFA4D667F,0x45FE30AC,0x57F53C65,0x2F55E2BE,0xA3B49346,0x600EB461,0x744768B7,0xCF3A0F21,0x065B91AE,0xE7392360,0x84AFB8DC,0x839EF13C,0x4965BB04,0x93874CE2};for(u32 i=0;i<sizeof(a)/sizeof(a[0]);i++)if(a[i]==h)return 1;return 0;}
/* Use exact 7-cell setter call confirmed in uploaded Kerosene.asi.
 * Nine named presets and six live weather IDs from console traces.
 * The latter have no verified display names. Readback is required for all.
 * No claim of successful application until subsequent native readback. */
static int apply_weather(u32 wh,u32 baseline_hash){
 if(!allowed_weather(wh)||!baseline_hash||baseline_hash==0xffffffffu||!sampler_has26(SETWEATHER))return 0;
 init(SETWEATHER);push(wh);push(1);push(1);push(0);push(0);push(0);push(0);call();return 1;
}
static int same(Ent a,Ent b){return a.a==b.a&&a.b==b.b;}
static int nonzero(Ent e){return e.a||e.b;}
static Ent get_vehicle(u64 id,Ent ped){init(id);ent(ped);push(0);u64 *r=call();return r?(Ent){r[0],r[1]}:(Ent){0,0};}
static int vec_read(u64 id,Ent e,int extra,int arg,float *v,float limit){if(!sampler_has26(id))return 0;init(id);ent(e);if(extra)push(arg);u64 *r=call();if(!r)return 0;float x=uf((u32)r[0]),y=uf((u32)(r[0]>>32)),z=uf((u32)r[1]);if(!(x>=-limit&&x<=limit&&y>=-limit&&y<=limit&&z>=-limit&&z<=limit))return 0;v[0]=x;v[1]=y;v[2]=z;return 1;}
/* Observe only the game-supplied local ped, on initial attachment,
   GUID change or after 250 ms. Never infer the player from an AI helper. */
static u64 player_model26(Ent e,u64 now){
 if(!nonzero(e))return 0;
 if(same(e,sampled_player26)&&now>=model_at26&&now-model_at26<250)return sampled_model26;
 sampled_player26=e;
 model_at26=now;
 sampled_model26=0;
 if(sampler_has26(MODEL)){
  init(MODEL);ent(e);u64 *r=call();
  if(r)sampled_model26=r[0];
 }
 return sampled_model26;
}
static Vehicle vehicle_read(Ent ped){
 Vehicle v={0};v.seat=-99;vehicle_diag=0;
 if(!sampler_has26(VEHICLE_IN)||!sampler_has26(MODEL))return v;
 v.caps=1;
 Ent current=get_vehicle(VEHICLE_IN,ped),candidate={0,0},e={0,0};
 if(sampler_has26(VEHICLE_ENTER)){vehicle_diag|=1;candidate=get_vehicle(VEHICLE_ENTER,ped);}
 if(nonzero(current)&&query(EX,current)){
  int sitting=1;
  if(sampler_has26(SITTING)){vehicle_diag|=4;init(SITTING);ent(ped);ent(current);u64 *r=call();sitting=r&&((u32)r[0])!=0;if(sitting)vehicle_diag|=16;}
  if(sitting){e=current;v.state=1;}
 }
 if(!v.state&&nonzero(candidate)&&query(EX,candidate)){e=candidate;v.state=2;vehicle_diag|=64;}
 if(!v.state&&nonzero(tracked_vehicle)&&query(EX,tracked_vehicle)){e=tracked_vehicle;v.state=3;}
 if(!v.state){tracked_vehicle=(Ent){0,0};return v;}
 if(same(e,ped)){v.state=0;return v;}
 u64 seat_id=v.state==1?VEHICLE_SEAT:v.state==2?SEAT_ENTER:0;
 if(seat_id&&sampler_has26(seat_id)){
  vehicle_diag|=2;init(seat_id);ent(ped);u64 *r=call();if(r){int seat=(int)(u32)r[0];if(seat>=-3&&seat<=14){v.seat=seat;v.caps|=2;}}
 }
 if(v.state==1&&v.caps&2&&v.seat>=-1&&sampler_has26(SEAT_OCCUPANT)){
  vehicle_diag|=8;init(SEAT_OCCUPANT);ent(e);push((u32)v.seat);u64 *r=call();
  if(r&&same((Ent){r[0],r[1]},ped))vehicle_diag|=32;else{v.seat=-99;v.caps&=~2u;}
 }
 init(MODEL);ent(e);u64 *r=call();if(!r||!r[0]){v.state=0;return v;}v.model=r[0];v.a=e.a;v.b=e.b;v.caps|=4;
 if(v.state==1||v.state==2)tracked_vehicle=e;
 if(vec_read(POS,e,1,0,v.pos,100000))v.caps|=8;
 /* Kerosene call site confirms two entity cells followed by zero (world vector). */
 if(vec_read(SPEED_VECTOR,e,1,0,v.vel,10000)){v.caps|=16;vehicle_diag|=128;}
 if(sampler_has26(HEADING)){init(HEADING);ent(e);r=call();if(r){float h=uf((u32)r[0]);if(h>=-6.284f&&h<=6.284f){v.heading=h;v.caps|=32;}}}
 if(vec_read(ROTATION,e,1,2,v.rot,6.284f))v.caps|=64;
 if(vec_read(FORWARD,e,0,0,v.forward,1.01f))v.caps|=128;
 return v;
}
static int available(void){const u64 ids[]={EX,POS,ME,WALK,RUN};if(!init||!push||!call||!native_exists)return 0;for(u32 i=0;i<5;i++)if(!sampler_has26(ids[i]))return 0;return 1;}
static void publish(u32 status,u32 ack,u32 flags,float x,float y,float z,u32 err,Ent e,u32 command,u32 seconds,u32 wc,u32 wh){
 u32 caps=0,clock=0xffffffffu,w0=0,w1=0;float heading=0,vx=0,vy=0,vz=0;
 if(status==1){
  if(sampler_has26(HEADING)){init(HEADING);ent(e);u64 *r=call();if(r){heading=uf((u32)r[0]);if(heading>=-6.284f&&heading<=6.284f)caps|=1;else heading=0;}}
  if(sampler_has26(VELOCITY)){init(VELOCITY);ent(e);push(0);u64 *r=call();if(r){vx=uf((u32)r[0]);vy=uf((u32)(r[0]>>32));vz=uf((u32)r[1]);if(vx>=-12&&vx<=12&&vy>=-12&&vy<=12&&vz>=-12&&vz<=12)caps|=2;else vx=vy=vz=0;}}
  if(sampler_has26(JUMP)){caps|=4;if(query(JUMP,e))flags|=4;}
  if(sampler_has26(AIR)){caps|=8;if(query(AIR,e))flags|=8;}
  if(sampler_has26(FALL)){caps|=16;if(query(FALL,e))flags|=16;}
  if(clock_read(&clock)){caps|=32;if(sampler_has26(SETCLOCK)){caps|=128;u64 now=GetTickCount64();if(command&&command!=last_clock_cmd&&seconds<86400&&(!last_clock_write||now-last_clock_write>=1800)){init(SETCLOCK);push(seconds/3600);push((seconds/60)%60);push(seconds%60);push(0);call();last_clock_cmd=command;last_clock_write=now;clock_writes++;if(!clock_read(&clock)){clock=0xffffffffu;caps&=~32u;}}}}
  if(sampler_has26(PREVWEATHER)&&sampler_has26(NEXTWEATHER)){w0=scalar(PREVWEATHER);w1=scalar(NEXTWEATHER);if(w0&&w1&&w0!=0xffffffffu&&w1!=0xffffffffu){caps|=64;
   if(sampler_has26(SETWEATHER)){caps|=256;u64 now=GetTickCount64();if(wc&&wc!=last_weather_cmd&&(!last_weather_write||now-last_weather_write>=1500)){
    last_weather_cmd=wc;last_weather_write=now;weather_status=2;
    if(apply_weather(wh,w0)){weather_writes++;weather_status=1;w0=scalar(PREVWEATHER);w1=scalar(NEXTWEATHER);}
   }}
  }else w0=w1=0;}
 }
 Vehicle vehicle={0};if(status==1)vehicle=vehicle_read(e);
 u64 at=GetTickCount64(),model=status==1?player_model26(e,at):0;
 u32 n=(generation+=2);__atomic_store_n(&output->seq,n-1,__ATOMIC_SEQ_CST);output->status=status;output->ack=ack;output->flags=flags;output->tick=at;output->x=x;output->y=y;output->z=z;output->error=err;output->heading=heading;output->vx=vx;output->vy=vy;output->vz=vz;output->caps=caps;output->clock_seconds=clock;output->weather0=w0;output->weather1=w1;output->clock_ack=last_clock_cmd;output->clock_writes=clock_writes;output->weather_ack=last_weather_cmd;output->weather_status=weather_status;output->weather_writes=weather_writes;output->reserved=status==1?vehicle_diag:0;output->vehicle=vehicle;output->local_model=model;__atomic_store_n(&output->seq,n,__ATOMIC_RELEASE);
}
static void script(void){for(;;){if(!input){
        if(!ready_probe26()){waitms(48);continue;}
        mapping=OpenFileMappingA(6,0,MAPNAME);
        if(mapping){
            input=(volatile In*)MapViewOfFile(mapping,6,0,0,384);
            if(input){
                output=(volatile Out*)((volatile unsigned char*)input+128);
                ready_close26();
            }else{
                CloseHandle(mapping);
                mapping=0;
            }
        }
        if(!input){waitms(ready_event26?48:113);continue;}
    }
 u32 a=__atomic_load_n(&input->seq,__ATOMIC_ACQUIRE);if(!a||(a&1)){waitms(0);continue;}u32 mode=input->mode;u64 stamp=input->tick;u32 command=input->clock_cmd,seconds=input->clock_seconds,wc=input->weather_cmd,wh=input->weather_hash;__atomic_thread_fence(__ATOMIC_ACQUIRE);if(a!=__atomic_load_n(&input->seq,__ATOMIC_ACQUIRE)){waitms(0);continue;}
 u64 now=GetTickCount64();if(mode==2||stamp>now+5||(now>=stamp&&now-stamp>1500)){publish(3,a,0,0,0,0,0,(Ent){0,0},0,0,0,0);closemap();waitms(1000);continue;}
 if(mode!=1||!available()){publish(10,a,0,0,0,0,1,(Ent){0,0},0,0,0,0);closemap();waitms(1000);continue;}
 init(ME);u64 *r=call();Ent e={0,0};if(r){e.a=r[0];e.b=r[1];}if((!e.a&&!e.b)||!query(EX,e)){publish(10,a,0,0,0,0,2,(Ent){0,0},0,0,0,0);waitms(100);continue;}
 init(POS);ent(e);push(0);r=call();if(!r){publish(10,a,0,0,0,0,3,(Ent){0,0},0,0,0,0);waitms(100);continue;}float x=uf((u32)r[0]),y=uf((u32)(r[0]>>32)),z=uf((u32)r[1]);if(!sane(x)||!sane(y)||!sane(z)){publish(10,a,0,0,0,0,4,(Ent){0,0},0,0,0,0);waitms(100);continue;}
 u32 flags=(query(WALK,e)?1:0)|(query(RUN,e)?2:0);publish(1,a,flags,x,y,z,0,e,command,seconds,wc,wh);waitms(0);
}}
int __stdcall DllMain(HANDLE module,u32 reason,void *reserved){(void)reserved;if(reason==1){HANDLE h=GetModuleHandleA("ViceHook.dll");if(!h)return 0;reg=(void*)GetProcAddress(h,"scriptRegister");unreg=(void*)GetProcAddress(h,"scriptUnregister");waitms=(void*)GetProcAddress(h,"scriptWait");init=(void*)GetProcAddress(h,"nativeInit");push=(void*)GetProcAddress(h,"nativePush64");call=(void*)GetProcAddress(h,"nativeCall");native_exists=(void*)GetProcAddress(h,"nativeExists");if(!reg||!unreg||!waitms)return 0;ready_init26();reg(module,script);}else if(reason==0){if(unreg)unreg(module);ready_close26();closemap();}return 1;}

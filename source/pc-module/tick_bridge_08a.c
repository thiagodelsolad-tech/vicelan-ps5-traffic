/* ViceLAN 06F: own offline story-mode peds, documented ViceHook plugin API.
   No game-address patching, no network in plugin. Shared mailbox from local receiver. */
typedef unsigned int u32;
int _fltused=0;
typedef unsigned long long u64;
#ifndef HARNESS
void *memcpy(void*a,const void*b,u64 n){unsigned char*x=a;const unsigned char*y=b;while(n--)*x++=*y++;return a;}
void *memset(void*a,int v,u64 n){unsigned char*x=a;while(n--)*x++=(unsigned char)v;return a;}
#endif
typedef void *HANDLE;
#define IMP __declspec(dllimport)
IMP HANDLE __stdcall GetModuleHandleA(const char*);
IMP void* __stdcall GetProcAddress(HANDLE,const char*);
IMP HANDLE __stdcall OpenFileMappingA(u32,int,const char*);
IMP void* __stdcall MapViewOfFile(HANDLE,u32,u32,u32,u64);
IMP int __stdcall UnmapViewOfFile(const void*);
IMP int __stdcall CloseHandle(HANDLE);
IMP u64 __stdcall GetTickCount64(void);
IMP int __stdcall QueryPerformanceCounter(long long*);
IMP int __stdcall QueryPerformanceFrequency(long long*);
IMP HANDLE __stdcall GetCurrentProcess(void);
IMP int __stdcall ReadProcessMemory(HANDLE,const void*,void*,u64,u64*);
static void (*reg)(HANDLE,void(*)(void));
static void (*unreg)(HANDLE);
static void (*waitms)(u32);
static void (*init)(u64);
static void (*push)(u64);
static u64* (*call)(void);
static unsigned char (*exists_native)(u64);
#define EX 0xD1F0E9882BD42914ULL
#define POS 0x6C660BB25792A0F9ULL
#define ME 0x6471F11FF69D8A77ULL
#define SETPOS 0x53E25C7ADC65CCAEULL
#define VIS 0x37B27ED0E86B4B03ULL
#define FREEZE 0x294E68AB82610485ULL
#define CLEAR 0xE9500D321E10C3EDULL
#define FORCE 0xC2B0E577B36169B8ULL
#define TASK 0x14F2E77D95F8EDBAULL
#define WALK 0xD464F8E521B3E7B4ULL
#define RUN 0xE890D75D3AD79003ULL
#define HEADING 0x91D0AAF83DCF226AULL
#define SETHEADING 0xBA3B9AE430D463F9ULL
#define BLEND 0x8E96ED3AE167D537ULL
#define RATE 0x5AF5C62EF7A407F0ULL
#define DIRECT 0xB0E190742894A84BULL
#define DESHEADING 0xD557018F55A58131ULL
#define JUMP 0xFB1F984EF51BF79EULL
#define JUMPING 0xFF5F4068312543A6ULL
#define FALLING 0x0E3B205C046D5EFDULL
#define RAGDOLL 0xA7E3A4AAB81B1688ULL
#define DEAD 0x18AFB44582A4E077ULL
#define MODEL 0x6DEF2C9A2589560CULL
#define ISVEH 0xA03313B33C26950BULL
#define VEHICLE_IN 0xE5D157829F6B52FEULL
#define SITTING 0x86DCF03D57F755E2ULL
#define OCCUPANT 0x8F49AC9944BF22DDULL
#define PASSENGERS 0x8832864DA60C0E9AULL
#define SEAT_COUNT 0x00C5E83C65A878C9ULL
#define MAX_PASSENGERS 0xEA19D1F9563AA0E3ULL
#define ENTERING 0x27C85A0306D96E51ULL
#define SETROT 0x0121BBE16337CEB2ULL
#define COLLISION 0xF6BAC47309907DF6ULL
#define ISVISIBLE 0x805BFB3500369134ULL
#define CAR_MODEL 0x65A46D35B8A9CFADULL
#define NEARBY 0x05DEF27D30079634ULL
#define CLOSEST_CAR 0xC9BAE7E4AD0BA2FCULL
#define SPEED_VECTOR 0x95BE623A0D24F67EULL
#define ROTATION 0x3CD34B701F635079ULL
#define SETVELOCITY 0x91692E90E3664484ULL
#define SETSPIN 0x6C024422F1CAC1EAULL
#define HANDBRAKE 0x3B1668EF6E41AE51ULL
#define SETENGINE 0x3465D18749B305EBULL
#define PUTSEAT 0x61E3F9C208A4F29DULL
#define TASK_ENTER 0xB92F63573DF1AF55ULL
#define TASK_LEAVE 0x5B6F41FD2C24319EULL
#define MISSION_ENTITY 0xF7D1A79123E63D77ULL
#define MAPNAME "Local\\ViceLAN09N_rx_v1"
#define READY_NAME26 "Local\\ViceLAN25_RX_ready"
#include "ready26.h"
typedef struct {u64 a,b;} Ent;
typedef struct {float x,y,z;} Vec;
typedef struct {u32 seq,mode;u64 sent;Ent ped,target;Vec ep,et,origin,p,v;float heading;u32 heading_valid;float blend;u32 blend_valid,jump_event;} In;
typedef struct {u32 seq,status,ack,corrections;u64 tick;Vec ped,target;u32 walking,ticks,tasks,error;float heading;u32 heading_valid,heading_writes,soft_steps,blend_writes,rate_writes,jump_calls,jump_observed,jump_refusals,hidden_resyncs,stream_hides,stream_reason,car_reason,car_steps;} Out;
_Static_assert(__builtin_offsetof(In,p)==84,"input ABI");
_Static_assert(__builtin_offsetof(In,v)==96,"input ABI");
_Static_assert(__builtin_offsetof(Out,ped)==24,"output ABI");
_Static_assert(sizeof(In)<=128 && sizeof(Out)<=128,"mailbox size");
/* Gap after the status reply and before the vehicle GUID. This aligned
   word belongs to the runner, independently of both command seqlocks. */
#define TRAFFIC_TICK254 248u
_Static_assert(128+sizeof(Out)<=TRAFFIC_TICK254 && TRAFFIC_TICK254+sizeof(u64)==256,
               "traffic heartbeat must not overlap response or car");
_Static_assert(__builtin_offsetof(In,heading)==108 && __builtin_offsetof(In,heading_valid)==112,"heading input ABI");
_Static_assert(__builtin_offsetof(Out,heading)==64 && __builtin_offsetof(Out,heading_writes)==72,"heading output ABI");
static volatile In *input;
static volatile Out *output;
static HANDLE mapping;
static Ent ped,target,collision_disabled_helper;
static Vec origin,last_remote,actual,goal;
static u32 armed,active,last_seq,corrections,ticks,tasks,walking;
static u64 last_input,last_task,still_since,last_correction,armed_at;
static int task_on,moving_state,holding,proxy_missing;
static u64 proxy_expected_model;
static int last_controller, last_direct, up_count, jump_armed;
static u64 airborne_until,last_jump,last_ground,car_last_tick;
static Vec ordered_goal;
static Ent car;
/* Keep the GUID and model for every verified creation accepted by
   ConsoleVehicleFactory. Release only entries still proven unoccupied. */
#define CREATED_LIMIT 32
static Ent created_cars[CREATED_LIMIT];static u64 created_models[CREATED_LIMIT];static u32 created_count;
static u32 car_ready,car_visible,car_seats,car_adopted;
static u64 car_model,seat_attempt_at,exit_since,exit_retry_at;
static int car_cruise,car_engine,remote_seated;
/* Keep authority, movement corroboration, and the renderer lease
   separate. A suspended game thread isn't a network leave. */
/* The task itself may take several game ticks. Keep the budget separate
   from motion authority, so a failed read cannot restart a task loop. */
static u32 exit_stage252,spin_active252;
static u64 helper_at252,recovery_seen252;
static void reset_exit252(void){exit_since=exit_retry_at=0;exit_stage252=0;}
static u64 car_poll_at,car_sample_at,car_switch_at,car_switch_seen,car_motor_at;
static Vec car_sample,car_gap_goal;
static u64 car_gap_tick,car_gap_started,car_missing_at;
static int car_gap_confirmed;
static int car_switch_seat=99,car_motor_seat=99,car_coasting;
static void reset_ride_state(void){
    reset_exit252();helper_at252=0;spin_active252=0;
    car_sample_at=car_switch_at=car_switch_seen=car_motor_at=0;
    car_switch_seat=car_motor_seat=99;car_coasting=0;car_missing_at=0;
    car_gap_tick=car_gap_started=0;car_gap_confirmed=0;
}
static u64 seat_confirm_at;static int seat_confirm_index=99;
static void reset_seat_confirmation(void){seat_confirm_at=0;seat_confirm_index=99;remote_seated=0;}
static u64 car_heading_tick;
static float car_target_heading;
static u32 car_diag_valid,car_exit_calls,car_spin_calls;
static int car_diag_local=99,car_diag_remote=99;
static Vec car_diag_actual,car_diag_desired,car_diag_velocity;
static u32 density_native_mask,seat_calls,seat_confirmations,car_velocity_writes;
static int cruise_exit(u64 now,int force);
static u32 last_jump_event,jump_calls,jump_observed,jump_refusals,hidden_resyncs,stream_hides,stream_reason,car_reason,car_steps,jumping_previous;
static u64 reveal_after,large_error_since;
_Static_assert(__builtin_offsetof(In,jump_event)==124 && __builtin_offsetof(Out,jump_calls)==88 && sizeof(Out)<=128,"alpha telemetry ABI");
static float gait_filtered;
static u32 soft_steps,blend_writes,rate_writes; static u64 last_blend_write; static float last_speed,last_heading;static u32 heading_valid,heading_writes;static u64 last_heading_write;
static u64 fl(float f){union {float f;u32 u;} x;x.f=f;return x.u;}
static float uf(u32 u){union {float f;u32 u;} x;x.u=u;return x.f;}
static float sq(float x){return x*x;}
static float ab(float x){return x<0?-x:x;}
static float maxf(float a,float b){return a>b?a:b;}
static float clamp(float x,float lo,float hi){return x<lo?lo:x>hi?hi:x;}
/* Lead is a target for AI, not an extrapolation of the visible player. */
static Vec lead_goal(Vec p,Vec v){float m=maxf(ab(v.x),ab(v.y));float f=.80f; if(m>.01f){if(m*f<1.5f)f=1.5f/m;if(m*f>2.5f)f=2.5f/m;}p.x+=v.x*f;p.y+=v.y*f;return p;}
static float d2(Vec a,Vec b){return sq(a.x-b.x)+sq(a.y-b.y)+sq(a.z-b.z);}
static float h2(Vec a,Vec b){return sq(a.x-b.x)+sq(a.y-b.y);}
/* Keep ordinary locomotion intact. Hard corrections are emergency-only. */
static int needs_correction(Vec a,Vec p){return h2(a,p)>5.76f||sq(a.z-p.z)>1.69f;}
static float task_speed(Vec a,Vec p,Vec v,float blend,int valid){
    float speed2=sq(v.x)+sq(v.y), error2=h2(a,p);
    float base=valid&&blend>=0.f&&blend<=3.01f?clamp(blend,1.f,3.f):(speed2>9.f?2.f:speed2>2.25f?1.5f:1.f);
    if(error2>1.44f)base+=.5f;
    return clamp((float)((int)(base*2.f+.5f))*.5f,1.f,3.f);
}
/* 09A: original receiver's native ABI, independently written optional steering.
   No new native IDs or raw game memory writes. Keep emergency distance guards. */
static Vec controller_goal(Vec p,Vec v){
    float m=maxf(ab(v.x),ab(v.y));float f=.65f;
    if(m>.01f){if(m*f<.4f)f=.4f/m;if(m*f>2.2f)f=2.2f/m;}
    p.x+=v.x*f;p.y+=v.y*f;return p;
}
static float controller_blend(Vec a,Vec p,Vec v,float blend,int valid){
    float s2=sq(v.x)+sq(v.y);
    float base=valid&&blend>=0.f&&blend<=3.01f?clamp(blend,1.f,3.f):(s2>9.f?2.f:s2>2.25f?1.5f:1.f);
    float along=(p.x-a.x)*v.x+(p.y-a.y)*v.y;
    return clamp(base+clamp(along*.025f,0.f,.30f),1.f,3.f);
}
/* 09B: independent native-only controller. Keep ordinary gait running; catch
   up using desired pace, not position writes. No SixM binary/engine offsets. */
static float norm2(float x,float y){float a=maxf(ab(x),ab(y)),b=ab(x)+ab(y)-a;return a<.0001f?0.f:a+.375f*b*b/a;}
static float along_error(Vec a,Vec p,Vec v){float n=norm2(v.x,v.y);return n>.1f?((p.x-a.x)*v.x+(p.y-a.y)*v.y)/n:0.f;}
static Vec natural_goal(Vec a,Vec p,Vec v,int moving){
    if(!moving)return p;
    float n=norm2(v.x,v.y),lead=clamp(n*.8f,1.3f,4.0f);
    if(n>.1f){p.x+=v.x*lead/n;p.y+=v.y*lead/n;}
    (void)a;return p;
}
static float natural_gait(Vec a,Vec p,Vec v,float blend,int valid,int moving){
    if(!moving)return 1.f;
    float n=norm2(v.x,v.y),base=valid&&blend>=.10f&&blend<=3.01f?blend:clamp(n*.55f,.15f,3.f);
    return clamp(base+clamp(along_error(a,p,v)*.20f,-.35f,.7f),.10f,3.f);
}
static int emergency_snap(Vec a,Vec p,Vec v,u64 age){return ab(v.z)<.65f&&age>=1200&&(h2(a,p)>36.f||sq(a.z-p.z)>6.25f);}
static int renew_order(int on,int walking,u64 age,Vec g,Vec old,float gait,float prev,int direct){
    return !on||age>=9500||(age>=700&&!walking)||(age>=350&&ab(gait-prev)>.75f)||(direct&&age>=300&&h2(g,old)>2.25f);
}
static int valid_heading(float x){return x>=-6.284f&&x<=6.284f;}
static float wrapped(float x){if(!(x>=-16.f&&x<=16.f))return 0.f;while(x>3.141593f)x-=6.283186f;while(x< -3.141593f)x+=6.283186f;return x;}
static Vec settle_step(Vec a,Vec p){Vec d={p.x-a.x,p.y-a.y,p.z-a.z};float m=maxf(ab(d.x),maxf(ab(d.y),ab(d.z)));float f=m>.08f?.08f/m:1.f;Vec q={a.x+d.x*f,a.y+d.y*f,a.z+d.z*f};return q;}
static int should_retask(int on,int walking,u64 age,float error2,float speed,float previous){
    return !on || age>=10000 || (age>=900 && !walking && error2>.25f) || (age>=1500 && ab(speed-previous)>=1.f);
}
static int sane(Vec a){return a.x>-100000&&a.x<100000&&a.y>-100000&&a.y<100000&&a.z>-100000&&a.z<100000;}
static int equal(Ent a,Ent b){return a.a==b.a&&a.b==b.b;}
static Ent swap(Ent a){Ent b={a.b,a.a};return b;}
static void ent(Ent e){push(e.a);push(e.b);}
static void vec(Vec v){push(fl(v.x)|(fl(v.y)<<32));push(fl(v.z));}
static int exists(Ent e){init(EX);ent(e);u64 *r=call();return r&&((u32)r[0])!=0;}
static Ent me(void){Ent e={0,0};init(ME);u64 *r=call();if(r){e.a=r[0];e.b=r[1];}return e;}
static Vec coords(Ent e){Vec v={100001,100001,100001};init(POS);ent(e);push(0);u64 *r=call();if(r){v.x=uf((u32)r[0]);v.y=uf((u32)(r[0]>>32));v.z=uf((u32)r[1]);}return v;}
static void flag(u64 id,Ent e,int value){init(id);ent(e);push(value);call();}
static int query(u64 id,Ent e){init(id);ent(e);u64 *r=call();return r&&((u32)r[0])!=0;}
static void setpos(Ent e,Vec v){init(SETPOS);ent(e);vec(v);push(0);push(0);push(0);push(fl(-1.0f));call();}
static void scalar_ped(u64 id,float value){init(id);ent(ped);push(fl(value));call();}
static void clear(void){init(CLEAR);ent(ped);push(1);push(1);call();}
static void task(float speed){init(TASK);ent(ped);ent(target);push(15000);push(fl(.25f));push(fl(speed));call();tasks++;}
static void direct_task_for256(Ent e,Vec g,float pace){
    /* 40-byte argument area after GUID. Optional native, never used in fallback. */
    init(DIRECT);ent(e);vec(g);push(fl(pace)|((u64)0xffffffffu<<32));push(fl(.25f)<<32);push(fl(40000.f));call();
}
static void direct_task(Vec g,float pace){direct_task_for256(ped,g,pace);tasks++;}
static int limp(void){return (exists_native(RAGDOLL)&&query(RAGDOLL,ped))||(exists_native(DEAD)&&query(DEAD,ped));}
static u64 entity_model(Ent e){init(MODEL);ent(e);u64 *r=call();return r?r[0]:0;}
static int nz(Ent e){return e.a||e.b;}
static Ent result_ent(void){u64 *r=call();return r?(Ent){r[0],r[1]}:(Ent){0,0};}
static int car_native_ok(void){const u64 ids[]={MODEL,ISVEH,VEHICLE_IN,SITTING,OCCUPANT,PASSENGERS,SEAT_COUNT,ENTERING,SETROT,COLLISION};for(u32 i=0;i<sizeof(ids)/sizeof(ids[0]);i++)if(!exists_native(ids[i]))return 0;return 1;}
static int car_empty(void){
    Ent player=me();if(!car_ready||!nz(player)||!exists(player)||!exists(car)||equal(car,ped)||equal(car,target)||equal(car,player)||!query(ISVEH,car)||entity_model(car)!=CAR_MODEL)return 0;
    init(VEHICLE_IN);ent(player);push(0);if(equal(result_ent(),car)){init(SITTING);ent(player);ent(car);u64 *q=call();if(!q||(u32)q[0])return 0;}
    init(ENTERING);ent(player);push(0);if(equal(result_ent(),car))return 0;
    init(PASSENGERS);ent(car);u64*r=call();if(!r||(u32)r[0])return 0;
    for(int i=-1;i<(int)car_seats-1;i++){init(OCCUPANT);ent(car);push((u32)i);if(nz(result_ent()))return 0;}
    return 1;
}
static int hide_car(void){
    if(car_cruise&&!cruise_exit(GetTickCount64(),0))return 0;
    if(car_adopted){car_visible=0;if(!exists(car)){car_ready=0;car_adopted=0;}return 1;}
    if(car_ready&&!exists(car)){car_ready=car_visible=0;car_reason=1;return 1;}
    if(!car_visible)return 1;if(!car_empty()){car_reason=3;return 0;}flag(VIS,car,0);car_visible=0;return 1;
}
/* Local visibility budget only, not a network/session limit. Hysteresis avoids churn. */
static int stream_near(Vec local,Vec remote,int visible){return sane(local)&&sane(remote)&&d2(local,remote)<=(visible?35.f*35.f:28.f*28.f);}
/* Larger streaming scope is exclusive to a verified on-foot puppet.
   Car discovery, vehicle binding and nearby fallback keep their own radii. */
static int zero_position(Vec p);
static int foot_near(Vec local,Vec remote,int visible){
    if(!sane(local)||!sane(remote)||zero_position(local)||zero_position(remote)||ab(local.x)>=10000.f||ab(local.y)>=10000.f||
        ab(local.z)>=10000.f||ab(remote.x)>=10000.f||ab(remote.y)>=10000.f||ab(remote.z)>=10000.f)return 0;
    float radius=visible?280.f:240.f;
    return d2(local,remote)<=radius*radius;
}
static int far_foot_authorized(Vec velocity){
    return proxy_expected_model&&exists_native(MODEL)&&sane(velocity)&&
        sq(velocity.x)+sq(velocity.y)<=144.01f&&ab(velocity.z)<=12.f&&
        entity_model(ped)==proxy_expected_model&&entity_model(target)==0xFBF1DAE41545B75DULL;
}
static int fallback_near(Vec local,Vec actual_ped,Vec remote){return stream_near(local,remote,1)&&stream_near(local,actual_ped,1)&&sane(actual_ped)&&d2(actual_ped,remote)<=64.f;}
static int stream_hide(void){
    if(active){if(limp())return 0;stream_hides++;if(exists_native(RATE))scalar_ped(RATE,1.f);clear();flag(VIS,ped,0);flag(FREEZE,ped,1);}
    active=0;task_on=0;moving_state=0;holding=0;walking=0;gait_filtered=0;up_count=jump_armed=0;airborne_until=0;heading_valid=0;large_error_since=0;jumping_previous=0;return 1;
}
/* Entity loss affects the renderer, not authenticated network membership. Do not write to a lost handle. */
static int clear_of_car252(Ent e){
    if(!exists_native(VEHICLE_IN)||!exists_native(ENTERING))return 0;
    init(VEHICLE_IN);ent(e);push(0);u64 *r=call();if(!r||r[0]||r[1])return 0;
    init(ENTERING);ent(e);push(0);r=call();return r&&!(r[0]||r[1]);
}
static void suspend_missing_proxy(void){
    proxy_missing=1;
    if(active){
        Ent player=me();
        if(car_cruise||!nz(player)||!exists(player)||!exists(ped)||equal(ped,player)||
           !proxy_expected_model||!exists_native(MODEL)||entity_model(ped)!=proxy_expected_model||
           !clear_of_car252(ped))active=0;
    }
    stream_hide();
}
/* A one-frame loss of a streamed handle once latched this session into
   error 23. Never look for another ped by model. Both original GUIDs,
   expected models, a hidden navigation helper and two fresh checks are
   mandatory. No coordinate or visibility writes during recovery. */
static int proxies_ready252(u64 now){
    if(!exists(ped)||!exists(target)){
        recovery_seen252=0;
        if(!proxy_missing)suspend_missing_proxy();
        return 0;
    }
    if(!proxy_missing)return 1;
    Ent player=me();
    if(car_cruise||car_ready||!proxy_expected_model||!nz(player)||!exists(player)||
       equal(ped,player)||equal(target,player)||equal(ped,target)||
       !exists_native(MODEL)||!exists_native(ISVISIBLE)||
       entity_model(ped)!=proxy_expected_model||entity_model(target)!=0xFBF1DAE41545B75DULL||
       !clear_of_car252(ped)||!clear_of_car252(target)||limp())goto reject;
    init(ISVISIBLE);ent(target);u64 *r=call();if(!r||(u32)r[0])goto reject;
    Vec a=coords(ped),b=coords(target);
    if(!sane(a)||!sane(b)||zero_position(a)||zero_position(b))goto reject;
    if(!recovery_seen252||now<recovery_seen252||now-recovery_seen252>400){
        recovery_seen252=now;return 0;
    }
    if(now-recovery_seen252<40)return 0;
    recovery_seen252=0;proxy_missing=0;task_on=0;active=0;reveal_after=0;
    stream_reason=0;moving_state=0;heading_valid=0;actual=a;goal=b;
    return 1;
reject:
    recovery_seen252=0;return 0;
}
static int group_reserved255(Ent e);
static int arm_car_mode(In v,int adopted){
    if(car_ready||!car_native_ok()||!sane(v.et))return 0;
    car=v.target;
    if(!exists(car)||!query(ISVEH,car)||entity_model(car)!=CAR_MODEL||d2(coords(car),v.et)>.64f)car=swap(car);
    if(group_reserved255(car)){car=(Ent){0,0};return 0;}
    if(!nz(car)||equal(car,ped)||equal(car,target)||equal(car,me())||!exists(car)||!query(ISVEH,car)||entity_model(car)!=CAR_MODEL||d2(coords(car),v.et)>.64f)return 0;
    init(SEAT_COUNT);push(CAR_MODEL);u64*r=call();car_seats=r?(u32)r[0]:0;
    if(car_seats<1||car_seats>8)return 0;
    car_cruise=0;car_model=CAR_MODEL;car_ready=1;if(!car_empty()){car_ready=0;return 0;}
    if(adopted){if(!exists_native(ISVISIBLE)||!query(ISVISIBLE,car)){car_ready=0;return 0;}car_adopted=1;return 1;}
    car_adopted=0;flag(VIS,car,0);flag(FREEZE,car,1);init(COLLISION);ent(car);push(0);push(0);push(0);call();return 1;
}
static int arm_car(In v){return arm_car_mode(v,0);}
/* Read only the bounded native result; never dereference an unchecked pointer.
   Native call shape: Kerosene Multiplayer's scan_managed. Independent C implementation. */
static int read_own(u64 addr,void *dst,u64 bytes){u64 n=0;return addr>=0x10000ULL&&addr<=0x00007FFFFFFFFFFFULL-bytes&&ReadProcessMemory(GetCurrentProcess(),(const void*)addr,dst,bytes,&n)&&n==bytes;}
static int vec_get(u64 id,Ent e,u32 arg,Vec *v){if(!exists_native(id))return 0;init(id);ent(e);push(arg);u64 *r=call();if(!r)return 0;*v=(Vec){uf((u32)r[0]),uf((u32)(r[0]>>32)),uf((u32)r[1])};return sane(*v);}
static float angdiff(float a,float b){return ab(wrapped(a-b));}
static Ent nearby_refs[512];
static int discover_car(In v,u64 now){
    if(car_ready||now-armed_at<10000||!sane(v.p)||!sane(v.v)||ab(v.v.x)>6.284f||ab(v.v.y)>6.284f||ab(v.v.z)>6.284f||!car_native_ok()||!exists_native(NEARBY)||!exists_native(ISVISIBLE))return 0;
    Ent player=me();if(!nz(player)||!exists(player)||d2(coords(player),v.p)>324.f)return 0;
    _Alignas(16) u64 buf[8]={0};init(NEARBY);ent(player);push((u64)buf);call();
    u64 count=0;if(buf[0]<0x10000ULL||buf[0]>0x00007FFFFFFFFFFFULL-0x2028ULL||!read_own(buf[0]+16,&count,8)||!count||count>512||!read_own(buf[0]+0x28,nearby_refs,count*sizeof(Ent)))return 0;
    Ent found={0,0};Vec found_pos={0,0,0};
    for(u32 i=0;i<(u32)count;i++){
        Ent e=nearby_refs[i];if(!nz(e)||group_reserved255(e)||equal(e,player)||equal(e,ped)||equal(e,target)||!exists(e)||!query(ISVEH,e)||entity_model(e)!=CAR_MODEL||!query(ISVISIBLE,e))continue;
        Vec pos=coords(e),vel,rot;if(!sane(pos)||d2(pos,v.p)>12.25f||!vec_get(SPEED_VECTOR,e,0,&vel)||d2(vel,(Vec){0,0,0})>.0625f||!vec_get(ROTATION,e,2,&rot)||ab(rot.x)>6.284f||ab(rot.y)>6.284f||ab(rot.z)>6.284f)continue;
        if(angdiff(rot.x,v.v.x)>.25f||angdiff(rot.y,v.v.y)>.25f||angdiff(rot.z,v.v.z)>.25f)continue;
        if(nz(found)&&!equal(found,e))return 0;found=e;found_pos=pos;
    }
    if(!nz(found))return 0;v.target=found;v.et=found_pos;return arm_car_mode(v,1);
}
/* 09G: native call signatures from supplied Kerosene Multiplayer game.rs and
   ReVIved-MP dedicated.rs/cmd.rs. Independent C implementation; no memory offsets. */
/* CLASSIC_KIND is a model catalogue, never an entity handle. These craft
   are eligible only as independently verified, locally created replicas. */
static int craft_kind253(u64 m){
    switch(m){
        case 0x01707A893E970344ULL:
        case 0x1B71D2901009EB57ULL:
        case 0x27169B29EB40B641ULL:
        case 0x58FC7079F9A30ABAULL:
        case 0x67A1CBFE0ADDFD54ULL:
        case 0x6C0088BE0B1440A1ULL:
        case 0x719E595BD68E4625ULL:
        case 0x7261F9EAA39B720EULL:
        case 0x785D0AEFE4DFABBBULL:
        case 0x82626DC593D0A997ULL:
        case 0x82DB2B6C2C21A79AULL:
        case 0x8BE72B3190F3264EULL:
        case 0x964E35F77D2E6F77ULL:
        case 0xA10BB1F7EDA7D841ULL:
        case 0xA12D0ADFB58E0BC1ULL:
        case 0xA44599A225B944EEULL:
        case 0xA63BAA8E11CBBCFFULL:
        case 0xA71A14DE62ABC578ULL:
        case 0xAFBE251620DAF34DULL:
        case 0xC4B9356855245200ULL:
        case 0xD1AC77F0E14DBC67ULL:
        case 0xE083106878133705ULL:
        case 0xF9C61F0E90752BEDULL:
        return 3;
        case 0x00408EADCA42BEF4ULL:
        case 0x0AF5430C4343839EULL:
        case 0x10880FEC5B245C35ULL:
        case 0x12AD0BECCB5DE87CULL:
        case 0x132AA45AE110FEDBULL:
        case 0x13BE53D008CE965FULL:
        case 0x14B868D41CBF2B96ULL:
        case 0x1894B0C683E7E218ULL:
        case 0x1D607A69053F1E1DULL:
        case 0x22E9AE3CD4DC5EFFULL:
        case 0x253F459366E7DC59ULL:
        case 0x32C29D59D28ACF7AULL:
        case 0x3B2B126772B99471ULL:
        case 0x4788466D317AC90CULL:
        case 0x56A1339AB42CC155ULL:
        case 0x590417B30B283C70ULL:
        case 0x59428F74A4FF74E6ULL:
        case 0x5C11A6E01395A464ULL:
        case 0x743D62FABE07D567ULL:
        case 0x786497C08FD081F8ULL:
        case 0x7929BE798B1D0469ULL:
        case 0x9B5FFA9D722EF2D7ULL:
        case 0xAF87F68524660D3CULL:
        case 0xB65A13C589DAA389ULL:
        case 0xBACEFD457E065833ULL:
        case 0xC5BD523449A93C6FULL:
        case 0xC82C4ABAAC7897A2ULL:
        case 0xCA0D7CD291657C2AULL:
        case 0xE8C66FF6F335D9C2ULL:
        case 0xEB823EA1DAEE0460ULL:
        case 0xEED924E131E0F119ULL:
        case 0xFA7E8F53297907DCULL:
        return 4;
        default:return 0;
    }
}
static int legacy_model(u64 m){return m==CAR_MODEL||m==0x9132B1FA6B156C7CULL||m==0x53A3F4AE497E0C3BULL||m==0x1226EFAFEE3CCE80ULL||m==0x6B51DDE796318472ULL||m==0xC5DFEB180225A12AULL||m==0xAC66DA55BED1EB5FULL||m==0x98616824B640027AULL||m==0x233129AD7F008CCFULL||m==0xB6D4DCD1E5ACCBE0ULL;}
#include "road257.h"
/* Observed hashes require positive native model/vehicle checks. */
static int experimental_model(u64 m){
    if(road_class257(m))return 1;
    switch(m){
        case 0x01A1AE9AB2380F78ULL:
        case 0x17E47FD641C94862ULL:
        case 0x1E4C5B339626C217ULL:
        case 0x263BED25BE0A4AFAULL:
        case 0x2F81C06CC0A606B0ULL:
        case 0x30034415462A23E1ULL:
        case 0x321B763D05866BADULL:
        case 0x370BE17E0B6B7ED5ULL:
        case 0x3A3B70BC9FAEDEE9ULL:
        case 0x3D45E1E69EC09232ULL:
        case 0x4491DD0C59FF2889ULL:
        case 0x45F41128D3E3CCE2ULL:
        case 0x460AE9E4BC7992D1ULL:
        case 0x4892BE1F9E76DE37ULL:
        case 0x4A107770FE63D53AULL:
        case 0x4C4015FEB328AF2CULL:
        case 0x4D2A4F546914F0A4ULL:
        case 0x503D4B6178ED53FFULL:
        case 0x541613F9417C82BAULL:
        case 0x5C47104599AA0B25ULL:
        case 0x606B327520962239ULL:
        case 0x72D7BF7ED381CA0CULL:
        case 0x7D409A35DAD5745BULL:
        case 0x89A0FB6C8537830EULL:
        case 0x96F79E5E3405B7E9ULL:
        case 0xA6476A758597B199ULL:
        case 0xA7F6AF9F0637077CULL:
        case 0xAB50F48174204E80ULL:
        case 0xAB8A9425D879B1C4ULL:
        case 0xB59FFDA014CF5C1AULL:
        case 0xC5101D817A676095ULL:
        case 0xC9B18CF6B7CCF553ULL:
        case 0xD15B07BA93B816BDULL:
        case 0xD3A19CECE719C563ULL:
        case 0xD71B36A1BD18A62CULL:
        case 0xD8AD81C94214C243ULL:
        case 0xD97CB42A0C5CC67DULL:
        case 0xDA58F0E6EFC40711ULL:
        case 0xE0E74980BEB45423ULL:
        case 0xE2DB600C92AC9F01ULL:
        case 0xE35F4C932B2E9C3FULL:
        case 0xE37CF089BDAFE9F0ULL:
        case 0xE5735C4129014981ULL:
        case 0xEAAF21F38026627DULL:
        case 0xEBFC100021CE01E2ULL:
        case 0xF061C09618DF81F2ULL:
        case 0xF213540D1A44A7F7ULL:
        case 0xFC18EF4CCE88602DULL:
        case 0xFD7543F31248CA3AULL:
        case 0x036FE6FD0A3959A0ULL:
        case 0x0664E3ECEF2012C2ULL:
        case 0x2C2AED8CDC208C27ULL:
        case 0x303FCE14BF767611ULL:
        case 0x3E6C5CF47EB6609DULL:
        case 0x3FF96578A9E94CCEULL:
        case 0x502184DCCEADEC47ULL:
        case 0x5E9E7A5F19DC7A1AULL:
        case 0x736D06980A834213ULL:
        case 0x81C17FD1616D25F4ULL:
        case 0x87B6C9B709DD0B2FULL:
        case 0x8EA8FC103C513F9AULL:
        case 0x94A0AD092C470C9DULL:
        case 0xA31EFFE428B7274CULL:
        case 0xA4E829B7E368EF47ULL:
        case 0xBBE573F0B7DA49A8ULL:
        case 0xC63881012176A9D4ULL:
        case 0xC7F646CD87F9A2F4ULL:
        /* Observed full hashes. Same strict runtime checks. */
        case 0x973E6181F0D879DDULL:
        case 0x3B0670BEA7102573ULL:
        case 0x96CED66C211414EDULL:
        case 0xF6A2671DB763F034ULL:
        /* Three coupes, five motorcycles and eight cycles. */
        case 0x23C17EE8ED35894AULL:
        case 0xAB82B7E169E2278EULL:
        case 0xCAD62DB35E82D608ULL:
        case 0x074C429DDE950BC5ULL:
        case 0x10D323D555AC74DBULL:
        case 0x5CC62112F58B4E42ULL:
        case 0x9E726DFFC8D22DECULL:
        case 0xABC6A0AF403D7B74ULL:
        case 0x475005FA83394E3EULL:
        case 0x51FE21298AB08763ULL:
        case 0x64C00B97DCD65192ULL:
        case 0x70D54E4D43616BCBULL:
        case 0x80E3E11FE143AFD4ULL:
        case 0xB8A9409BD69C586CULL:
        case 0xC6886898E7AAE4AFULL:
        case 0xC90B5928E300DA7FULL:
        return 1;
        default:return 0;
    }
}
static int allowed_model(u64 m){return legacy_model(m)||experimental_model(m)||craft_kind253(m);}
/* 09L: catalog-confirmed models still require positive runtime validation. */
#define MODEL_VALID 0xF848F103C6D37271ULL
#define MODEL_VEHICLE 0xD21824F5CAB09D98ULL
static int model_runtime_strict(u64 m){
    if(!allowed_model(m)||!exists_native(MODEL_VALID)||!exists_native(MODEL_VEHICLE))return 0;
    init(MODEL_VALID);push(m);u64 *r=call();if(!r||!(u32)r[0])return 0;
    init(MODEL_VEHICLE);push(m);r=call();return r&&((u32)r[0])!=0;
}
static int model_runtime_ok(u64 m){
    if(!allowed_model(m))return 0;
    if(craft_kind253(m))return model_runtime_strict(m);
    if(!experimental_model(m)&&m!=0xC5DFEB180225A12AULL&&m!=0xAC66DA55BED1EB5FULL&&m!=0x98616824B640027AULL&&m!=0x233129AD7F008CCFULL&&m!=0xB6D4DCD1E5ACCBE0ULL)return 1;
    return model_runtime_strict(m);
}
static u64 mailbox_model(In v){return fl(v.ep.x)|(fl(v.ep.y)<<32);}
/* 1 exact local registration, 0 unknown, -1 reused GUID or corrupt size. */
static int managed_craft253(Ent e,u64 m){
    if(created_count>CREATED_LIMIT)return -1;
    for(u32 i=0;i<created_count;i++)
        if(equal(created_cars[i],e))return created_models[i]==m?1:-1;
    return 0;
}
/* Shared managed-GUID policy. A new road model may only follow a
   confirmed driver. The other player can never claim a local vehicle. */
static int managed_driver257(u64 model){return craft_kind253(model)||road_class257(model);}
static int craft_driver253(In v){
    /* state 2, driver -1, no sharing bit or unknown flags */
    return v.jump_event==0x2ffu&&proxy_expected_model&&nz(ped)&&exists(ped)&&
           entity_model(ped)==proxy_expected_model&&exists_native(SETVELOCITY)&&
           exists_native(ROTATION)&&exists_native(SETROT);
}
static float craft_clearance253(int kind){return kind==3?12.f:kind==4?8.f:3.5f;}
static int mailbox_seat(In v){return (int)(signed char)(v.jump_event&255);}
static int seat_valid(int seat,u32 count){return count>=1&&count<=8&&seat>=-1&&seat<(int)count-1;}
static int driver_seat257(int seat,u32 count){
    if(road_class257(car_model))return seat==-1&&count>=1&&count<=seat_limit257(car_model);
    return seat_valid(seat,count);
}
static Ent ped_car(Ent who,u64 id){init(id);ent(who);push(0);return result_ent();}
/* A failed read and an empty seat have different meanings. A nil GUID
   proves absence only when the native actually returned a result. */
static int read_vehicle253(Ent who,u64 id,Ent *out){
    init(id);ent(who);push(0);u64 *r=call();if(!r)return 0;
    *out=(Ent){r[0],r[1]};return 1;
}
static int read_occupant253(Ent e,int seat,Ent *out){
    init(OCCUPANT);ent(e);push((u32)seat);u64 *r=call();if(!r)return 0;
    *out=(Ent){r[0],r[1]};return 1;
}
/* Paint only uses this for positive equality against an existing driver. */
static Ent occupant(Ent e,int seat){Ent who;return read_occupant253(e,seat,&who)?who:(Ent){0,0};}
static int sitting_in(Ent who,Ent e){init(SITTING);ent(who);ent(e);u64 *r=call();return r&&((u32)r[0])!=0;}
static int seat_matches253(Ent who,Ent e,int seat){
    init(SITTING);ent(who);ent(e);u64 *r=call();
    if(!r||((u32)r[0]!=0)!=(seat!=99))return 0;
    Ent current;
    return read_vehicle253(who,VEHICLE_IN,&current)&&equal(current,e)==(seat!=99);
}
/* 99 means absent. Every occupant is checked, not just passenger count. */
static int occupancy(Ent e,u32 count,int *local_seat,int *peer_seat){
    Ent player=me();*local_seat=*peer_seat=99;
    if(!nz(player)||!exists(player)||!exists(e)||!exists(ped)||equal(ped,player)||equal(e,ped)||equal(e,target)||equal(e,player)||count<1||
       (count>8&&(count>32||count>seat_limit257(entity_model(e)))))return 0;
    for(int i=-1;i<(int)count-1;i++){
        Ent who;if(!read_occupant253(e,i,&who))return 0;
        if(!nz(who))continue;
        if(equal(who,player)){if(*local_seat!=99)return 0;*local_seat=i;}
        else if(equal(who,ped)){if(*peer_seat!=99)return 0;*peer_seat=i;}
        else return 0;
    }
    /* Seat, seated state and current vehicle can disagree for a few
       updates during streaming and entry/exit. Wait for agreement. */
    if(!seat_matches253(player,e,*local_seat)||!seat_matches253(ped,e,*peer_seat))return 0;
    Ent entering;
    if(*local_seat==99&&(!read_vehicle253(player,ENTERING,&entering)||equal(entering,e)))return 0;
    return 1;
}
static u32 model_seats(u64 model){init(SEAT_COUNT);push(model);u64 *r=call();return r?(u32)r[0]:0;}
/* For an already verified local car, prefer verified live capacity over an
   unavailable model count; reject conflicting or unsupported capacities. */
static u32 vehicle_seats(Ent e,u64 model){
    u32 count=model_seats(model);
    if(road_class257(model)){
        if(!count||count>seat_limit257(model))return 0;
        if(!exists_native(MAX_PASSENGERS))return count>8?0:count;
        init(MAX_PASSENGERS);ent(e);u64 *live=call();
        return live&&(u32)live[0]==count-1?count:0;
    }
    if(count>8)return 0;
    if(exists_native(MAX_PASSENGERS)){
        init(MAX_PASSENGERS);ent(e);u64 *r=call();
        if(r){int n=(int)(u32)r[0];if(n>7)return 0;
            if(n>=1){u32 live=(u32)n+1;return count&&count!=live?0:live;}}
    }
    return count;
}
static int cruise_track253(Ent e,u64 model,u32 count){
    car=e;car_model=model;car_seats=count;car_ready=car_adopted=1;
    car_cruise=1;car_visible=0;car_engine=0;reset_ride_state();reset_seat_confirmation();
    seat_attempt_at=exit_since=exit_retry_at=car_heading_tick=0;car_diag_valid=0;car_reason=0;
    return 1;
}
static int cruise_arm(In v,int allow_shared){
    car_diag_local=car_diag_remote=99;
    u64 model=mailbox_model(v);if(car_ready||managed_driver257(model)||!allowed_model(model)||!model_runtime_ok(model)||!car_native_ok()||!sane(v.et)||!exists_native(ISVISIBLE)){car_reason=7;return 0;}
    Ent e=v.target;
    if(!nz(e)||!exists(e)||!query(ISVEH,e)||entity_model(e)!=model){e=swap(e);}
    if(group_reserved255(e)||!nz(e)||!exists(e)){car_reason=21;return 0;}if(!query(ISVEH,e)||entity_model(e)!=model){car_reason=22;return 0;}if(!query(ISVISIBLE,e)){car_reason=23;return 0;}if(!sane(coords(e))||d2(coords(e),v.et)>(allow_shared?2500.f:100.f)){car_reason=24;return 0;}
    int ls=99,rs=99;u32 count=vehicle_seats(e,model);
    if(!count){car_reason=13;return 0;}
    int valid=occupancy(e,count,&ls,&rs);car_diag_local=ls;car_diag_remote=rs;
    if(!valid||(!allow_shared&&ls!=99)){car_reason=3;return 0;}
    return cruise_track253(e,model,count);
}
/* Only probe the prospective location of a verified new creation beyond
   the local search. Never adopt an ambient or parked car at long range. */
#define CAR_PLACEMENT25 120.f
#define CAR_REBIND25 600.f
#define CAR_TRACK25 800.f
static int cruise_scan_impl(In v,int probe,Ent ignore){
    u64 model=mailbox_model(v);car_reason=7;
    u32 road=road_class257(model);
    int kind=craft_kind253(model),managed=kind||road;
    float clearance=road?road_clearance257(road):craft_clearance253(kind);
    if(road&&(!exists_native(CLOSEST_CAR)||!exists_native(PUTSEAT)))return 0;
    if(managed&&(!probe||!craft_driver253(v)||created_count>=CREATED_LIMIT||
              !exists_native(MISSION_ENTITY)))return 0;
    if(car_ready||!allowed_model(model)||!model_runtime_ok(model)||!sane(v.p)||!sane(v.v)||ab(v.v.x)>6.284f||ab(v.v.y)>6.284f||ab(v.v.z)>6.284f||!car_native_ok()||(!exists_native(NEARBY)&&!exists_native(CLOSEST_CAR))||!exists_native(ISVISIBLE))return 0;
    Ent player=me();if(!nz(player)||!exists(player)){car_reason=4;return 0;}
    Vec local=coords(player);float distance2=d2(local,v.p);
    if(!sane(local)||distance2>sq(CAR_PLACEMENT25)||(managed&&distance2<sq(clearance))||
       (distance2>1225.f&&(!probe||!exists_native(CLOSEST_CAR)))){car_reason=4;return 0;}
    u64 count=0;int scanned=0;
    if(exists_native(NEARBY)){
        _Alignas(16) u64 buf[8]={0};init(NEARBY);ent(player);push((u64)buf);call();
        if(buf[0]>=0x10000ULL&&buf[0]<=0x00007FFFFFFFFFFFULL-0x2028ULL&&read_own(buf[0]+16,&count,8)&&count<=512&&(!count||read_own(buf[0]+0x28,nearby_refs,count*sizeof(Ent))))scanned=1;
    }
    /* The managed scan may not return a readable array on some launchers.
       Query nearby positions only, then use exactly the same validation below.
       A failed/incomplete scan is NEVER permission to spawn or delete. */
    if((probe||!scanned||!count)&&exists_native(CLOSEST_CAR)){
        if(!scanned)count=0;const Vec offsets[]={{0,0,0},{1.5f,0,0},{-1.5f,0,0},{0,1.5f,0},{0,-1.5f,0}};
        for(u32 i=0;i<5;i++){
            Vec q={v.p.x+offsets[i].x,v.p.y+offsets[i].y,v.p.z};
            init(CLOSEST_CAR);vec(q);push(fl(clearance));push(0);push(70);
            u64 *r=call();if(!r){car_reason=9;return 0;}
            Ent e={r[0],r[1]};if(!nz(e))continue;
            int seen=0;for(u32 j=0;j<count;j++)if(equal(nearby_refs[j],e))seen=1;
            if(!seen){if(count>=512){car_reason=9;return 0;}nearby_refs[count++]=e;}
        }
        scanned=1;
    }
    if(!scanned){car_reason=9;return 0;}
    Ent found={0,0};Vec found_pos={0,0,0};u32 seats=model_seats(model);
    /* A zero model count can mean unloaded metadata. Permit only a
       positively validated vehicle model with a live-capacity native available
       to pass *preflight*. Binding still requires proven runtime capacity and
       empty seats; counts above the supported maximum remain rejected. */
    if((road&&(!seats||seats>seat_limit257(model)||(seats>8&&!exists_native(MAX_PASSENGERS))))||
       (!road&&(seats>8||(!seats&&(!exists_native(MAX_PASSENGERS)||!model_runtime_strict(model)))))){car_reason=13;return 0;}
    for(u32 i=0;i<(u32)count;i++){
        Ent e=nearby_refs[i];if(!nz(e)||equal(e,ignore)||equal(e,player)||equal(e,ped)||equal(e,target)||!exists(e)||!query(ISVEH,e))continue;
        if(group_reserved255(e)&&(!probe||!query(ISVISIBLE,e)))continue;
        if(probe){Vec near=coords(e);if((managed&&!sane(near))||(sane(near)&&d2(near,v.p)<=sq(clearance))){car_reason=19;return 0;}continue;}
        if(entity_model(e)!=model||!query(ISVISIBLE,e))continue;
        Vec pos=coords(e),vel,rot;int ls,rs;
        u32 live_seats=vehicle_seats(e,model);
        if(!live_seats||!sane(pos)||d2(pos,v.p)>12.25f||!vec_get(SPEED_VECTOR,e,0,&vel)||d2(vel,(Vec){0,0,0})>.0625f||!vec_get(ROTATION,e,2,&rot)||ab(rot.x)>6.284f||ab(rot.y)>6.284f||ab(rot.z)>6.284f||!occupancy(e,live_seats,&ls,&rs)||ls!=99||rs!=99)continue;
        if(angdiff(rot.x,v.v.x)>.25f||angdiff(rot.y,v.v.y)>.25f||angdiff(rot.z,v.v.z)>.25f)continue;
        if(nz(found)&&!equal(found,e)){car_reason=10;return 0;}found=e;found_pos=pos;
    }
    if(probe){car_reason=0;return 1;}
    if(!nz(found)){car_reason=11;return 0;}v.target=found;v.et=found_pos;return cruise_arm(v,0);
}
static int cruise_scan(In v){return cruise_scan_impl(v,0,(Ent){0,0});}
static int cruise_spawn_bind(In v){
    /* This GUID comes from a fresh verified console spawn, never from wire.
       Recheck area and occupants before the only initial placement write. */
    u64 model=mailbox_model(v);Ent e=v.target;
    int managed=managed_driver257(model);
    if(managed&&(!craft_driver253(v)||created_count>=CREATED_LIMIT||managed_craft253(e,model)!=0||
             !exists_native(MISSION_ENTITY))){car_reason=7;return 0;}
    if(!allowed_model(model)||!model_runtime_ok(model)||!car_native_ok()||!exists_native(ISVISIBLE)){car_reason=7;return 0;}
    if(!managed&&(!nz(e)||!exists(e)||!query(ISVEH,e)||entity_model(e)!=model))e=swap(e);
    if(group_reserved255(e)||!nz(e)||!exists(e)||!query(ISVEH,e)||entity_model(e)!=model){car_reason=8;return 0;}
    Vec local=coords(me()),old=coords(e);int ls=99,rs=99;
    car_diag_local=car_diag_remote=99;
    if(!sane(local)||!sane(old)||!sane(v.p)||!sane(v.v)||d2(local,v.p)<16.f||d2(local,v.p)>sq(CAR_PLACEMENT25)||d2(local,old)>900.f||!sane(v.et)||d2(old,v.et)>100.f||
       ab(v.v.x)>6.284f||ab(v.v.y)>6.284f||ab(v.v.z)>6.284f){car_reason=24;return 0;}
    u32 count=vehicle_seats(e,model);if(!count){car_reason=13;return 0;}
    int valid=occupancy(e,count,&ls,&rs);car_diag_local=ls;car_diag_remote=rs;
    if(!valid||ls!=99||rs!=99){car_reason=3;return 0;}
    if(!cruise_scan_impl(v,1,e))return 0;
    if(car_ready){car_reason=7;return 0;}
    if(managed){
        /* Probe and placement may see different streaming snapshots.
           Recheck the same local GUID and seats before the first write. */
        if(entity_model(e)!=model||(road_class257(model)&&vehicle_seats(e,model)!=count)||
           !occupancy(e,count,&ls,&rs)||ls!=99||rs!=99){car_reason=3;return 0;}
        init(MISSION_ENTITY);ent(e);push(1);push(1);if(!call()){car_reason=7;return 0;}
        created_cars[created_count]=e;created_models[created_count++]=model;
    }
    /* New async-created vehicles may begin invisible. Existing adoption still
       requires visibility; this fresh local GUID gets its own visible state. */
    setpos(e,v.p);init(SETROT);ent(e);vec(v.v);push(2);push(1);call();
    flag(VIS,e,1);
    if(!managed&&exists_native(MISSION_ENTITY)&&created_count<CREATED_LIMIT){
        int seen=0;for(u32 i=0;i<created_count;i++)if(equal(created_cars[i],e))seen=1;
        if(!seen){init(MISSION_ENTITY);ent(e);push(1);push(1);call();created_cars[created_count]=e;created_models[created_count++]=model;}
    }
    cruise_track253(e,model,count);car_last_tick=GetTickCount64();return 1;
}
static int cruise_recover_bind(In v){
    u64 model=mailbox_model(v);Ent e=v.target;
    int managed=managed_driver257(model);
    if(managed&&(!craft_driver253(v)||managed_craft253(e,model)!=1)){car_reason=7;return 0;}
    if(car_ready||!allowed_model(model)||!model_runtime_ok(model)||!car_native_ok()||!exists_native(ISVISIBLE)){car_reason=7;return 0;}
    if(!managed&&(!nz(e)||!exists(e)||!query(ISVEH,e)||entity_model(e)!=model))e=swap(e);
    if(group_reserved255(e)||!nz(e)||!exists(e)){car_reason=21;return 0;}
    if(!query(ISVEH,e)||entity_model(e)!=model){car_reason=22;return 0;}
    Vec old=coords(e),local=coords(me());int ls=99,rs=99;
    car_diag_local=car_diag_remote=99;
    if(!sane(old)||!sane(local)||!sane(v.p)||d2(local,v.p)>sq(CAR_REBIND25)||
       d2(local,old)>sq(CAR_TRACK25)||d2(old,v.p)>6400.f||
       /* A distant local entity does not identify a nearby network car. */
       (d2(local,old)>6400.f&&d2(old,v.p)>100.f)){car_reason=24;return 0;}
    u32 count=vehicle_seats(e,model);if(!count){car_reason=13;return 0;}
    int valid=occupancy(e,count,&ls,&rs);car_diag_local=ls;car_diag_remote=rs;
    if(!valid||ls!=99||rs!=99){car_reason=3;return 0;}
    if(managed){
        if(d2(old,v.p)>100.f){car_reason=24;return 0;}
        /* Recovery is read-only. Visibility follows verified driver seating. */
        return cruise_track253(e,model,count);
    }
    /* The previously verified GUID is already this remote identity. If it is
       close to the desired pose, rearm without any position write or scan. */
    if(d2(old,v.p)<=100.f||d2(local,old)>900.f||d2(local,v.p)<16.f||d2(local,v.p)>sq(CAR_PLACEMENT25)){
        flag(VIS,e,1);v.target=e;v.et=old;
        int ok=cruise_arm(v,0);
        if(ok&&exists_native(MISSION_ENTITY)&&created_count<CREATED_LIMIT){
            int seen=0;for(u32 i=0;i<created_count;i++)if(equal(created_cars[i],e))seen=1;
            if(!seen){init(MISSION_ENTITY);ent(e);push(1);push(1);call();created_cars[created_count]=e;created_models[created_count++]=model;}
        }
        return ok;
    }
    /* Reuse the original spawn validation, with *current* coordinates. No new
       entity is created, and an occupied/blocked location stays untouched. */
    v.target=e;v.et=old;return cruise_spawn_bind(v);
}
/* 0 verified clear, 1 still seated, 2 entry without a seat, -1 ambiguous.
   A NULL native result is not proof of an empty seat. Never transfer an
   exit to a different ped/vehicle if an entity changes while streaming. */
static int exit_read252(void){
    Ent player=me();
    if(!nz(player)||!exists(player)||!nz(ped)||equal(ped,player)||equal(ped,target)||
       equal(ped,car)||equal(car,player)||equal(target,car)||!exists(ped)||
       (proxy_expected_model&&entity_model(ped)!=proxy_expected_model))return -1;
    init(VEHICLE_IN);ent(ped);push(0);u64 *res=call();if(!res)return -1;
    Ent current={res[0],res[1]};
    init(ENTERING);ent(ped);push(0);res=call();if(!res)return -1;
    Ent entering={res[0],res[1]};
    if((nz(current)&&!equal(current,car))||(nz(entering)&&!equal(entering,car)))return -1;
    if(!nz(car)||!exists(car))return (!nz(current)&&!nz(entering))?0:-1;
    if(!query(ISVEH,car)||entity_model(car)!=car_model||car_seats<1||car_seats>seat_limit257(car_model))return -1;
    init(SITTING);ent(ped);ent(car);res=call();if(!res)return -1;
    int sitting=(u32)res[0]!=0,ls=99,rs=99;
    for(int i=-1;i<(int)car_seats-1;i++){
        init(OCCUPANT);ent(car);push((u32)i);res=call();if(!res)return -1;
        Ent who={res[0],res[1]};
        if(equal(who,ped)){if(rs!=99)return -1;rs=i;}
        if(equal(who,player))ls=i;
    }
    car_diag_local=ls;car_diag_remote=rs;
    if(!sitting&&rs==99&&!nz(current))return nz(entering)?2:0;
    /* During get-in/out animations the seat and the entity can lag each
       other. Recheck next time, never restart an in-progress animation. */
    return sitting&&rs!=99&&equal(current,car)?1:-1;
}
static void exit_command252(int quick,u64 now){
    init(TASK_LEAVE);ent(ped);ent(car);push(quick?8:0);push(0);push(0);push(0);push(0);call();
    car_exit_calls++;exit_retry_at=now;
}
static int cruise_exit(u64 now,int force){
    if(!car_cruise||!car_ready){
        reset_seat_confirmation();reset_exit252();return 1;
    }
    int state=exit_read252();
    if(!state){
        reset_seat_confirmation();reset_exit252();seat_attempt_at=0;return 1;
    }
    if(!exit_since){reset_exit252();exit_since=now?now:1;}
    if(state<0){car_reason=27;return 0;}
    /* A cancelled entry may still have a live TASK_ENTER. Clear only the
       verified local copy and require a later, independent exit readback. */
    if(state==2){
        if(exit_stage252<3&&proxy_expected_model&&exists_native(CLEAR)&&!limp()){
            clear();exit_stage252=3;exit_retry_at=now;
        }
        car_reason=exit_stage252&&now-exit_retry_at<900?28:27;return 0;
    }
    if(!exists_native(TASK_LEAVE)){car_reason=26;return 0;}
    car_reason=12;
    if(!exit_stage252){
        flag(FREEZE,ped,0);flag(VIS,ped,1);
        int ls,rs;if(occupancy(car,car_seats,&ls,&rs)&&ls==99&&rs==-1&&exists_native(SETVELOCITY)){
            init(SETVELOCITY);ent(car);vec((Vec){0,0,0});call();
        }
        exit_command252(force,now);exit_stage252=force?2:1;
        return 0;
    }
    /* No 500 ms polling writes. Allow the game to finish its normal exit
       before a single fast retry. An interruption in sampling never jumps
       across several stages. No seat or model write in this recovery. */
    u64 age=now>=exit_retry_at?now-exit_retry_at:0;
    if(exit_stage252==1&&age>=1550){
        exit_command252(1,now);exit_stage252=2;
    }else if(exit_stage252==2&&age>=740){
        if(!proxy_expected_model||!exists_native(CLEAR)||limp()){car_reason=26;return 0;}
        clear();exit_stage252=3;exit_retry_at=now;car_reason=28;
    }else if(exit_stage252==3){
        car_reason=28;
        if(age>=180&&!limp()){
            exit_command252(1,now);exit_stage252=4;
        }
    }else if(exit_stage252>=4)car_reason=age>=600?26:28;
    return 0;
}
static int cruise_release_mode(int on_foot){
    if(!cruise_exit(GetTickCount64(),0))return 0;
    if(car_cruise){
        /* A following foot snapshot will align and reveal the replica. Keep it
           visible after confirmed exit until that snapshot, not invisible for an ACK gap. */
        if(exists(ped)&&!equal(ped,me())&&(!proxy_expected_model||entity_model(ped)==proxy_expected_model)&&!limp()){
            clear();flag(VIS,ped,on_foot);flag(FREEZE,ped,!on_foot);active=on_foot;task_on=0;
            if(on_foot){actual=coords(ped);last_remote=actual;moving_state=0;reveal_after=0;}
        }
        car_ready=car_visible=car_seats=car_adopted=0;car_cruise=car_engine=remote_seated=0;
        car_model=seat_attempt_at=exit_since=exit_retry_at=car_heading_tick=0;reset_ride_state();reset_seat_confirmation();car_diag_valid=0;
    }
    car_reason=0;return 1;
}
static int cruise_release(void){return cruise_release_mode(0);}
/* Feedback controller: remote velocity plus bounded positional error, rather than
   resetting a moving vehicle's transform every frame. Inspired by ReVIved drive_car. */
/* Refine the fast estimate before using it as a vector speed limit.
   Two Newton iterations cover diagonal travel without a libm dependency. */
static float cruise_speed(Vec v){
    float n=norm2(norm2(v.x,v.y),v.z);
    if(n<.001f)return n;
    float q=sq(v.x)+sq(v.y)+sq(v.z);
    n=.5f*(n+q/n);
    return .5f*(n+q/n);
}
/* Use a single 3D correction bound. A boat gets a gentler vertical
   correction so the local water simulation can still respond to waves. */
static Vec craft_velocity253(int kind,Vec current,Vec desired,Vec velocity,int recovering){
    Vec d={desired.x-current.x,desired.y-current.y,desired.z-current.z};
    if(kind==4)d.z=clamp(.65f*d.z,-2.f,2.f);
    float limit=kind==3?(recovering?20.f:8.f):(recovering?10.f:4.f);
    float n=cruise_speed(d),gain=kind==3?1.25f:1.f;
    if(n*gain>limit)gain=limit/n;
    return (Vec){velocity.x+gain*d.x,velocity.y+gain*d.y,velocity.z+gain*d.z};
}
/* ROTATION and SETROT use order 2. At vertical pitch there are equivalent
   Euler representations. Use the closer one instead of rolling by pi at
   every crossing. Limit the total angular step, including bank and pitch. */
static Vec craft_attitude253(int kind,Vec current,Vec desired,float dt){
    Vec d={wrapped(desired.x-current.x),wrapped(desired.y-current.y),wrapped(desired.z-current.z)};
    Vec alt={wrapped(3.141593f-desired.x-current.x),wrapped(desired.y-current.y+3.141593f),
             wrapped(desired.z-current.z+3.141593f)};
    Vec zero={0,0,0};
    if(d2(zero,alt)<d2(zero,d))d=alt;
    float step=(kind==3?3.2f:1.6f)*clamp(dt,.008f,.1f);
    float n=cruise_speed(d),gain=n>step?step/n:1.f;
    return (Vec){wrapped(current.x+d.x*gain),wrapped(current.y+d.y*gain),wrapped(current.z+d.z*gain)};
}
static Vec cruise_velocity(Vec current,Vec desired,Vec velocity){
    Vec d={desired.x-current.x,desired.y-current.y,desired.z-current.z};
    float length=norm2(d.x,d.y),speed=norm2(velocity.x,velocity.y);
    float cap=speed<.3f?1.5f:8.f;
    float k=length>0.001f?clamp(cap/length,0.f,1.f):1.f;
    Vec out={velocity.x+1.6f*k*d.x,velocity.y+1.6f*k*d.y,velocity.z+clamp(d.z,-1.5f,1.5f)};
    float horizontal=cruise_speed((Vec){out.x,out.y,0});
    if(speed<.3f&&horizontal>2.f){float f=2.f/horizontal;out.x*=f;out.y*=f;}
    float total=cruise_speed(out),received=cruise_speed(velocity);
    /* Bound only the controller's added catch-up, not the driver's velocity.
       Preserve slow traffic tuning. The two branches meet at 55 m/s. */
    float limit=received>55.f?received+4.f:clamp(received+8.f,43.f,59.f);
    if(total>limit){float f=limit/total;out.x*=f;out.y*=f;out.z*=f;}return out;
}
/* Ground models established in existing Ganado/Tempesta research only.
   For unknown vehicle classes retain the prior controller. Do not invent native hashes. */
static int ground_physics_model(u64 m){return m==CAR_MODEL||m==0xC5DFEB180225A12AULL;}
static Vec cruise_ground_velocity(Vec current,Vec desired,Vec velocity,Vec local_velocity){
    /* Preserve local vertical velocity, including gravity/suspension. Horizontal correction
       is bounded separately so a height mismatch does not generate lift. */
    current.z=desired.z=velocity.z=0.f;
    Vec out=cruise_velocity(current,desired,velocity);out.z=local_velocity.z;return out;
}
static float cruise_yaw(float actual_heading,float desired_heading,float feedforward){
    return clamp(feedforward+wrapped(desired_heading-actual_heading)*4.f,-4.f,4.f);
}
static int cruise_can_move(int ls,int rs,int seat,int state,int shared){return (ls==99||(shared&&ls>=0&&ls!=99))&&rs==-1&&seat==-1&&state==2;}
/* Position and velocity use the same finite transport envelope as the
   relay. Rate limiting acts on *changes* using the observed trajectory,
   never a fixed top speed. A lone corrupt velocity cannot command several
   kilometres/second from rest. Keep the existing association throughout. */
static int ride_vector25(Vec v){
    return sane(v)&&ab(v.x)<=10000.f&&ab(v.y)<=10000.f&&ab(v.z)<=10000.f;
}
static Vec corroborate_velocity25(Vec desired,Vec velocity,u64 now){
    float speed=cruise_speed(velocity);
    float observed=(car_diag_valid&2)&&ride_vector25(car_diag_velocity)?cruise_speed(car_diag_velocity):0;
    if(car_sample_at&&now>car_sample_at&&now-car_sample_at<=500){
        float dt=(float)(now-car_sample_at)*.001f;
        Vec d={desired.x-car_sample.x,desired.y-car_sample.y,desired.z-car_sample.z};
        /* Only motion along the reported direction counts. Avoid inferring
           velocity from an exceptionally short script tick. */
        if(dt>=.016f&&speed>.01f){
            float along=(d.x*velocity.x+d.y*velocity.y+d.z*velocity.z)/(speed*dt);
            observed=maxf(observed,along);
        }
    }
    if(!car_sample_at||now<car_sample_at||now-car_sample_at>=16){car_sample_at=now;car_sample=desired;}
    float limit=observed*1.25f+40.f;
    if(speed>limit){
        float k=limit/speed;
        velocity.x*=k;velocity.y*=k;velocity.z*=k;
    }
    return velocity;
}
/* SETENGINE is the existing validated native. The game may stop the
   engine after an occupant or streaming transition. Re-prime it once
   when confirmed driver authority resumes or a passenger gets in.
   Never change the local driver's engine, volume or radio. */
static void cruise_motor25(int ls,u64 now){
    int resume=car_last_tick&&now>car_last_tick&&now-car_last_tick>900;
    if(!car_engine){
        if(ls==99)flag(FREEZE,car,0);
        if(!craft_kind253(car_model)&&exists_native(HANDBRAKE)){init(HANDBRAKE);ent(car);push(0);call();}
    }
    if(!car_engine||resume||car_motor_seat!=ls){
        if(exists_native(SETENGINE)&&(!car_motor_at||now<car_motor_at||now-car_motor_at>=500)){
            init(SETENGINE);ent(car);push(1);push(1);push(0);call();
            car_motor_at=now;car_motor_seat=ls;
        }
    }
    car_engine=1;
}
/* A long pause can strand an otherwise valid ride beyond the controller's
   normal error envelope. Require multiple consistent commands for the same
   seated puppet, then approach by velocity only. Never reposition a rider. */
static int ride_gap25(Vec desired,Vec velocity,u64 now,float err2,float slack,int same_driver){
    if(err2<=sq(8.f)){
        car_gap_tick=car_gap_started=0;car_gap_confirmed=0;
        return 1;
    }
    if(!car_gap_confirmed&&err2<=sq(slack))return 1;
    if(!car_visible||(!remote_seated&&!same_driver)||exit_since){
        car_gap_tick=car_gap_started=0;car_gap_confirmed=0;
        return err2<=sq(slack);
    }
    float dt=now>=car_gap_tick?(float)(now-car_gap_tick)*.001f:0;
    if(!car_gap_tick||dt>.45f||dt<=0.f||d2(desired,car_gap_goal)>sq(5.f+cruise_speed(velocity)*dt*1.5f)){
        car_gap_started=now;car_gap_confirmed=0;
    }
    car_gap_goal=desired;car_gap_tick=now;
    if(now-car_gap_started>=150)car_gap_confirmed=1;
    return car_gap_confirmed;
}
static int cruise_render(In v,u64 now){
    car_diag_valid=0;car_diag_local=car_diag_remote=99;
    if(!car_ready||!car_cruise||equal(ped,me())||mailbox_model(v)!=car_model){car_reason=1;return 0;}
    /* A one-frame native lookup failure while streaming cannot invalidate
       the network ride. Do not write to, hide or evict an indeterminate
       entity. After sustained loss, ask Python to recover the exact GUID. */
    if(!exists(car)||!exists(ped)||!query(ISVEH,car)||entity_model(car)!=car_model||
       (proxy_expected_model&&entity_model(ped)!=proxy_expected_model)){
        if(!car_missing_at||now<car_missing_at)car_missing_at=now;
        car_reason=now-car_missing_at<2000?25:1;return 0;
    }
    car_missing_at=0;
    int kind=craft_kind253(car_model);
    int managed=kind||road_class257(car_model);
    if(managed&&(!craft_driver253(v)||managed_craft253(car,car_model)!=1)){
        reset_seat_confirmation();car_reason=7;return 0;
    }
    if(!ride_vector25(v.p)||!sane(v.v)||!ride_vector25(v.origin)||ab(v.v.x)>6.284f||ab(v.v.y)>6.284f||ab(v.v.z)>6.284f){car_reason=2;return 0;}
    Ent player=me();if(!nz(player)||!exists(player)){car_reason=4;return 0;}
    Vec local=coords(player),old=coords(car);float radius=car_visible?CAR_TRACK25:CAR_REBIND25;
    if(!ride_vector25(local)||!ride_vector25(old)||d2(local,v.p)>radius*radius){car_reason=4;return 0;}
    /* Protect against stale/pool-reused handles outside the old scope.
       A distant occupant must still be the verified local replica. */
    if((d2(local,v.p)>6400.f||d2(local,old)>6400.f)&&!proxy_expected_model){car_reason=25;return 0;}
    /* A delayed update can cover much more than 80m. Bound discontinuity
       using elapsed time and measured velocity. A rejected correction holds
       the seat instead of initiating TASK_LEAVE or authorizing a respawn. */
    float age=car_last_tick&&now>=car_last_tick?clamp((float)(now-car_last_tick)*.001f,0.f,4.f):0.f;
    float slack=maxf(80.f,12.f+cruise_speed(v.origin)*(.18f+age));
    if(d2(local,old)>sq(CAR_TRACK25+80.f)){car_reason=25;return 0;}
    int ls,rs,seat=mailbox_seat(v),state=(int)((v.jump_event>>8)&255),shared=(v.jump_event&65536)!=0;
    car_diag_actual=old;car_diag_desired=v.p;car_diag_valid=1;
    if(vec_get(SPEED_VECTOR,car,0,&car_diag_velocity))car_diag_valid|=2;
    if(!occupancy(car,car_seats,&ls,&rs)){
        car_gap_tick=car_gap_started=0;car_gap_confirmed=0;
        reset_seat_confirmation();car_reason=3;return 0;
    }
    car_diag_local=ls;car_diag_remote=rs;
    if(managed&&(ls!=99||(rs!=99&&rs!=-1))){
        reset_seat_confirmation();car_reason=3;return 0;
    }
    /* A lost seat read revokes motion. If the same verified driver is
       still in a previously rendered car, allow the gap timer to restart.
       The normal two independent seat reads still gate all motion. */
    int same_driver=proxy_expected_model&&cruise_can_move(ls,rs,seat,state,shared);
    if(!ride_gap25(v.p,v.origin,now,d2(old,v.p),slack,same_driver)){car_reason=25;return 0;}
    /* Preserve an already verified occupant during transient seat claims. Never move or reseat on conflicting authority. */
    if(rs!=99&&(!remote_seated||!exists_native(ISVISIBLE)||!query(ISVISIBLE,ped)))
        flag(VIS,ped,1);
    if(ls!=99&&(!shared||seat==ls||(state==2&&ls!=-1&&seat!=-1)||(state==2&&ls==-1&&seat<0))){reset_seat_confirmation();car_reason=3;return 0;}
    if(state!=1&&state!=2){car_reason=2;return 0;}
    if(state==2&&!driver_seat257(seat,car_seats)){car_reason=13;return 0;}
    if(state==2&&rs!=99&&rs!=seat){
        reset_seat_confirmation();
        /* Never force the remote driver out on a single ambiguous seat bit.
           Passenger transitions require a verified local driver. */
        if(seat>=0&&ls!=-1){car_switch_at=0;car_reason=15;return 0;}
        if(!car_switch_at||car_switch_seat!=seat||now<car_switch_seen||now-car_switch_seen>220){
            car_switch_at=now;car_switch_seat=seat;
        }else if(now-car_switch_at>=450)cruise_exit(now,0);
        car_switch_seen=now;
        car_reason=14;return 0;
    }
    car_switch_at=0;car_switch_seat=99;
    if(rs==99){
        reset_seat_confirmation();
        /* The entry animation needs the same ownership proof as PUTSEAT.
           Never pull a passenger out of their previous ride to start it. */
        if(!driver_seat257(seat,car_seats)){car_reason=state==1?17:13;return 0;}
        if(seat>=0&&ls!=-1){car_reason=15;return 0;}
        Ent current,entering,owner;
        if(!read_vehicle253(ped,VEHICLE_IN,&current)||!read_vehicle253(ped,ENTERING,&entering)){car_reason=3;return 0;}
        if(nz(current)||(nz(entering)&&!equal(entering,car))){car_reason=14;return 0;}
        if(!read_occupant253(car,seat,&owner)||nz(owner)){car_reason=3;return 0;}
        if(state==1){
            if(!nz(entering)&&exists_native(TASK_ENTER)&&d2(coords(ped),old)<=16.f&&(!seat_attempt_at||now-seat_attempt_at>=1200)){
                flag(FREEZE,ped,0);flag(VIS,ped,1);init(TASK_ENTER);ent(ped);ent(car);push(0xffffffffffffffffULL);push((u64)(long long)seat);push(fl(1.f));push(1);call();seat_attempt_at=now;
            }
            car_reason=17;return 0;
        }
        if(!exists_native(PUTSEAT)){car_reason=13;return 0;}
        if(!seat_attempt_at||now-seat_attempt_at>=750){
            clear();flag(FREEZE,ped,0);flag(VIS,ped,1);init(PUTSEAT);ent(ped);ent(car);push((u64)(long long)seat);call();seat_calls++;seat_attempt_at=now;
        }
        if(!read_occupant253(car,seat,&owner)||!equal(owner,ped)){car_reason=16;return 0;}rs=seat;
    }
    if(state!=2||rs!=seat||!sitting_in(ped,car)){reset_seat_confirmation();car_reason=16;return 0;}
    /* Visibility was already checked immediately after occupancy, or set
       in PUTSEAT above. Do not mark the same ped dirty twice per frame. */
    car_diag_remote=rs;active=0;task_on=0;moving_state=0;
    /* Independent readback on a later native update before granting motion authority.
       A different seat or an unconfirmed sitting state invalidates the candidate. */
    if(seat_confirm_index!=seat||!seat_confirm_at||now<seat_confirm_at){reset_seat_confirmation();seat_confirm_index=seat;seat_confirm_at=now;car_reason=16;return 0;}
    if(now-seat_confirm_at<16){car_reason=16;return 0;}
    if(!remote_seated)seat_confirmations++;remote_seated=1;reset_exit252();
    /* Do not drive an invisible replica. Never change visibility of a locally driven car. */
    if(exists_native(ISVISIBLE)&&!query(ISVISIBLE,car)){
        if(ls==99||(shared&&ls>=0&&seat==-1))flag(VIS,car,1);
        if(!query(ISVISIBLE,car)){car_reason=20;return 0;}
    }
    Vec occupied_position=coords(ped);
    actual=ride_vector25(occupied_position)&&d2(occupied_position,old)<=sq(12.f)?occupied_position:old;
    if(cruise_can_move(ls,rs,seat,state,shared)){
        Vec current;int has_rot=vec_get(ROTATION,car,2,&current)&&valid_heading(current.x)&&valid_heading(current.y)&&valid_heading(current.z);
        if(kind&&!has_rot){car_reason=18;return 0;}
        cruise_motor25(ls,now);
        v.origin=corroborate_velocity25(v.p,v.origin,now);
        float err=d2(old,v.p);float speed2=d2(v.origin,(Vec){0,0,0});
        if(err>.04f||speed2>.04f){
            /* On a large gap catch up gradually, never snap a local occupant. */
            if(exists_native(SETVELOCITY)){
                Vec velocity;
                if(kind){
                    velocity=craft_velocity253(kind,old,v.p,v.origin,car_gap_confirmed);
                }else if(ground_physics_model(car_model)){
                    if(!(car_diag_valid&2)){car_reason=18;return 0;}
                    velocity=cruise_ground_velocity(old,v.p,v.origin,car_diag_velocity);
                }else velocity=cruise_velocity(old,v.p,v.origin);
                /* Recover a stranded empty-local ride without a teleport.
                   Local passenger rides always keep normal correction. */
                if(!kind&&car_gap_confirmed&&ls==99&&err>sq(8.f)){
                    float length=norm2(v.p.x-old.x,v.p.y-old.y);
                    if(length>8.f){
                        float correction=clamp(.65f*length,2.f,20.f)/length;
                        velocity.x=v.origin.x+correction*(v.p.x-old.x);
                        velocity.y=v.origin.y+correction*(v.p.y-old.y);
                    }
                }
                init(SETVELOCITY);ent(car);vec(velocity);call();car_velocity_writes++;
            }else{car_reason=18;return 0;}
        }else if(exists_native(SETVELOCITY)){
            /* Brake residual velocity only if the remote driver is stationary. */
            Vec moving;if(vec_get(SPEED_VECTOR,car,0,&moving)){
                int ground=ground_physics_model(car_model);
                if((ground?moving.x*moving.x+moving.y*moving.y:d2(moving,(Vec){0,0,0}))>.09f){init(SETVELOCITY);ent(car);vec((Vec){0,0,ground?moving.z:0.f});call();}
            }
        }
        if(kind){
            Vec rot=craft_attitude253(kind,current,v.v,age);
            if(d2(rot,current)>.000001f){
                init(SETROT);ent(car);vec(rot);push(2);push(1);call();
            }
        }else if(has_rot){
            float heading_error=wrapped(v.v.z-current.z),turn=0.f;
            if(car_heading_tick&&now>car_heading_tick&&now-car_heading_tick<300){
                turn=clamp(wrapped(v.v.z-car_target_heading)/((float)(now-car_heading_tick)*.001f),-3.f,3.f);
            }
            car_target_heading=v.v.z;car_heading_tick=now;
            if(exists_native(SETSPIN)){
                int spinning=ab(heading_error)>.02f||ab(turn)>.02f||speed2>.09f;
                if(spinning||spin_active252){
                    init(SETSPIN);ent(car);vec((Vec){0,0,spinning?cruise_yaw(current.z,v.v.z,turn):0.f});call();car_spin_calls++;
                    spin_active252=spinning;
                }
            }else if(ab(heading_error)>.25f&&ls==99){
                Vec rot={current.x,current.y,wrapped(current.z+clamp(heading_error,-.10f,.10f))};
                init(SETROT);ent(car);vec(rot);push(2);push(1);call();
            }
        }
    }else{
        /* No remembered motion authority across a driver handoff. */
        car_engine=0;car_motor_seat=99;car_sample_at=0;spin_active252=0;
    }
    car_coasting=0;
    car_visible=1;car_last_tick=now;car_steps++;car_reason=0;return 1;
}
/* An idle mailbox can also mean the local game is paused. Stop coasting
   once, without touching any local occupant or clearing the ride. */
static void coast_stop25(u64 now){
    if(managed_driver257(car_model)&&managed_craft253(car,car_model)!=1)return;
    if(car_coasting||!car_cruise||!car_ready||!car_visible||!car_last_tick||
       now<car_last_tick||now-car_last_tick<=450||!exists(car)||!exists(ped)||
       !query(ISVEH,car)||entity_model(car)!=car_model||!exists_native(SETVELOCITY)||
       (proxy_expected_model&&entity_model(ped)!=proxy_expected_model))return;
    int ls,rs;
    if(!occupancy(car,car_seats,&ls,&rs)||ls!=99||rs!=-1||!sitting_in(ped,car))return;
    Vec vv;if(!vec_get(SPEED_VECTOR,car,0,&vv)||!ride_vector25(vv))return;
    int ground=ground_physics_model(car_model);
    if((ground?vv.x*vv.x+vv.y*vv.y:d2(vv,(Vec){0,0,0}))>.09f){
        init(SETVELOCITY);ent(car);vec((Vec){0,0,ground?vv.z:0.f});call();
    }
    car_coasting=1;
}
static int traffic_live254(u64 now){
    if(!armed||!input)return 0;
    const volatile u64 *at=(const volatile u64 *)((const volatile unsigned char*)input+TRAFFIC_TICK254);
    u64 t=__atomic_load_n(at,__ATOMIC_ACQUIRE);
    /* A fresh 150 ms heartbeat covers waiting and gameplay even if no remote
       pose exists. A zero, abandoned or suspended runner cannot keep the
       suppression alive. Allow one concurrent clock tick while reading. */
    return t && (t>now?t-now<=16:now-t<1500);
}
static int density_checked254;
static void quiet_city(void){
    /* Per-frame multipliers only: no deletes, no persistent population patch. */
    static const u64 ids[]={0x20E10293D13ADD21ULL,0x5E3FC76785AA9EBCULL,0x03D84ECC9F9C8B14ULL,0x6F1E15F3E06E2BBBULL,0x1DF591DA54F2AAC0ULL,0xC729E2B501205689ULL,0xFA3FF61B2CBDA50CULL};
    /* The loaded hook's native set is stable for this attachment. Do not
       poll missing optional calls on the game thread every frame. */
    if(!density_checked254){
        for(u32 i=0;i<sizeof(ids)/sizeof(ids[0]);i++)
            if(exists_native(ids[i]))density_native_mask|=1u<<i;
        density_checked254=1;
    }
    for(u32 i=0;i<sizeof(ids)/sizeof(ids[0]);i++)
        if(density_native_mask&(1u<<i)){init(ids[i]);push(0);call();}
}
/* Visual-only vehicle. Never move a car containing/being entered by the local player
   or any other entity. Distance is a local rendering budget, never a join anchor. */
static Vec bounded_car_step(Vec old,Vec p,float dt){
    Vec d={p.x-old.x,p.y-old.y,p.z-old.z};float limit=35.f*clamp(dt,.016f,.10f)+.40f;
    float length=norm2(norm2(d.x,d.y),d.z);float k=length>limit?limit/length:1.f;
    return (Vec){old.x+d.x*k,old.y+d.y*k,old.z+d.z*k};
}
static int render_car(In v,u64 now){
    if(!car_ready||!exists(car)){car_ready=car_visible=0;car_reason=1;return 0;}
    if(car_adopted&&(!exists_native(ISVISIBLE)||!query(ISVISIBLE,car))){car_reason=1;return 0;}
    if(equal(ped,me())||equal(target,me())||!car_empty()){car_reason=3;return 0;}
    if(!sane(v.p)||!(ab(v.v.x)<=6.284f&&ab(v.v.y)<=6.284f&&ab(v.v.z)<=6.284f)){car_reason=2;return 0;}
    Vec local=coords(me());if(!stream_near(local,v.p,car_visible)){car_reason=4;return 0;}
    Vec old=coords(car);if(!sane(old)){car_reason=1;return 0;}
    Vec next=v.p;
    if(car_visible||car_adopted){
        if(d2(old,v.p)>324.f||!stream_near(local,old,1)){car_reason=5;return 0;}
        next=bounded_car_step(old,v.p,(float)(now-car_last_tick)*.001f);
    }
    if(active){if(!exists(ped))active=0;else if(!stream_hide()){car_reason=6;return 0;}}
    setpos(car,next);init(SETROT);ent(car);vec(v.v);push(2);push(1);call();car_steps++;
    if(!car_visible){if(!car_adopted)flag(VIS,car,1);car_visible=1;}car_last_tick=now;car_reason=0;return 1;
}
static int zero_position(Vec p){return ab(p.x)<=.01f&&ab(p.y)<=.01f&&ab(p.z)<=.01f;}
static int verify_proxy_position(Ent e,Vec p,Vec expected,Vec local,u64 model){
    if(!sane(p)||!sane(expected)||zero_position(p))return 0;
    if(!zero_position(expected))return d2(p,expected)<.36f;
    /* A console zero is NOT an identity. Independently validate the exact local
       GUID, expected model, hidden state and loaded position close to the player.
       No position/visibility write is made in this fallback. */
    return model && exists_native(MODEL)&&exists_native(ISVISIBLE)&&
           entity_model(e)==model&&!query(ISVISIBLE,e)&&d2(p,local)<=900.f;
}
static int verify(Ent a,Ent b,Vec ep,Vec et,Vec o,u64 remote_model){
    if(group_reserved255(a)||group_reserved255(b))return 0;
    Ent player=me();if(equal(a,b)||equal(a,player)||equal(b,player)||(!player.a&&!player.b)||!exists(player)||!exists(a)||!exists(b))return 0;
    Vec p=coords(a),t=coords(b),q=coords(player);(void)o;
    if(!sane(q)||zero_position(q))return 0;
    if(remote_model!=0x6B13B6B43F959856ULL&&remote_model!=0xFBF1DAE41545B75DULL)remote_model=0;
    return verify_proxy_position(a,p,ep,q,remote_model)&&verify_proxy_position(b,t,et,q,0xFBF1DAE41545B75DULL);
}
/* Keep the invisible, verified task target in the loaded local area during a
   vehicle ride. Never reposition either player or any vehicle here. */
static void keep_hidden_target_near(void){
    Ent player=me();
    if(!nz(player)||!nz(target)||equal(target,player)||equal(target,ped)||equal(target,car)||!exists(player)||!exists(target)||
       !exists_native(MODEL)||!exists_native(ISVISIBLE)||entity_model(target)!=0xFBF1DAE41545B75DULL)return;
    init(ISVISIBLE);ent(target);u64 *visible=call();if(!visible||(u32)visible[0])return;
    Vec local=coords(player),old=coords(target);
    if(!sane(local)||!sane(old)||zero_position(local)||zero_position(old))return;
    /* During a vehicle session the private, permanently hidden navigation helper
       must not be a physical obstacle. Confirm it is not seated or entering first.
       Never disable collision for a player, rendered puppet or any car. */
    if(car_cruise){
        if(!exists_native(COLLISION)||!exists_native(VEHICLE_IN)||!exists_native(ENTERING))return;
        init(VEHICLE_IN);ent(target);push(0);u64 *r=call();if(!r||r[0]||r[1])return;
        init(ENTERING);ent(target);push(0);r=call();if(!r||r[0]||r[1])return;
        if(!equal(target,collision_disabled_helper)){init(COLLISION);ent(target);push(0);push(0);push(0);call();collision_disabled_helper=target;}
    }
    if(d2(local,old)<=144.f)return;
    /* Hidden helper only; keep it frozen and beside the local streaming origin. */
    local.x+=1.0f;flag(FREEZE,target,1);setpos(target,local);
}
/* Prevent the owned hidden replica from being stranded at a previous streaming
   origin during long rides. Never touch a visible, seated or entering ped. */
static int keep_hidden_ped_near(void){
    Ent player=me();
    if(active||car_cruise||proxy_missing||!proxy_expected_model||!nz(player)||!nz(ped)||
       equal(ped,player)||equal(ped,target)||!exists(player)||!exists(ped)||limp()||
       !exists_native(MODEL)||!exists_native(ISVISIBLE)||!exists_native(VEHICLE_IN)||!exists_native(ENTERING)||
       entity_model(ped)!=proxy_expected_model)return 0;
    init(ISVISIBLE);ent(ped);u64 *r=call();if(!r||(u32)r[0])return 0;
    init(VEHICLE_IN);ent(ped);push(0);r=call();if(!r||r[0]||r[1])return 0;
    init(ENTERING);ent(ped);push(0);r=call();if(!r||r[0]||r[1])return 0;
    Vec local=coords(player),old=coords(ped);
    if(!sane(local)||!sane(old)||zero_position(local)||zero_position(old)||d2(local,old)<=576.f)return 0;
    local.x+=1.0f;flag(FREEZE,ped,1);setpos(ped,local);hidden_resyncs++;return 1;
}
/* This invisible helper is never a motion source during a ride. Keep
   its residency checks below 13 Hz while validating every actual write. */
static void helper_tick252(u64 now){
    if(helper_at252&&now>=helper_at252&&now-helper_at252<80)return;
    helper_at252=now;keep_hidden_target_near();
}
static int read_input(In *v){
    u32 a=__atomic_load_n(&input->seq,__ATOMIC_ACQUIRE);if(!a||(a&1))return 0;
    volatile const unsigned char *src=(volatile const unsigned char*)input;unsigned char *dst=(unsigned char*)v;
    for(u32 i=0;i<sizeof(In);i++)dst[i]=src[i];
    __atomic_thread_fence(__ATOMIC_ACQUIRE);return a==__atomic_load_n(&input->seq,__ATOMIC_ACQUIRE)&&v->seq==a;
}
static void tag_position25(Vec,int,int,u64);
static void publish(u32 status,u32 ack,u32 error){
    tag_position25(actual, car_cruise && remote_seated,
        armed && !proxy_missing && !error && ((status==2 && active && !car_cruise) ||
         (status==4 && car_cruise && car_ready && car_visible && remote_seated &&
           !exit_since && GetTickCount64()-car_last_tick<=450)), GetTickCount64());
    u32 n=__atomic_load_n(&output->seq,__ATOMIC_RELAXED);n=(n&~1u)+1u;
    __atomic_store_n(&output->seq,n,__ATOMIC_SEQ_CST);
    output->status=status;output->ack=ack;output->corrections=corrections;output->tick=GetTickCount64();
    output->ped.x=actual.x;output->ped.y=actual.y;output->ped.z=actual.z;
    output->target.x=goal.x;output->target.y=goal.y;output->target.z=goal.z;
    output->walking=walking;output->ticks=ticks;output->tasks=tasks;output->error=error;output->heading=last_heading;output->heading_valid=heading_valid;output->heading_writes=heading_writes;output->soft_steps=soft_steps;output->blend_writes=blend_writes;output->rate_writes=rate_writes;output->jump_calls=jump_calls;output->jump_observed=jump_observed;output->jump_refusals=jump_refusals;output->hidden_resyncs=hidden_resyncs;output->stream_hides=stream_hides;output->stream_reason=stream_reason;output->car_reason=car_reason;output->car_steps=car_steps;
    volatile u64 *car_out=(volatile u64*)((volatile unsigned char*)input+256);car_out[0]=car_ready?car.a:0;car_out[1]=car_ready?car.b:0;
    volatile u32 *diag=(volatile u32*)((volatile unsigned char*)input+272);diag[0]=density_native_mask;diag[1]=seat_calls;diag[2]=seat_confirmations;diag[3]=car_velocity_writes;
    volatile u32 *extra=(volatile u32*)((volatile unsigned char*)input+288);
    extra[0]=car_diag_valid;extra[1]=(u32)car_diag_local;extra[2]=(u32)car_diag_remote;extra[3]=car_exit_calls;extra[4]=car_spin_calls;
    extra[5]=(u32)fl(car_diag_actual.x);extra[6]=(u32)fl(car_diag_actual.y);extra[7]=(u32)fl(car_diag_actual.z);
    extra[8]=(u32)fl(car_diag_desired.x);extra[9]=(u32)fl(car_diag_desired.y);extra[10]=(u32)fl(car_diag_desired.z);
    extra[11]=(u32)fl(car_diag_velocity.x);extra[12]=(u32)fl(car_diag_velocity.y);extra[13]=(u32)fl(car_diag_velocity.z);
    __atomic_store_n(&output->seq,n+1,__ATOMIC_RELEASE);
}
static void release_created_cars(void){
    if(created_count&&exists_native&&exists_native(MISSION_ENTITY)&&car_native_ok()){
        for(u32 i=0;i<created_count;i++){
            Ent e=created_cars[i];u64 m=created_models[i];int ls,rs;
            if(nz(e)&&exists(e)&&query(ISVEH,e)&&entity_model(e)==m&&
               occupancy(e,vehicle_seats(e,m),&ls,&rs)&&ls==99&&rs==99){
                init(MISSION_ENTITY);ent(e);push(0);push(0);call();
            }
        }
    }
    created_count=0;
}
static void stop(void){if(car_cruise&&!cruise_release())return;hide_car();release_created_cars();if(armed&&active&&exists(ped)&&!equal(ped,me())&&!limp()){if(exists_native(RATE))scalar_ped(RATE,1.f);clear();flag(FREEZE,ped,1);flag(VIS,ped,0);}active=0;task_on=0;moving_state=0;holding=0;}
#include "paint24.h"
#include "marker24.h"
#include "group251_peds.h"
#include "traffic258.h"
static void detach_map(void){density_checked254=0;recovery_seen252=car_poll_at=0;reset_ride_state();mark_close24();paint24_close();collision_disabled_helper=(Ent){0,0};created_count=0;if(input)UnmapViewOfFile((const void*)input);if(mapping)CloseHandle(mapping);input=0;output=0;mapping=0;armed=0;active=0;holding=0;proxy_missing=0;last_seq=0;corrections=0;ticks=0;tasks=0;walking=0;task_on=0;still_since=0;last_task=0;last_correction=0;moving_state=0;last_speed=0;heading_valid=0;heading_writes=0;last_heading_write=0;last_heading=0;soft_steps=blend_writes=rate_writes=0;last_blend_write=0;last_controller=last_direct=up_count=jump_armed=0;airborne_until=last_jump=last_ground=car_last_tick=0;car_ready=car_visible=car_seats=car_adopted=0;car_cruise=car_engine=remote_seated=0;car_model=seat_attempt_at=exit_since=0;reset_seat_confirmation();density_native_mask=seat_calls=seat_confirmations=car_velocity_writes=car_diag_valid=car_exit_calls=car_spin_calls=0;car_heading_tick=0;car_diag_local=car_diag_remote=99;gait_filtered=0;last_jump_event=jump_calls=jump_observed=jump_refusals=hidden_resyncs=stream_hides=stream_reason=car_reason=car_steps=jumping_previous=0;reveal_after=large_error_since=0;}
static Vec foot258;static int hold258;
static void script(void){
    for(;;){
        if(!input){
        if(!ready_probe26()){waitms(48);continue;}
        mapping=OpenFileMappingA(6,0,MAPNAME);
        if(mapping){
            input=(volatile In*)MapViewOfFile(mapping,6,0,0,344);
            if(input){
                output=(volatile Out*)((volatile unsigned char*)input+128);
                ready_close26();
            }else{
                CloseHandle(mapping);
                mapping=0;
            }
        }
        if(!input){waitms(ready_event26?48:157);continue;}
    }
        In v;u64 now=GetTickCount64();
        if(armed){mark_poll24(now);if(!proxy_missing&&!car_cruise)paint24_poll();}
        int fresh=read_input(&v)&&v.seq!=last_seq;
        if((!fresh||v.mode!=3)&&traffic_live254(now))quiet_city();
        /* A script thread can be suspended indefinitely in the pause menu.
           Restart its inactivity grace upon resumption, not the freshness of
           any queued pose. Explicit mode 3 still shuts down immediately. */
        if(armed&&car_cruise&&car_poll_at&&now>car_poll_at&&now-car_poll_at>650)last_input=now;
        car_poll_at=now;
        int riding258=t258_ride(now);
        if(!fresh){
            if(armed&&car_cruise&&now-car_last_tick>450)coast_stop25(now);
            if(armed&&now-last_input>(car_cruise?8000U:900U)&&(active||car_visible||car_cruise)){
                if(car_cruise&&!cruise_release()&&(!exit_since||now-exit_since<3500)){waitms(0);continue;}
                int ok=hide_car()&&(!active||!exists(ped)||!limp());
                stop();publish(ok?3:10,last_seq,ok?1:22);mark_stop24();detach_map();waitms(1000);
            }else waitms(0);
            continue;
        }
        last_seq=v.seq;now=GetTickCount64();car_diag_valid=0;
        if(v.mode==2&&sane(v.p)){foot258=v.p;hold258=1;}else if(v.mode!=4)hold258=0;
        if(v.mode==3&&ride258==1){t258_leave(now,1);u64 end=now+1500;while(sitting_in(ped,ride_car258)&&GetTickCount64()<end)waitms(0);t258_ride_end();}
        if(v.mode==3){if(car_cruise){u64 deadline=now+3200;while(!cruise_release()&&GetTickCount64()<deadline)waitms(0);}int safe=hide_car()&&(!active||!exists(ped)||!limp());stop();publish(safe?3:10,v.seq,safe?0:22);mark_stop24();detach_map();waitms(1000);continue;}
        if(v.sent>now+5 || (now>=v.sent&&now-v.sent>900)){
            if(armed&&car_cruise&&now-last_input<=8000){
                coast_stop25(now);car_reason=25;publish(4,v.seq,21);waitms(0);continue;
            }
            if(car_cruise){u64 deadline=now+3200;while(!cruise_release()&&GetTickCount64()<deadline)waitms(0);}
            int safe=hide_car()&&(!active||!exists(ped)||!limp());stop();publish(safe?3:10,v.seq,safe?8:22);mark_stop24();detach_map();waitms(1000);continue;
        }
        if(v.mode==1){
            if(!init||!push||!call||!exists_native){publish(10,v.seq,2);mark_stop24();detach_map();waitms(1000);continue;}
            const u64 ids[]={EX,POS,ME,SETPOS,VIS,FREEZE,CLEAR,FORCE,TASK,WALK,RUN};int ok=1;
            for(u32 i=0;i<sizeof(ids)/sizeof(ids[0]);i++)if(!exists_native(ids[i]))ok=0;
            if(!ok||!sane(v.ep)||!sane(v.et)||!sane(v.origin)){publish(10,v.seq,3);mark_stop24();detach_map();waitms(1000);continue;}
            Ent a=v.ped,b=v.target;
            u64 expected_model=fl(v.p.x)|(fl(v.p.y)<<32);
            if(!verify(a,b,v.ep,v.et,v.origin,expected_model)){a=swap(a);b=swap(b);if(!verify(a,b,v.ep,v.et,v.origin,expected_model)){publish(10,v.seq,4);mark_stop24();detach_map();waitms(1000);continue;}}
            ped=a;target=b;proxy_expected_model=(expected_model==0x6B13B6B43F959856ULL||expected_model==0xFBF1DAE41545B75DULL)?expected_model:0;origin=v.origin;actual=coords(ped);goal=coords(target);proxy_missing=0;armed=1;armed_at=last_input=now;publish(1,v.seq,0);waitms(0);continue;
        }
        /* Poll on a fresh script command only. While a car is bound the
           render path below first requires a successful seat read-back. */

        if(riding258&&armed&&v.mode!=1){
            /* The regular route waits while the body sits in the local car. */
            int bind=v.mode==5||v.mode==8||(v.mode>=10&&v.mode<=12)||v.mode==14||v.mode==15||v.mode==17;
            if(v.mode==13)car_reason=1;else if(v.mode==9)car_reason=0;
            last_input=now;holding=1;actual=coords(ped);publish(bind?1:4,v.seq,bind?24:v.mode==13?21:0);waitms(0);continue;
        }
        if(v.mode==5&&armed){int ok=arm_car(v);last_input=now;publish(1,v.seq,ok?0:20);waitms(0);continue;}
        if(v.mode==8&&armed){int ok=arm_car_mode(v,1);last_input=now;publish(1,v.seq,ok?0:20);waitms(0);continue;}
        if(v.mode==10&&armed){int ok=discover_car(v,now);last_input=now;publish(1,v.seq,ok?0:24);waitms(0);continue;}
        if(v.mode==11&&armed){int ok=cruise_arm(v,(v.jump_event&65536)!=0);last_input=now;publish(1,v.seq,ok?0:24);waitms(0);continue;}
        if(v.mode==12&&armed){int ok=cruise_scan(v);last_input=now;publish(1,v.seq,ok?0:24);waitms(0);continue;}
        if(v.mode==14&&armed){int ok=cruise_spawn_bind(v);last_input=now;publish(1,v.seq,ok?0:24);waitms(0);continue;}
        if(v.mode==17&&armed){int ok=cruise_recover_bind(v);last_input=now;publish(1,v.seq,ok?0:24);waitms(0);continue;}
        if(v.mode==15&&armed){int ok=cruise_scan_impl(v,1,(Ent){0,0});last_input=now;publish(1,v.seq,ok?0:24);waitms(0);continue;}
        if(v.mode==13&&armed){helper_tick252(now);last_input=now;holding=1;int ok=cruise_render(v,now);if(ok)paint24_poll();publish(4,v.seq,ok?0:21);waitms(0);continue;}
        if(v.mode==9&&armed){int ok=car_cruise?cruise_release_mode((v.jump_event&1)!=0):hide_car();if(ok){car_reason=0;car_ready=car_visible=car_seats=car_adopted=0;}last_input=now;publish(4,v.seq,ok?0:22);waitms(0);continue;}
        if(v.mode==6&&armed){
            last_input=now;holding=1;
            int ok=render_car(v,now);if(!ok&&!hide_car()){publish(4,v.seq,22);waitms(0);continue;}
            publish(4,v.seq,ok?0:21);waitms(0);continue;
        }
        if(v.mode==7&&armed){int ok=hide_car();last_input=now;holding=1;publish(4,v.seq,ok?0:22);waitms(0);continue;}
        /* Mode 4 is a fresh, explicit pause/hold. Never apply old remote movement. */
        if((v.mode==4||v.mode==16)&&armed){
            if(!proxy_missing&&(car_cruise||v.mode==16||!active))helper_tick252(now);
            if(equal(ped,me())||equal(target,me())){stop();publish(10,v.seq,6);mark_stop24();detach_map();waitms(1000);continue;}
            if(!proxies_ready252(now)){last_input=now;publish(4,v.seq,23);waitms(0);continue;}
            int relocated=keep_hidden_ped_near();
            coast_stop25(now);
            /* A received vehicle record is not proof of a locally materialized car.
               Keep the verified foot replica at its last safe position only while
               close to both the local player and the fresh remote vehicle pose.
               Never teleport it or act on an occupied/unknown vehicle. */
            if(v.mode==16&&!car_cruise&&!limp()&&!relocated){
                Vec here=coords(ped),local=coords(me());
                if(fallback_near(local,here,v.p)){
                    if(active){flag(VIS,ped,1);}
                    else if(exists_native(VEHICLE_IN)&&exists_native(SITTING)){
                        Ent old_car=ped_car(ped,VEHICLE_IN);
                        if(!nz(old_car)||!exists(old_car)||!sitting_in(ped,old_car)){
                            clear();flag(FREEZE,ped,1);flag(VIS,ped,1);active=1;task_on=0;moving_state=0;
                        }
                    }
                }else if(active)stream_hide();
            }
            if(v.mode==4&&hold258&&!active&&!car_cruise&&!car_visible&&now>=reveal_after&&!limp()&&foot_near(coords(me()),foot258,0)){
                Ent inside;
                if(read_vehicle253(ped,VEHICLE_IN,&inside)&&!nz(inside)){
                    clear();flag(FREEZE,ped,1);setpos(ped,foot258);
                    if(d2(coords(ped),foot258)<=1.f){flag(VIS,ped,1);active=1;task_on=0;moving_state=0;last_remote=foot258;}
                }
            }
            if(active&&!holding&&!car_cruise&&!limp()){clear();flag(FREEZE,ped,1);task_on=0;moving_state=0;}if(!car_cruise&&car_visible&&now-car_last_tick>1500&&!hide_car()){publish(4,v.seq,22);waitms(0);continue;}
            holding=1;last_input=now;actual=coords(ped);walking=0;publish(4,v.seq,0);waitms(0);continue;
        }
        if(v.mode!=2||!armed){publish(10,v.seq,5);mark_stop24();detach_map();waitms(1000);continue;}
        if(!sane(v.p)||!sane(v.v)||equal(ped,me())||equal(target,me())){stop();publish(10,v.seq,6);mark_stop24();detach_map();waitms(1000);continue;}
        if(!proxies_ready252(now)){last_input=now;publish(5,v.seq,23);waitms(0);continue;}
        actual=coords(ped);
        Ent local_player=me();
        if(!sane(actual)||!nz(local_player)||!exists(local_player)){stop();publish(10,v.seq,7);mark_stop24();detach_map();waitms(1000);continue;}
        Vec local=coords(local_player);
        if(!sane(local)){stop();publish(10,v.seq,7);mark_stop24();detach_map();waitms(1000);continue;}
        last_input=now;
        if(!foot_near(local,v.p,active)){
            stream_reason=1;stream_hide();publish(5,v.seq,0);waitms(0);continue;
        }
        /* Both handles were checked against me() and existence above.
           Do not reposition a distant entity after its identity changes. */
        if(!stream_near(local,v.p,active)&&!far_foot_authorized(v.v)){
            stream_reason=1;stream_hide();publish(5,v.seq,0);waitms(0);continue;
        }
        /* Discontinuous motion: reposition only the hidden, verified replica, never the local player. */
        if(active&&(d2(actual,v.p)>900.f||d2(last_remote,v.p)>36.f)){
            stream_reason=2;
            if(stream_hide()){hidden_resyncs++;reveal_after=now+150;}
            publish(5,v.seq,0);waitms(0);continue;
        }
        if(!active&&now<reveal_after){publish(5,v.seq,0);waitms(0);continue;}
        int was_holding=holding;last_input=now;last_remote=v.p;ticks++;holding=0;
        if(car_cruise&&!cruise_release()){publish(5,v.seq,22);waitms(0);continue;}if(car_visible&&!hide_car()){publish(5,v.seq,22);waitms(0);continue;}
        int natural=(v.blend_valid&2u)!=0, direct=natural&&(v.blend_valid&4u)&&exists_native(DIRECT);
        if(limp()){publish(active?2:5,v.seq,0);waitms(0);continue;}
        if(last_controller!=natural||last_direct!=direct){if(active&&task_on){clear();task_on=0;}if(active&&natural)flag(FREEZE,ped,0);last_controller=natural;last_direct=direct;gait_filtered=0;up_count=jump_armed=0;airborne_until=0;}

        if(!active){flag(VIS,ped,0);flag(VIS,target,0);flag(FREEZE,target,1);clear();flag(FORCE,ped,1);flag(FREEZE,ped,1);setpos(ped,v.p);actual=coords(ped);if(!sane(actual)||d2(actual,v.p)>1.f){publish(5,v.seq,0);waitms(0);continue;}flag(FREEZE,ped,natural?0:1);flag(VIS,ped,1);corrections++;active=1;still_since=now;last_correction=now;last_jump_event=v.jump_event;stream_reason=0;}
        /* Hysteresis prevents idle velocity noise from repeatedly starting a task. */
        float speed2=sq(v.v.x)+sq(v.v.y);
        if(speed2>.09f){moving_state=1;still_since=now;}
        else if(speed2>.0225f&&moving_state)still_since=now;
        else if(now-still_since>=250)moving_state=0;
        walking=query(WALK,ped)||query(RUN,ped);
        if(natural){
            /* Receive-only jump candidate from buffered raw PS5 motion. Never a wire action bit. */
            int jumping=exists_native(JUMPING)&&query(JUMPING,ped);
            if(jumping&&!jumping_previous)jump_observed++;jumping_previous=jumping;
            if(v.jump_event&&v.jump_event!=last_jump_event){
                last_jump_event=v.jump_event;
                if((v.blend_valid&8u)&&exists_native(JUMP)&&exists_native(JUMPING)&&now-last_jump>=900&&ab(actual.z-v.p.z)<2.3f&&h2(actual,v.p)<25.f&&!jumping){
                    flag(FREEZE,ped,0);init(JUMP);ent(ped);push(0);call();jump_calls++;last_jump=now;airborne_until=now+650;task_on=0;
                }else if(v.blend_valid&8u)jump_refusals++;
            }
            int airborne=now<airborne_until||jumping||(exists_native(FALLING)&&query(FALLING,ped));
            if(!airborne){
                float err=h2(actual,v.p);int walk_to=moving_state||err>.2025f;
                /* No visible coordinate snaps on the natural controller. Recover from
                   a sustained major divergence by hiding first, then rebasing. */
                if(emergency_snap(actual,v.p,v.v,now-last_correction)){
                    if(!large_error_since)large_error_since=now;
                    if(now-large_error_since>=400||d2(actual,v.p)>144.f){
                        stream_reason=3;if(stream_hide()){hidden_resyncs++;reveal_after=now+150;}
                        publish(5,v.seq,0);waitms(0);continue;
                    }
                }else large_error_since=0;
                if(walk_to){
                    goal=natural_goal(actual,v.p,v.v,moving_state);
                    if(!direct)setpos(target,goal);
                    float desired=natural_gait(actual,v.p,v.v,v.blend,(v.blend_valid&1u)!=0,moving_state);
                    float order=clamp(desired,1.f,3.f);
                    if(!moving_state)order=err>4.f?2.f:1.f;
                    if(renew_order(task_on,walking,now-last_task,goal,ordered_goal,order,last_speed,direct)){
                        if(!task_on)flag(FREEZE,ped,0);
                        if(direct)direct_task(goal,order);else task(order);
                        flag(FORCE,ped,1);ordered_goal=goal;task_on=1;last_task=now;last_speed=order;
                    }
                    if(now-last_blend_write>=50){
                        gait_filtered=gait_filtered<=0.f?desired:gait_filtered+clamp(desired-gait_filtered,-.18f,.18f);
                        if(exists_native(BLEND)){scalar_ped(BLEND,gait_filtered);blend_writes++;}
                        if(exists_native(RATE)){scalar_ped(RATE,clamp(1.f+along_error(actual,v.p,v.v)*.11f,.82f,1.25f));rate_writes++;}
                        last_blend_write=now;
                    }
                }else{
                    if(task_on){if(exists_native(RATE))scalar_ped(RATE,1.f);if(exists_native(BLEND))scalar_ped(BLEND,0.f);clear();task_on=0;}
                    if(was_holding)flag(FREEZE,ped,0);gait_filtered=0;
                    if(v.heading_valid&&valid_heading(v.heading)&&exists_native(HEADING)&&exists_native(SETHEADING)&&now-last_heading_write>=75){
                        init(HEADING);ent(ped);u64 *hr=call();if(hr){float h=uf((u32)hr[0]);if(h>=-6.284f&&h<=6.284f){float d=wrapped(v.heading-h);if(ab(d)>.035f){
                            if(exists_native(DESHEADING))scalar_ped(DESHEADING,v.heading);
                            else scalar_ped(SETHEADING,wrapped(h+clamp(d,-.18f,.18f)));
                            heading_writes++;last_heading_write=now;
                        }last_heading=h;heading_valid=1;}}
                    }
                }
            }
            actual=coords(ped);if(!sane(actual)){stop();publish(10,v.seq,9);mark_stop24();detach_map();waitms(1000);continue;}if(d2(actual,v.p)>144.f){stream_reason=4;if(stream_hide()){hidden_resyncs++;reveal_after=now+150;}publish(5,v.seq,0);waitms(0);continue;}
            walking=query(WALK,ped)||query(RUN,ped);publish(2,v.seq,0);waitms(0);continue;
        }
        if(moving_state){
            int experimental=(v.blend_valid&2u)!=0;
            goal=experimental?controller_goal(v.p,v.v):lead_goal(v.p,v.v);setpos(target,goal);
            float desired=task_speed(actual,v.p,v.v,v.blend,(v.blend_valid&1u)!=0);
            if(needs_correction(actual,v.p)){
                /* A coordinate write may cancel the native locomotion task. Re-arm in the same tick. */
                setpos(ped,v.p);corrections++;last_correction=now;task_on=0;
                actual=coords(ped);walking=0;
                desired=task_speed(actual,v.p,v.v,v.blend,(v.blend_valid&1u)!=0);
            }
            if(should_retask(task_on,walking,now-last_task,h2(actual,v.p),desired,last_speed)){
                if(!task_on)flag(FREEZE,ped,0);
                task(desired);flag(FORCE,ped,1);task_on=1;last_task=now;last_speed=desired;
            }
            if(now-last_blend_write>=100){
                if(exists_native(BLEND)){float gait=experimental?controller_blend(actual,v.p,v.v,v.blend,(v.blend_valid&1u)!=0):desired;scalar_ped(BLEND,gait);blend_writes++;}
                if(exists_native(RATE)){float dx=v.p.x-actual.x,dy=v.p.y-actual.y;float projection=dx*v.v.x+dy*v.v.y;scalar_ped(RATE,clamp(1.f+projection*.055f,.85f,1.15f));rate_writes++;}
                last_blend_write=now;
            }
        }else{
            if(task_on){if(exists_native(RATE))scalar_ped(RATE,1.f);clear();flag(FREEZE,ped,1);task_on=0;}
            /* Park the invisible ped away from the visible ped at rest. */
            goal=v.p;goal.x+=2.0f;setpos(target,goal);
            if(needs_correction(actual,v.p)){setpos(ped,v.p);corrections++;last_correction=now;}else if(d2(actual,v.p)>.0064f && now-last_correction>=30){setpos(ped,settle_step(actual,v.p));soft_steps++;last_correction=now;}
            /* Apply wire orientation only while idle, not during AI locomotion. */
            heading_valid=0;
            if(v.heading_valid && v.heading>=-3.152f && v.heading<=3.152f && exists_native(HEADING)&&exists_native(SETHEADING)){
                init(HEADING);ent(ped);u64 *hr=call();
                if(hr){float h=uf((u32)hr[0]);if(h>=-6.284f&&h<=6.284f){heading_valid=1;last_heading=h;float delta=v.heading-h;while(delta>3.141593f)delta-=6.283186f;while(delta<-3.141593f)delta+=6.283186f;
                    if(ab(delta)>.08f && now-last_heading_write>=150){init(SETHEADING);ent(ped);push(fl(v.heading));call();last_heading_write=now;heading_writes++;init(HEADING);ent(ped);hr=call();if(hr){float after=uf((u32)hr[0]);if(after>=-6.284f&&after<=6.284f)last_heading=after;else heading_valid=0;}else heading_valid=0;}
                }}
            }
        }
        if(moving_state)heading_valid=0;
        walking=query(WALK,ped)||query(RUN,ped);
        actual=coords(ped);goal=coords(target);
        if(!sane(actual)||!sane(goal)){stop();publish(10,v.seq,9);mark_stop24();detach_map();waitms(1000);continue;}if(d2(actual,v.p)>10.24f){stream_hide();publish(5,v.seq,0);waitms(0);continue;}
        publish(2,v.seq,0);waitms(0);
    }
}
int __stdcall DllMain(HANDLE module,u32 reason,void *reserved){(void)reserved;
    if(reason==1){HANDLE h=GetModuleHandleA("ViceHook.dll");if(!h)return 0;
        reg=(void*)GetProcAddress(h,"scriptRegister");unreg=(void*)GetProcAddress(h,"scriptUnregister");waitms=(void*)GetProcAddress(h,"scriptWait");
        init=(void*)GetProcAddress(h,"nativeInit");push=(void*)GetProcAddress(h,"nativePush64");call=(void*)GetProcAddress(h,"nativeCall");exists_native=(void*)GetProcAddress(h,"nativeExists");
        if(!reg||!unreg||!waitms)return 0;paint24_init(h);mark_init24(h);ready_init26();reg(module,script);act_init251(h,module);
        {void (*extra)(HANDLE,void(*)(void))=(void*)GetProcAddress(h,"scriptRegisterAdditionalThread");give_weapon258=(void*)GetProcAddress(h,"giveWeapon");if(extra){extra(module,t258_script);extra(module,t258_loader);}}
    }else if(reason==0){if(unreg)unreg(module);t258_close();act_detach251();ready_close26();detach_map();}return 1;
}

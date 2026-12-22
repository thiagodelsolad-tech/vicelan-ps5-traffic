#ifndef VICELAN_MARKER24_H
#define VICELAN_MARKER24_H
/* ViceHook SDK map markers. This file runs only on the plugin script
   thread, never the network thread. The peer cannot send a marker ID,
   label, sprite or style. Marker belongs to this plugin alone. */
typedef struct {float x,y,z,pad;} MapVec24;
typedef struct {u32 seq,active;u64 sent;Vec pos;u32 pad;} MarkerIn24;
_Static_assert(sizeof(MapVec24)==16 && sizeof(MarkerIn24)==32,"marker ABI");
static int (*mark_add24)(MapVec24,u32);
static int (*mark_move24)(int,MapVec24);
static int (*mark_remove24)(int);
static HANDLE mark_map24;
static volatile MarkerIn24*mark_in24;
static volatile u32*mark_out24;
static int mark_id24,mark_fail24,mark_cap24;
static u32 mark_seq24;
static Vec mark_previous256;
static u64 mark_seen24,mark_retry24,mark_open24;
/* Up to seven other lobby participants can publish positions only.
   Marker handles stay on the local script thread, separate from the actor. */
#define GROUP_LANES251 7u
#define GROUP_PAGE251 272u
typedef struct {u64 observed; Vec p; u32 slot;} GroupPosition251;
typedef struct {u32 seq,generation; GroupPosition251 position[GROUP_LANES251];u32 status[GROUP_LANES251];} GroupMarkers251;
_Static_assert(sizeof(GroupPosition251)==24&&sizeof(GroupMarkers251)+64==GROUP_PAGE251&&
               __builtin_offsetof(GroupMarkers251,status)==176,"group marker ABI");
static volatile GroupMarkers251 *group_in251;
static struct {int id;u32 slot;u64 observed,retry;Vec p;} group_pin251[GROUP_LANES251];
static GroupPosition251 group_wanted251[GROUP_LANES251];
static u32 group_generation251,group_seq251,group_active251,group_pending251,group_cursor251;
static void group_status251(u32 i,u32 status){
    if(group_in251)__atomic_store_n(&group_in251->status[i],status,__ATOMIC_RELEASE);
}
static int group_owns251(int id){
    if(group_active251)for(u32 i=0;i<GROUP_LANES251;i++)if(group_pin251[i].id==id)return 1;
    return 0;
}
static int group_stop251(u32 i,u64 now){
    int id=group_pin251[i].id;
    if(id&&(!mark_remove24||!mark_remove24(id))){
        /* Keep the only handle. A failed removal may never spawn a duplicate. */
        group_pin251[i].slot=0;
        group_pin251[i].retry=now+1000;
        group_status251(i,3);
        return 0;
    }
    group_active251&=~(1u<<i);
    group_pin251[i].id=0;group_pin251[i].slot=0;
    group_pin251[i].observed=group_pin251[i].retry=0;
    group_status251(i,0);return 1;
}
static int group_valid251(GroupPosition251 a,u64 now){
    return a.slot&&a.slot<=16&&a.observed<=now&&now-a.observed<=900&&
        a.p.x>-10000&&a.p.x<10000&&a.p.y>-10000&&a.p.y<10000&&a.p.z>-10000&&a.p.z<10000;
}
static void group_read251(u32 s,u64 now){
    u32 generation=group_in251->generation;
    GroupPosition251 pos[GROUP_LANES251];
    for(u32 i=0;i<GROUP_LANES251;i++)pos[i]=group_in251->position[i];
    __atomic_thread_fence(__ATOMIC_ACQUIRE);
    if(s!=__atomic_load_n(&group_in251->seq,__ATOMIC_RELAXED))return;
    group_seq251=s;
    int changed=group_generation251!=generation;
    group_generation251=generation;
    group_pending251=0;
    u32 seen=0,duplicates=0;
    for(u32 i=0;i<GROUP_LANES251;i++)if(pos[i].slot&&pos[i].slot<=16){
        u32 slot=1u<<pos[i].slot;duplicates|=slot&seen;seen|=slot;
    }
    for(u32 i=0;i<GROUP_LANES251;i++){
        GroupPosition251 a=pos[i];
        int valid=generation&&group_valid251(a,now)&&!(duplicates&(1u<<a.slot));
        if(now<group_pin251[i].retry)continue;
        if(group_pin251[i].id&&(changed||!valid||a.slot!=group_pin251[i].slot)&&!group_stop251(i,now))continue;
        if(!valid){group_status251(i,0);continue;}
        if(group_pin251[i].id&&a.observed<group_pin251[i].observed)continue;
        group_wanted251[i]=a;
        group_pending251|=1u<<i;
    }
}
static void group_poll251(u64 now){
    if(!group_in251)return;
    u32 s=__atomic_load_n(&group_in251->seq,__ATOMIC_ACQUIRE);
    if(!group_active251&&!group_pending251&&s==group_seq251)return;
    /* Expire on the game thread, even if the Python client stalls. */
    if(group_active251)for(u32 i=0;i<GROUP_LANES251;i++){
        if(group_pin251[i].id&&now>=group_pin251[i].retry&&
           (!group_pin251[i].slot||now<group_pin251[i].observed||now-group_pin251[i].observed>900))
            group_stop251(i,now);
    }
    if(s&&s!=group_seq251&&!(s&1u))group_read251(s,now);
    /* At most two adds or moves per tick even if all seven peers move.
       Removals bypass this budget for immediate off/expiry/disconnect. */
    u32 budget=2;
    for(u32 n=0;group_pending251&&budget&&n<GROUP_LANES251;n++){
        u32 i=group_cursor251;
        group_cursor251=(i+1)%GROUP_LANES251;
        if(!(group_pending251&(1u<<i)))continue;
        group_pending251&=~(1u<<i);
        GroupPosition251 a=group_wanted251[i];
        if(!group_valid251(a,now)||now<group_pin251[i].retry)continue;
        MapVec24 loc={a.p.x,a.p.y,a.p.z,0};
        if(group_pin251[i].id){
            Vec prev=group_pin251[i].p;
            if(loc.x!=prev.x||loc.y!=prev.y||loc.z!=prev.z){
                budget--;
                if(!mark_move24(group_pin251[i].id,loc)){
                    group_stop251(i,now);group_pin251[i].retry=now+2500;group_status251(i,3);continue;
                }
            }
        }else{
            /* A concurrent pair handover can briefly leave a primary
               marker alive. Defer the seventh spare slot until it is gone. */
            if(mark_id24&&(group_active251|(1u<<i))==((1u<<GROUP_LANES251)-1u)){
                group_pending251|=1u<<i;continue;
            }
            budget--;
            int id=mark_add24(loc,0);
            if(!id||id==mark_id24||group_owns251(id)){
                group_pin251[i].retry=now+2500;group_status251(i,3);continue;
            }
            group_pin251[i].id=id;group_pin251[i].slot=a.slot;
            group_active251|=1u<<i;
        }
        group_pin251[i].p=a.p;group_pin251[i].observed=a.observed;
        group_status251(i,1);
    }
}
static void mark_init24(HANDLE h){
    mark_add24=GetProcAddress(h,"mapMarkerAdd");
    mark_move24=GetProcAddress(h,"mapMarkerMove");
    mark_remove24=GetProcAddress(h,"mapMarkerRemove");
}
static void mark_status24(u32 state){
    if(mark_out24)__atomic_store_n(mark_out24,state,__ATOMIC_RELEASE);
}
static void mark_primary_stop24(u64 now){
    if(mark_id24&&mark_remove24){
        /* A transient script failure must not permanently disable this pin.
           Preserve its handle until removal succeeds, never create a duplicate. */
        if(!mark_remove24(mark_id24)){mark_fail24=1;mark_retry24=now+1000;mark_status24(3);return;}
        mark_id24=0;
    }
    mark_seen24=0;mark_fail24=0;mark_status24(0);
}
static void mark_stop24(void){
    mark_primary_stop24(0);
    group_pending251=0;
    for(u32 i=0;i<GROUP_LANES251;i++)if(group_pin251[i].id)group_stop251(i,0);
}
static void mark_close24(void){
    group_in251=0;
    group_seq251=group_generation251=group_active251=group_pending251=group_cursor251=0;
    for(u32 i=0;i<GROUP_LANES251;i++){
        group_pin251[i].id=0;group_pin251[i].slot=0;
        group_pin251[i].observed=group_pin251[i].retry=0;
    }
    /* Plugin unload is handled by ViceHook. Do not call a game export from DllMain. */
    if(mark_in24)UnmapViewOfFile((const void*)mark_in24);
    if(mark_map24)CloseHandle(mark_map24);
    mark_in24=0;mark_out24=0;mark_map24=0;mark_id24=mark_cap24=0;
    mark_fail24=0;mark_seq24=0;mark_seen24=mark_retry24=mark_open24=0;
}
static void mark_poll24(u64 now){
    if(!armed)return;
    if(!mark_in24){
        if(now<mark_open24)return;
        mark_open24=now+1000;
        mark_map24=OpenFileMappingA(6,0,"Local\\ViceLAN251_marker_v3");if(!mark_map24)return;
        mark_in24=MapViewOfFile(mark_map24,6,0,0,GROUP_PAGE251);
        if(!mark_in24){CloseHandle(mark_map24);mark_map24=0;return;}
        mark_out24=(volatile u32*)((volatile unsigned char*)mark_in24+32);
        group_in251=(volatile GroupMarkers251*)((volatile unsigned char*)mark_in24+64);
    }
    if(!mark_cap24)mark_cap24=(p24_has&&mark_add24&&mark_move24&&mark_remove24&&
        p24_has("mapMarkerAdd")==1&&p24_has("mapMarkerMove")==1&&p24_has("mapMarkerRemove")==1)?1:-1;
    if(mark_cap24<0){mark_status24(2);return;}
    group_poll251(now);
    if(mark_fail24){
        if(now<mark_retry24)return;
        mark_primary_stop24(now);
        if(mark_fail24)return;
    }
    if(mark_id24&&(now<mark_seen24||now-mark_seen24>750)){mark_primary_stop24(now);if(mark_fail24)return;}
    u32 s=__atomic_load_n(&mark_in24->seq,__ATOMIC_ACQUIRE);
    if(!s||s==mark_seq24||(s&1))return;
    MarkerIn24 v=*mark_in24;
    __atomic_thread_fence(__ATOMIC_ACQUIRE);
    if(s!=v.seq||s!=__atomic_load_n(&mark_in24->seq,__ATOMIC_RELAXED))return;
    mark_seq24=s;
    if(v.active!=1||v.pad||now<v.sent||now-v.sent>500||
        !(v.pos.x>-10000&&v.pos.x<10000&&v.pos.y>-10000&&v.pos.y<10000&&v.pos.z>-10000&&v.pos.z<10000)){
        mark_primary_stop24(now);return;
    }
    MapVec24 pos={v.pos.x,v.pos.y,v.pos.z,0};
    if(mark_id24){
        if((v.pos.x!=mark_previous256.x||v.pos.y!=mark_previous256.y||v.pos.z!=mark_previous256.z)
           &&!mark_move24(mark_id24,pos)){
            mark_primary_stop24(now);mark_retry24=now+2500;mark_status24(3);return;
        }
    }else{
        if(now<mark_retry24||group_active251==((1u<<GROUP_LANES251)-1u))return;
        mark_id24=mark_add24(pos,0);
        if(!mark_id24||group_owns251(mark_id24)){
            mark_id24=0;mark_retry24=now+2500;mark_status24(3);return;
        }
    }
    mark_previous256=v.pos;mark_seen24=now;mark_status24(1);
}
#endif

/* Bytes 36..63 belong to local display readback. The net client is never
   allowed to provide a rendered position or an entity id through this path. */
static void tag_position25(Vec p,int vehicle,int visible,u64 now){
    if(!mark_in24)return;
    volatile u32 *m=(volatile u32*)((volatile unsigned char*)mark_in24+36);
    u32 s=(__atomic_load_n(m,__ATOMIC_RELAXED)&~1u)+2;if(!s)s=2;
    __atomic_store_n(m,s-1,__ATOMIC_SEQ_CST);
    m[1]=(u32)now;m[2]=(u32)(now>>32);
    m[3]=(u32)fl(p.x);m[4]=(u32)fl(p.y);m[5]=(u32)fl(p.z);
    m[6]=visible&&sane(p)&&!zero_position(p)?(vehicle?2u:1u):0u;
    __atomic_store_n(m,s,__ATOMIC_RELEASE);
}

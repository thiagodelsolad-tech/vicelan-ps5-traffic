#ifndef VICELAN_PAINT24_H
#define VICELAN_PAINT24_H
/* Include in tick_bridge_08a.c after the seat and model helpers.
 * Optional public ViceHook SDK exports from sdk/abi/exports.txt, since 0.9.0.
 * A vehicle is a complete two-cell Entity. No addresses, command strings,
 * or fallback native writes for changing paint. Game calls run on the script
 * thread only. The first 64 bytes belong to the runner, the second to us.
 */
typedef struct {u32 seq,flags;u64 sent;Ent guid;u64 model;u32 rgb,request;} P24In;
typedef struct {u32 seq,status,ack,request;u64 tick;Ent local;u64 model;u32 rgb,part,verified,version;} P24Out;
_Static_assert(sizeof(Ent)==16 && sizeof(P24In)==48 && sizeof(P24Out)==64,"paint ABI");
_Static_assert(__builtin_offsetof(P24In,rgb)==40 && __builtin_offsetof(P24Out,rgb)==48,"paint offsets");
static const struct {u32 part,rgb;} p24keys[]={
    {0xb92d25d9U,0x858585},{0xe99c8fa2U,0xc8c8c8},{0x40e49872U,0x34383b},
    {0x8816e209U,0x272b30},{0xd839d454U,0x781616},{0x3faff71eU,0x9e0000},
    {0x8072baceU,0x293851},{0xd25216a1U,0xb4b4b4},{0x07446f7bU,0xd7d7d7},
    {0x7edeed60U,0x1f1f1f},{0xe3c925cdU,0xe05707},{0xcd483452U,0x0d0d0d},
    {0x789c12e4U,0x6d7b8f},{0x28fca27bU,0xbf0606},{0x187d35d3U,0x0f357d},
    {0xde15d170U,0x001329}
};
#define P24_N (sizeof(p24keys)/sizeof(p24keys[0]))
static int (*p24_get)(Ent,u32*,int);
static int (*p24_add)(Ent,u32);
static int (*p24_has)(const char*);
static u32 (*p24_version)(void);
static HANDLE p24_map;
static volatile P24In *p24_in;
static volatile P24Out *p24_out;
static u64 p24_retry,p24_attempt;
static u32 p24_last;
static P24In p24_command;
static int p24_added;
static _Alignas(16) u32 p24_parts[512];

/* 1.0.2.1 paint1_colour, also confirmed in the earlier menu.
 * Kerosene's vehicle paint notes document the read-only three-cell slot
 * getter (two-cell vehicle plus slot) and item-to-slot getter:
 * https://kerosene.gg/research/vehicles/paint-and-mods/
 * Lookups are feature gated. No slot mutation on the local driver's car.
 * Only the PC's own new replica is eligible for the existing verified add.
 */
#define P25_SLOT 0xFDB508CBU
#define P25_GET 0x5F92584040AFFA8BULL
#define P25_CLASS 0xAC7E989CA0303B7AULL
#define P25_LIMIT 192
#define P25_PAGE 2048
static u32 p25_input[P25_LIMIT],p25_cache[P25_LIMIT],p25_local[P25_LIMIT];
static u32 p25_n,p25_local_n,p25_ncache,p25_cursor,p25_primary,p25_request;
static int p25_valid(u32 part){
    return part&&part!=0xffffffffU&&(part>>16)!=0xfeedU;
}
static int p25_supported(void){
    return exists_native&&exists_native(P25_GET)&&exists_native(P25_CLASS);
}
static int p25_is_primary(u32 part){
    if(!p25_valid(part)||part==P25_SLOT)return 0;
    init(P25_CLASS);push(part);
    u64*r=call();
    return r&&(u32)*r==P25_SLOT;
}
static u32 p25_read(Ent e){
    init(P25_GET);ent(e);push(P25_SLOT);
    u64*r=call();u32 v=r?(u32)*r:0;
    // Some builds leave an input cell untouched on failure.
    return v!=(u32)e.a&&v!=(u32)e.b&&p25_is_primary(v)?v:0;
}
static u32 p25_rgb(u32 part){
    for(u32 j=0;j<P24_N;j++)if(p24keys[j].part==part)return p24keys[j].rgb;
    return 0;
}
static u32 p25_driver(Ent e){
    if(!p25_supported())return 0;
    u32 primary=p25_read(e);
    if(!primary)return 0;
    int count=p24_get(e,p24_parts,512),found=0;
    // Never truncate. The PS5 treats a look as a complete replacement.
    if(count<8||count>P25_LIMIT)return 0;
    for(int i=0;i<count;i++){
        u32 v=p24_parts[i];
        if(!p25_valid(v)||(v!=primary&&p25_rgb(v)))return 0;
        found+=v==primary;
        int k=i;
        while(k&&p25_local[k-1]>v){p25_local[k]=p25_local[k-1];k--;}
        if(k&&p25_local[k-1]==v)return 0;
        p25_local[k]=v;
    }
    if(found!=1)return 0;
    p25_local_n=(u32)count;
    return primary;
}
// An unfamiliar item must independently resolve to the paint1 slot in
// the local game. Check at most 24 candidates per request, reject ambiguity.
static u32 p25_resolve(P24In v,u32 *status){
    if(!p25_supported()){*status=2;return 0;}
    *status=4;
    if(!p25_n||p25_n>P25_LIMIT||v.rgb)return 0;
    int reset=p25_request!=v.request||p25_n!=p25_ncache;
    for(u32 i=0;i<p25_n;i++){
        if(!p25_valid(p25_input[i])||(i&&p25_input[i-1]>=p25_input[i]))return 0;
        if(p25_input[i]!=p25_cache[i])reset=1;
    }
    if(reset){
        p25_ncache=p25_n;p25_request=v.request;p25_primary=p25_cursor=0;
        for(u32 i=0;i<p25_n;i++)p25_cache[i]=p25_input[i];
    }
    for(int i=0;i<24&&p25_cursor<p25_n;i++){
        u32 item=p25_cache[p25_cursor++];
        if(!p25_is_primary(item))continue;
        if(p25_primary){p25_primary=0;p25_cursor=p25_n;return 0;}
        p25_primary=item;
    }
    if(p25_cursor<p25_n){*status=8;return 0;}
    return p25_primary&&p25_is_primary(p25_primary)?p25_primary:0;
}

static void paint24_init(HANDLE h){
    if(!h)return;
    p24_get=GetProcAddress(h,"getVehicleParts");
    p24_add=GetProcAddress(h,"addVehiclePart");
    p24_has=GetProcAddress(h,"getHookFeature");
    p24_version=GetProcAddress(h,"getHookVersion");
}
static void paint24_close(void){
    if(p24_in)UnmapViewOfFile((const void*)p24_in);
    if(p24_map)CloseHandle(p24_map);
    p24_in=0;p24_out=0;p24_map=0;p24_retry=0;p24_last=0;
    p24_command=(P24In){0};p24_attempt=0;p24_added=0;
    p25_request=p25_ncache=p25_n=p25_local_n=p25_primary=p25_cursor=0;
}
/* Returns one known primary colour index, -1 if none, -2 if unreadable
 * or ambiguous. Never pass a raw network identifier to ViceHook. */
static int p24_read(Ent e){
    int n=p24_get(e,p24_parts,512),match=-1;
    if(n<=0||n>=512)return -2;
    for(int k=0;k<n;k++)for(int j=0;j<(int)P24_N;j++)if(p24_parts[k]==p24keys[j].part){
        if(match>=0&&match!=j)return -2;
        match=j;break;
    }
    return match;
}
static int p24_eligible(P24In v,u64 now){
    if(!car_ready||!car_visible||!car_cruise||!remote_seated||exit_since||
       !car_last_tick||now<car_last_tick||now-car_last_tick>450||
       !nz(car)||!equal(car,v.guid)||!car_model||v.model!=car_model||!allowed_model(v.model))return 0;
    int owned=0;
    for(u32 i=0;i<created_count&&i<CREATED_LIMIT;i++)
        if(equal(created_cars[i],car)&&created_models[i]==car_model){owned=1;break;}
    if(!owned||!exists(car)||!query(ISVEH,car)||entity_model(car)!=car_model)return 0;
    int ls,rs;
    return occupancy(car,car_seats,&ls,&rs)&&ls==99&&rs==-1&&sitting_in(ped,car)
        &&equal(ped_car(ped,VEHICLE_IN),car)&&equal(occupant(car,-1),ped);
}
static P24Out p24_process(P24In v,u64 now){
    P24Out out={0};out.ack=v.seq;out.request=v.request;out.tick=now;out.status=3;
    p25_local_n=0;
    if(!armed||!v.seq||(v.seq&1)||!(v.flags&3)||(v.flags&~15U)||
       ((v.flags&4)&&(v.flags&15)!=15)||now<v.sent||now-v.sent>450)return out;
    if(p24_version)out.version=p24_version();
    if(!p24_get||!p24_version||out.version<0x900||
       (p24_has&&p24_has("getVehicleParts")!=1)||!exists_native||!car_native_ok()){
        out.status=2;return out;
    }
    if(v.flags&1){
        Ent player=me();
        if(nz(player)&&exists(player)){
            Ent e=ped_car(player,VEHICLE_IN);
            if(nz(e)&&exists(e)&&query(ISVEH,e)&&sitting_in(player,e)&&equal(occupant(e,-1),player)){
                u64 model=entity_model(e);
                u32 primary=(model&&(v.flags&8))?p25_driver(e):0;
                if(primary){
                    out.local=e;out.model=model;out.rgb=p25_rgb(primary);out.part=primary;
                }else if(model){
                    int j=p24_read(e);
                    if(j>=0){out.local=e;out.model=model;out.rgb=p24keys[j].rgb;out.part=p24keys[j].part;}
                }
            }
        }
    }
    if(!(v.flags&2)){out.status=1;return out;}
    if(!p24_add||(p24_has&&p24_has("addVehiclePart")!=1)){out.status=2;return out;}
    if(!v.request)return out;
    int dynamic=!!(v.flags&4),current=-1;
    u32 part=0;
    if(dynamic){
        if(!p24_eligible(v,now))return out;
        part=p25_resolve(v,&out.status);
        if(!part)return out;
        // For runtime-resolved paints a status-6 receipt contains the
        // actual item ID, not an approximated RGB value.
        v.rgb=part;
        if(p25_read(car)==part){out.verified=part;out.status=6;return out;}
    }else{
        int wanted=-1;
        for(int i=0;i<(int)P24_N;i++)if(v.rgb==p24keys[i].rgb){wanted=i;break;}
        if(wanted<0){out.status=4;return out;}
        if(!p24_eligible(v,now))return out;
        part=p24keys[wanted].part;
        current=p24_read(car);
        if(current==wanted){out.verified=v.rgb;out.status=6;return out;}
    }
    /* A successful call schedules a change. Only a later parts query can
     * confirm it. Do not retry the same colour on a failed read-back. */
    if(p24_command.request&&p24_command.flags==v.flags&&p24_command.rgb==v.rgb&&p24_command.model==v.model&&equal(v.guid,p24_command.guid)){
        out.status=(p24_added&&now-p24_attempt<900)?5:7;return out;
    }
    if(current==-2){out.status=4;return out;}
    if(p24_attempt&&now-p24_attempt<1000){out.status=5;return out;}
    if(!p24_eligible(v,now))return out;
    p24_command=v;p24_attempt=now;
    p24_added=p24_add(car,part)>0;
    out.status=p24_added?5:7;
    return out;
}
static void paint24_poll(void){
    if(!armed)return;
    u64 now=GetTickCount64();
    if(!p24_in){
        if(now<p24_retry)return;
        p24_retry=now+1000;
        p24_map=OpenFileMappingA(6,0,"Local\\ViceLAN25_paint_v1");
        if(!p24_map)return;
        p24_in=MapViewOfFile(p24_map,6,0,0,P25_PAGE);
        if(!p24_in){CloseHandle(p24_map);p24_map=0;return;}
        p24_out=(volatile P24Out*)((volatile unsigned char*)p24_in+64);
    }
    u32 s=__atomic_load_n(&p24_in->seq,__ATOMIC_ACQUIRE);
    if(!s||s==p24_last||(s&1))return;
    P24In v=*p24_in;
    volatile u32*page25=(volatile u32*)p24_in;
    p25_n=(v.flags&4)?page25[12]:0;
    if(p25_n<=P25_LIMIT)for(u32 i=0;i<p25_n;i++)p25_input[i]=page25[32+i];
    __atomic_thread_fence(__ATOMIC_ACQUIRE);
    if(s!=v.seq||s!=__atomic_load_n(&p24_in->seq,__ATOMIC_RELAXED))return;
    p24_last=s;
    P24Out out=p24_process(v,now);
    u32 end=(p24_out->seq&~1U)+2;
    if(!end)end=2;
    out.seq=end-1;
    __atomic_store_n(&p24_out->seq,end-1,__ATOMIC_SEQ_CST);
    *p24_out=out;
    if(v.flags&8){
        page25[224]=p25_local_n;
        for(u32 i=0;i<p25_local_n;i++)page25[225+i]=p25_local[i];
    }
    __atomic_store_n(&p24_out->seq,end,__ATOMIC_RELEASE);
}
#endif

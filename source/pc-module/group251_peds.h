#ifndef VICELAN_GROUP251_PEDS
#define VICELAN_GROUP251_PEDS
/*
 * Optional, read-only view of other LAN pairs. Public ViceHook script API,
 * no read or write of another process. Handles are ONLY direct spawnPed / spawnVehicle
 * results saved locally. No handle or native ID exists in the wire format.
 * Both callbacks run as fibers on the script thread. Only the loader spawns.
 * Existing primary PS5, its helper and its vehicle state remain independent.
 */
#define ACT_MAP251 "Local\\ViceLAN251_actor_v1"
#define ACT_WAKE251 "Local\\ViceLAN25_ACTOR_ready"
#define ACT_LUCIA251 0x6B13B6B43F959856ULL
#define ACT_JASON251 0xFBF1DAE41545B75DULL
#define ACT_N251 7
static int t258_ours(Ent);
static void t258_unload(void);
typedef struct {
    u64 observed;
    u32 slot,cid;
    u64 model;
    Vec pos;
    float yaw;
    Vec vel;
    u32 pad[3];
} ActPose251;
typedef struct {u32 seq,token;u64 sent;ActPose251 row[ACT_N251];} ActInput251;
typedef struct {u32 seq,token;u64 at;u32 state[ACT_N251],made;} ActStatus251;
typedef struct {ActInput251 input;ActStatus251 status;} ActMap251;
_Static_assert(sizeof(ActPose251)==64&&__builtin_offsetof(ActPose251,vel)==40&&
    sizeof(ActInput251)==464&&sizeof(ActStatus251)==48&&sizeof(ActMap251)==512,"actor mailbox ABI");
/* Local native task bookkeeping only. A group slot can change user or
   change model. Never borrow the primary renderer's ped, goal or timers. */
typedef struct {
    u64 ordered,gait_at,last_motion,check_at;
    Vec goal;
    float pace,gait;
    u32 walking;
} ActWalk256;
typedef struct {Ent handle;u64 retry,missing;u32 visible,failures;ActWalk256 walk;} ActCopy251;
typedef struct {
    ActPose251 pose;
    ActCopy251 copy[2]; /* At most one private copy of each allowed model. */
    u64 rendered,checked,visibility_at258;
    Vec last,observed_velocity256;float heading;
    u32 confirmed,state;
} ActView251;
static ActView251 av251[ACT_N251];
static volatile ActMap251 *act_page251;
static HANDLE act_mapping251,act_event251;
static int (*act_create251)(u64,MapVec24,float,Ent*);
static int (*act_create_car255)(u64,MapVec24,float,Ent*);
static u32 act_seq251,act_token251,act_cursor251,act_made251,act_refused251,act_pending251;
static u64 act_seen251,act_spawn_at251,act_status_at251;
static int act_busy251;
static int act_tasks256,act_blend256,act_rate256;
static u32 act_cleanup251;
static int act_index251(u64 model){return model==ACT_LUCIA251?0:model==ACT_JASON251?1:-1;}
static u64 act_key251(int k){return k?ACT_JASON251:ACT_LUCIA251;}
static int act_fresh251(u64 t,u64 now){return t&&now>=t&&now-t<=900;}
/* Old PC reads the extension as reserved, hence drops car rows. */
static u64 act_car255(const ActPose251*r){return r->pad[0]|((u64)r->pad[1]<<32);}
static Vec act_rotation255(const ActPose251*r){
    /* Cars retain their original encoding. Aircraft can bank through pi. */
    float scale=craft_kind253(act_car255(r))?10000.f:16000.f;
    return (Vec){(short)r->pad[2]/scale,(short)(r->pad[2]>>16)/scale,r->yaw};
}
static int act_continuous255(const ActPose251*prev,const ActPose251*r){
    u64 key=act_car255(r);
    if(key!=act_car255(prev))return 0;
    float dist=d2(prev->pos,r->pos);
    if(!key)return dist<=225.f;
    float dt=.04f+.001f*(float)(r->observed>prev->observed?r->observed-prev->observed:0);
    float a=d2(prev->vel,(Vec){0}),b=d2(r->vel,(Vec){0});
    return dist<=2.f*(16.f+sq(1.5f*dt)*(a>b?a:b));
}
static int act_valid251(const ActPose251*v,u64 now){
    Vec p=v->pos,d=v->vel,rot=act_rotation255(v);u64 key=act_car255(v);
    int craft=craft_kind253(key);
    return act_fresh251(v->observed,now)&&v->slot&&v->slot<=16&&v->cid&&v->cid<=65535&&
        act_index251(v->model)>=0&&ab(p.x)<10000&&ab(p.y)<10000&&ab(p.z)<10000&&!zero_position(p)&&
        ab(v->yaw)<=3.152f&&
        (key?(allowed_model(key)&&ab(rot.x)<=(craft?1.5708f:1.55f)&&ab(rot.y)<=(craft?3.1416f:1.55f)&&
              ab(d.x)<10000.f&&ab(d.y)<10000.f&&ab(d.z)<10000.f):
             (!v->pad[2]&&sq(d.x)+sq(d.y)<=144.f&&ab(d.z)<=12.f));
}
static int act_free251(Ent e,Ent local,const ActCopy251*own){
    if((own&&!equal(e,own->handle)&&group_reserved255(e))||!nz(local)||!nz(e)||equal(e,local)||equal(e,ped)||equal(e,target)||
       equal(e,car)||equal(e,collision_disabled_helper))return 0;
    for(u32 j=0;j<created_count&&j<CREATED_LIMIT;j++)if(equal(e,created_cars[j]))return 0;
    for(u32 i=0;i<ACT_N251;i++)for(int k=0;k<2;k++){
        ActCopy251*c=&av251[i].copy[k];
        if(c!=own&&equal(c->handle,e))return 0;
    }
    return 1;
}
static int act_owned251(Ent e,Ent local,u64 model,const ActCopy251*own){
    return act_free251(e,local,own)&&exists(e)&&entity_model(e)==model;
}
static void act_nocollision251(Ent e){
    init(COLLISION);ent(e);push(0);push(0);push(0);call();
}
static int act_unseated251(Ent e){
    Ent x;
    return read_vehicle253(e,VEHICLE_IN,&x)&&!nz(x)&&read_vehicle253(e,ENTERING,&x)&&!nz(x);
}
/* The streaming engine can hide a copy without changing its handle. Check
   active lanes at a staggered cadence. On a negative read, use the normal
   placement/activation path again. Never allocate a replacement by sight. */
static int act_check_visibility258(ActView251*v,u32 i,u64 now){
    if(now<v->visibility_at258||now-v->pose.observed>240)return 0;
    v->visibility_at258=now+800+37*i;
    return 1;
}
#include "group255_cars.h"
static void act_scalar256(u64 id,Ent e,float value){
    init(id);ent(e);push(fl(value));call();
}
/* Called only on a verified, unseated, locally created copy. Once stopped,
   keep it inert and noncolliding until another fresh motion sample arrives. */
static void act_stop256(ActCopy251*c){
    if(!c->walk.ordered)return;
    Ent e=c->handle;
    if(act_rate256)act_scalar256(RATE,e,1.f);
    if(act_blend256)act_scalar256(BLEND,e,0.f);
    init(CLEAR);ent(e);push(1);push(1);call();
    flag(FREEZE,e,1);act_nocollision251(e);
    c->walk=(ActWalk256){0};
}
/* The extra actor uses the same locomotion order and pace controller as
   the direct peer. While the task runs, let the game move its own ped.
   The older frozen representation is still available for unsupported
   builds, discontinuities, vertical transitions and stale input. */
static int act_walk256(ActCopy251*c,Vec p,Vec vel,u64 now,u64 age){
    ActWalk256*w=&c->walk;
    float speed2=sq(vel.x)+sq(vel.y);
    if(!act_tasks256||age>400||ab(vel.z)>2.8f)return 0;
    if(speed2>.09f||(w->ordered&&speed2>.0225f))w->last_motion=now;
    else if(!w->ordered||now-w->last_motion>=160)return 0;
    Ent e=c->handle;
    Vec actual=coords(e);
    if(!sane(actual)||zero_position(actual)||needs_correction(actual,p))return 0;
    if(!w->check_at||now-w->check_at>=200){
        if(query(RAGDOLL,e)||query(DEAD,e))return 0;
        w->walking=query(WALK,e)||query(RUN,e);w->check_at=now;
    }
    if(speed2<=.0225f)return 1;
    Vec goal=natural_goal(actual,p,vel,1);
    if(!(ab(goal.x)<10000&&ab(goal.y)<10000&&ab(goal.z)<10000))return 0;
    float blend=clamp(norm2(vel.x,vel.y)/1.45f,.1f,3.f);
    float desired=natural_gait(actual,p,vel,blend,1,1);
    float pace=clamp(desired,1.f,3.f);
    if(renew_order(!!w->ordered,w->walking,now-w->ordered,goal,w->goal,pace,w->pace,1)){
        if(!w->ordered){
            /* Restore ground contact for the duration of a walk. */
            init(COLLISION);ent(e);push(1);push(0);push(0);call();
            flag(FREEZE,e,0);
        }
        direct_task_for256(e,goal,pace);flag(FORCE,e,1);
        w->ordered=now;w->goal=goal;w->pace=pace;
    }
    if(!w->gait_at||now-w->gait_at>=70){
        w->gait=w->gait<=0.f?desired:w->gait+clamp(desired-w->gait,-.18f,.18f);
        if(act_blend256)act_scalar256(BLEND,e,w->gait);
        if(act_rate256)act_scalar256(RATE,e,clamp(1.f+along_error(actual,p,vel)*.11f,.82f,1.25f));
        w->gait_at=now;
    }
    return 1;
}
static void act_hide251(ActView251*v){
    group_hide255(v);
    for(int k=0;k<2;k++){
        ActCopy251*c=&v->copy[k];
        if(!c->visible&&!c->walk.ordered)continue;
        Ent who=me(),e=c->handle;
        if(!nz(who)){act_cleanup251=1;continue;}
        if(act_owned251(e,who,act_key251(k),c)){
            flag(VIS,e,0);
            if(act_unseated251(e)){
                if(c->walk.ordered)act_stop256(c);else flag(FREEZE,e,1);
            }
        }
        c->walk=(ActWalk256){0};
        c->visible=0;
    }
    v->rendered=v->checked=0;
}
static void act_off251(ActView251*v){
    act_hide251(v);v->confirmed=v->state=0;v->pose.observed=0;
    v->observed_velocity256=(Vec){0};
}
static void act_reset251(void){
    act_cleanup251=0;
    for(u32 i=0;i<ACT_N251;i++)act_off251(&av251[i]);
    act_pending251=act_seq251=act_token251=0;
    act_seen251=act_status_at251=0;
}
static void act_close251(void){
    if(act_page251)UnmapViewOfFile((const void*)act_page251);
    if(act_mapping251)CloseHandle(act_mapping251);
    act_page251=0;act_mapping251=0;
}
static void act_unload251(void){act_reset251();act_close251();}
static void act_detach251(void){
    act_close251();
    if(act_event251)CloseHandle(act_event251);
    act_event251=0;
}
static int act_subset251(void){
    const u64 ids[]={EX,ME,MODEL,POS,VIS,ISVISIBLE,SETPOS,SETHEADING,FREEZE,COLLISION,VEHICLE_IN,ENTERING};
    if(!act_create251||!init||!push||!call||!exists_native||
       !p24_version||p24_version()<0x000E02u||(p24_has&&p24_has("spawnPed")!=1))return 0;
    for(u32 i=0;i<sizeof(ids)/sizeof(ids[0]);i++)if(!exists_native(ids[i]))return 0;
    act_tasks256=exists_native(DIRECT)&&exists_native(CLEAR)&&exists_native(FORCE)&&
        exists_native(WALK)&&exists_native(RUN)&&exists_native(RAGDOLL)&&exists_native(DEAD);
    act_blend256=exists_native(BLEND);act_rate256=exists_native(RATE);
    return 1;
}
static void act_status251(u64 now){
    if(!act_page251||now<act_status_at251)return;
    act_status_at251=now+200;
    volatile ActStatus251 *s=&act_page251->status;
    u32 n=(s->seq&~1u)+2;if(!n)n=2;
    __atomic_store_n(&s->seq,n-1,__ATOMIC_SEQ_CST);
    s->token=act_token251;s->at=now;
    for(u32 i=0;i<ACT_N251;i++){
        ActView251*v=&av251[i];
        u32 bits=v->state;
        if(bits==2&&(v->copy[0].walk.ordered||v->copy[1].walk.ordered))bits|=0x100u;
        if((bits==6||bits==7)&&group_driving256(i))bits|=0x200u;
        s->state[i]=bits;
    }
    s->made=act_made251;
    __atomic_store_n(&s->seq,n,__ATOMIC_RELEASE);
}
static void act_accept251(const ActInput251 *a,u64 now){
    if(!a->token||!act_fresh251(a->sent,now)){act_reset251();return;}
    if(a->token!=act_token251){act_reset251();act_token251=a->token;}
    act_seq251=a->seq;act_seen251=a->sent;
    for(u32 i=0;i<ACT_N251;i++){
        ActView251*v=&av251[i];const ActPose251*r=&a->row[i];
        int ok=act_valid251(r,now)&&r->observed<=a->sent;
        for(u32 j=0;j<ACT_N251&&ok;j++)if(i!=j&&
            (r->slot==a->row[j].slot||r->cid==a->row[j].cid))ok=0;
        if(!ok){act_off251(v);continue;}
        if(!v->confirmed||v->pose.slot!=r->slot||v->pose.cid!=r->cid||
           v->pose.model!=r->model||r->observed+100<v->pose.observed||
           r->observed>v->pose.observed+(r->cid>=65001?2500:750)||!act_continuous255(&v->pose,r)){
            act_off251(v);v->confirmed=1;v->state=1;
        }else if(r->observed>=v->pose.observed+15){
            v->confirmed=2;
            /* Some group snapshots omit horizontal velocity. Infer it
               from distinct observations only, never from mailbox polls. */
            v->observed_velocity256=(Vec){0};
            u64 elapsed=r->observed-v->pose.observed;
            if(!act_car255(r)&&elapsed>=45&&elapsed<=400&&sq(r->vel.x)+sq(r->vel.y)<.0225f){
                float inv=1000.f/(float)elapsed;
                Vec measured={(r->pos.x-v->pose.pos.x)*inv,(r->pos.y-v->pose.pos.y)*inv,r->vel.z};
                float d=sq(measured.x)+sq(measured.y);
                if(d>.2025f&&d<=144.f&&ab(r->pos.z-v->pose.pos.z)<.65f)v->observed_velocity256=measured;
            }
        }
        if(r->observed>=v->pose.observed)v->pose=*r;
    }
}
/* 1 confirming, 2 visible, 3 distance, 4 spawn waiting, 5 unavailable,
   6 car and rider, 7 car only, 8 placement/occupancy conflict. */
static void act_move251(u32 i,Ent local,Vec from,u64 now){
    ActView251*v=&av251[i];ActPose251 *r=&v->pose;
    int k=act_index251(r->model);
    if(k<0||v->confirmed!=2||!act_valid251(r,now)){act_hide251(v);return;}
    if(act_car255(r)){group_move255(i,local,from,now);return;}
    ActCopy251*c=&v->copy[k];Ent e=c->handle;
    float dist=d2(from,r->pos);
    if(!sane(from)||zero_position(from)||dist>(c->visible?14400.f:7225.f)){
        act_hide251(v);v->state=3;return;
    }
    if(!nz(e)){
        if(dist<9.f){v->state=3;return;}
        v->state=c->failures>=3?5:4;
        if(!act_busy251&&!act_pending251&&c->failures<3&&now>=c->retry&&now>=act_spawn_at251)
            act_pending251=i+1;
        return;
    }
    if(!act_free251(e,local,c)){c->visible=0;c->walk=(ActWalk256){0};v->state=5;return;}
    if(!exists(e)){
        c->visible=0;c->walk=(ActWalk256){0};v->state=5;
        if(!c->missing)c->missing=now;
        if(now-c->missing>3000){
            c->handle=(Ent){0,0};c->missing=0;c->failures++;c->retry=now+2000;
        }
        return;
    }
    c->missing=0;
    if(entity_model(e)!=r->model){c->visible=0;c->walk=(ActWalk256){0};v->state=5;return;}
    if(!act_unseated251(e)){act_hide251(v);v->state=5;return;}
    if(c->visible&&act_check_visibility258(v,i,now)&&!query(ISVISIBLE,e)){
        act_hide251(v);v->state=4;return;
    }
    float dt=(float)(now-r->observed)*.001f;if(dt>.18f)dt=.18f;
    Vec vel=r->vel;
    if(sq(vel.x)+sq(vel.y)<.0225f&&h2(v->observed_velocity256,(Vec){0})>0.f)vel=v->observed_velocity256;
    Vec p={r->pos.x+dt*vel.x,r->pos.y+dt*vel.y,r->pos.z+dt*vel.z};
    if(!(ab(p.x)<10000&&ab(p.y)<10000&&ab(p.z)<10000)){act_off251(v);return;}
    if(c->visible){
        if(act_walk256(c,p,vel,now,now-r->observed)){v->state=2;return;}
        if(c->walk.ordered){
            act_stop256(c);
            v->rendered=0;
        }
    }
    if(!c->visible){
        flag(VIS,e,0);flag(FREEZE,e,1);act_nocollision251(e);
    }
    if(!c->visible||!v->rendered||d2(v->last,p)>.0001f||
       ab(v->heading-r->yaw)>.015f){
        setpos(e,p);
        init(SETHEADING);ent(e);push(fl(r->yaw));call();
        v->rendered=now;v->last=p;v->heading=r->yaw;
    }
    if(!c->visible){
        Vec check=coords(e);
        if(!sane(check)||d2(check,p)>1.f){v->state=5;return;}
        flag(VIS,e,1);
        if(!query(ISVISIBLE,e)){flag(VIS,e,0);v->state=5;return;}
        c->visible=1;
    }
    v->state=2;
}
static void act_pump251(u64 now){
    group_cleanup255(now);
    volatile ActInput251*a=&act_page251->input;
    u32 seq=__atomic_load_n(&a->seq,__ATOMIC_ACQUIRE);
    if(!seq){act_reset251();act_status251(now);return;}
    if(seq!=act_seq251&&!(seq&1)){
        ActInput251 snapshot=*a;
        __atomic_thread_fence(__ATOMIC_ACQUIRE);
        if(seq==snapshot.seq&&seq==__atomic_load_n(&a->seq,__ATOMIC_RELAXED))
            act_accept251(&snapshot,now);
    }
    if(!act_fresh251(act_seen251,now)){
        act_reset251();act_status251(now);return;
    }
    int any=0;
    for(u32 i=0;i<ACT_N251;i++){
        ActView251*v=&av251[i];
        if(v->confirmed&&!act_fresh251(v->pose.observed,now))act_off251(v);
        if(v->confirmed==2&&(!v->checked||now-v->checked>=35))any=1;
    }
    if(any){
        Ent local=me();
        if(nz(local)&&exists(local)){
            Vec from=coords(local);
            /* No more than two pose updates per frame, even when full. */
            for(u32 count=0,steps=0;count<ACT_N251&&steps<2;count++){
                u32 i=act_cursor251++%ACT_N251;
                if(av251[i].confirmed!=2||(av251[i].checked&&now-av251[i].checked<35))continue;
                av251[i].checked=now;
                act_move251(i,local,from,now);steps++;
            }
        }
    }
    act_status251(now);
}
/* Separate loader fiber: spawnPed can yield for a model load. It never
   holds a mailbox pointer across that call. Revalidate before any reveal. */
static void act_spawn251(u64 now){
    u32 slot=act_pending251;
    act_pending251=0;
    if(!slot||slot>ACT_N251||!act_page251||act_busy251||
       !act_fresh251(act_seen251,now)||now<act_spawn_at251)return;
    ActView251*v=&av251[slot-1];ActPose251 r=v->pose;
    if(v->confirmed!=2||!act_valid251(&r,now))return;
    if(act_car255(&r)){group_spawn255(slot-1,r,now);return;}
    ActCopy251*c=&v->copy[act_index251(r.model)];
    if(nz(c->handle)||now<c->retry||c->failures>=3)return;
    Ent local=me();if(!nz(local)||!exists(local))return;
    Vec from=coords(local);float dist=d2(from,r.pos);
    if(!sane(from)||zero_position(from)||dist<9.f||dist>7225.f)return;
    Ent e={0,0};
    act_busy251=1;
    int ok=act_create251(r.model,(MapVec24){r.pos.x,r.pos.y,r.pos.z,0},r.yaw,&e);
    act_busy251=0;now=GetTickCount64();act_spawn_at251=now+600;
    if(!ok||!act_owned251(e,me(),r.model,c)){
        act_refused251++;c->retry=now+4500;c->failures++;
        if(ok||nz(e))c->failures=3;
        return;
    }
    c->handle=e;act_made251++;
    flag(VIS,e,0);
    if(act_unseated251(e)){flag(FREEZE,e,1);act_nocollision251(e);}
}
static void act_loader251(void){
    for(;;){
        if(act_pending251)act_spawn251(GetTickCount64());
        waitms(act_page251?40:200);
    }
}
static void act_script251(void){
    if(!ready_create26||!ready_wait26)return;
    act_event251=ready_create26(0,0,0,ACT_WAKE251);
    if(!act_event251)return;
    /* A group-only PC can receive snapshots when no primary PS5 exists.
       Probe once on script load and subsequently only on ACTOR-ready. */
    int first=1;
    for(;;){
        if(!act_page251){
            if(act_cleanup251)act_reset251();
            if(group_cleanup_at255)group_cleanup255(GetTickCount64());
            u32 signal=ready_wait26(act_event251,0);
            if(signal!=0&&signal!=258)return;
            if(first||!signal){
                first=0;
                act_mapping251=OpenFileMappingA(6,0,ACT_MAP251);
                if(act_mapping251)act_page251=MapViewOfFile(act_mapping251,6,0,0,sizeof(ActMap251));
                if(!act_page251||!act_subset251()){act_close251();}
            }
        }
        if(act_page251){
            if(act_cleanup251)act_reset251();
            act_pump251(GetTickCount64());
            if(!__atomic_load_n(&act_page251->input.seq,__ATOMIC_ACQUIRE))act_unload251();
        }
        waitms(!act_page251?150:act_seen251?0:100);
    }
}
static void act_init251(HANDLE h,HANDLE module){
    void (*extra)(HANDLE,void(*)(void))=GetProcAddress(h,"scriptRegisterAdditionalThread");
    void (*on_exit)(HANDLE,void(*)(void))=GetProcAddress(h,"unloadHandlerRegister");
    act_create251=GetProcAddress(h,"spawnPed");
    act_create_car255=GetProcAddress(h,"spawnVehicle");
    if(!extra||!on_exit||!act_create251||!ready_create26||!ready_wait26)return;
    on_exit(module,t258_unload);
    extra(module,act_script251);
    extra(module,act_loader251);
}
#endif

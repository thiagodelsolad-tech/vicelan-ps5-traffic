#ifndef VICELAN_TRAFFIC258
#define VICELAN_TRAFFIC258
/* PS5 traffic, read from the LAN server on this PC through shared memory.
 * Every car is created by us, or left alone. Budgeted per frame: natives are
 * expensive and the game is often limited by the CPU. */
#define T258_N 128
#define T258_PARTS 192
#define T258_WALK 32
#define T258_FEET 40
#define T258_POOL 168
#define ALPHA 0xE4618458F20896D4ULL
#define ALPHA_OFF 0x3868B64285B4610BULL
#define HELD_WEAPON 0xA8FED2547BDA3A0FULL
#define HAS_WEAPON 0x770BD74372134FD0ULL
#define WEAPON_VALID 0xA30CCB4C6C838EE9ULL
#define SET_WEAPON 0xAB6883F352096D4DULL
#define UNARMED258 0x5595784FU
#define T258_LOCAL 384
typedef struct {u32 id,moving;u64 key,driver;float pos[3],rot[3],vel[3],turn;u32 nparts,look;} TRow258;
typedef struct {u32 on,key;int seat;float along,pos[3];u32 weapon;} Rider258;
typedef struct {u64 at;u32 weapon,held,want,state;} Back258;

typedef struct {u32 id,pad;u64 key;float pos[3],yaw,vel[3];u32 end;} Walk258;
typedef struct {u32 seq,count;u64 sent;Rider258 rider;TRow258 row[T258_N];Walk258 walk[T258_WALK];u32 parts[T258_N][T258_PARTS];} TMap258;
_Static_assert(sizeof(TRow258)==72&&sizeof(TMap258)==48+72*T258_N+48*T258_WALK+T258_N*T258_PARTS*4,"traffic page ABI");
typedef struct {
    Ent e,rider;u64 key;
    u32 id,shown,riding,frozen,driving,tries,look,kin;Vec turned;
    u64 idle,stepped,checked,retry,seat_at,off,fade;
} TCar258;
typedef struct {u32 seq,count;u64 sent;Rider258 rider;TRow258 row[T258_N];Walk258 walk[T258_WALK];} TSnap258;
static TCar258 tc258[T258_POOL];
typedef struct {Ent e;u64 key;u32 id,shown,walking;float pace;u64 idle,stepped,ordered,checked;Vec goal;} TFoot258;
static TFoot258 tf258[T258_FEET];static u32 foot_i258,foot_turn258;
static TSnap258 snap258;
static volatile TMap258*map258;
static HANDLE mapping258;
static struct {u64 key,until;} fail258[64];
static struct {u32 id;u64 until;Ent car;} taken258[32];
static Ent local258[T258_LOCAL],own258[8];
static struct {Ent e;u64 since,seen;} new258[256];
static u32 local_n258,own_n258,taken_n258,fail_n258,cursor258,active258;
static Ent list258[512];static u32 list_n258,list_i258,purge258;
static u64 open_at258,list_at258,spawn_at258;
static TRow258 want258;static u32 rider258;static u64 rider_key258;
static u64 us258(void){
    static long long f;long long t;
    if(!f)QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&t);
    return (u64)(t/f*1000000+t%f*1000000/f);
}
static int t258_ours(Ent e){
    if(!nz(e))return 0;
    for(u32 j=0;j<T258_POOL;j++)if(equal(e,tc258[j].e)||equal(e,tc258[j].rider))return 1;
    for(u32 j=0;j<T258_FEET;j++)if(equal(e,tf258[j].e))return 1;
    return 0;
}
static void t258_collision(Ent e,int on){init(COLLISION);ent(e);push(on?1:0);push(0);push(0);call();}
static void t258_stop(TCar258*c){
    if(!c->driving)return;
    c->driving=0;
    init(SETVELOCITY);ent(c->e);vec((Vec){0});call();
    if(exists_native(HANDBRAKE)){init(HANDBRAKE);ent(c->e);push(1);call();}
}
static void t258_hide(TCar258*c,u64 now){
    if(c->shown&&exists(c->e)){
        if(c->fade){init(ALPHA_OFF);ent(c->e);call();}
        t258_stop(c);t258_collision(c->e,0);flag(VIS,c->e,0);flag(FREEZE,c->e,1);
        if(nz(c->rider)&&exists(c->rider))flag(VIS,c->rider,0);
    }
    c->fade=0;c->shown=c->riding=c->driving=c->kin=0;c->frozen=1;c->id=0;c->off=0;c->idle=now;
}
/* Hand a hidden copy back to the game, which then removes it. */
static void t258_release(TCar258*c){
    if(exists_native(MISSION_ENTITY)){
        if(nz(c->rider)&&exists(c->rider)){init(MISSION_ENTITY);ent(c->rider);push(0);push(0);call();}
        if(nz(c->e)&&exists(c->e)){init(MISSION_ENTITY);ent(c->e);push(0);push(0);call();}
    }
    *c=(TCar258){0};
}
/* A row that is really a car this player already has. The console announces it
 * under a new number each time somebody gets out of it. */
static void t258_take(u32 id,Ent e,u64 until){
    int spot=0;
    for(int i=0;i<32;i++){
        if(taken258[i].id==id){spot=i;break;}
        if(taken258[i].until<taken258[spot].until)spot=i;
    }
    taken258[spot].id=id;taken258[spot].until=until;taken258[spot].car=e;
}
/* The PC player got into one of these cars: it is theirs from now on. */
static void t258_give(TCar258*c,u64 now){
    t258_take(c->id,c->e,now+10000);
    if(c->fade&&exists_native(ALPHA_OFF)){init(ALPHA_OFF);ent(c->e);call();}
    if(c->driving&&exists_native(HANDBRAKE)){init(HANDBRAKE);ent(c->e);push(0);call();}
    own258[own_n258++%8]=c->e;
    if(nz(c->rider)&&exists(c->rider)&&exists_native(MISSION_ENTITY)){
        if(!c->riding)flag(VIS,c->rider,0);
        init(MISSION_ENTITY);ent(c->rider);push(0);push(0);call();
    }
    *c=(TCar258){0};
}
static int t258_taken(u32 id,u64 now){
    for(u32 i=0;i<32;i++)if(taken258[i].id==id&&now<taken258[i].until)return 1;
    return 0;
}
static int t258_failed(u64 key,u64 now){
    for(u32 i=0;i<64;i++)if(fail258[i].key==key&&now<fail258[i].until)return 1;
    return 0;
}
static u64 t258_far(const TRow258*r){return 0xF000000000000000ULL|r->id;}
static void t258_fail(u64 key,u64 now){fail258[fail_n258%64].key=key;fail258[fail_n258++%64].until=now+8000;}
/* A car another part of the mod is about to use appears a moment before it is
 * claimed. Only hide what has been around for a while. */
static int t258_settled(Ent e,u64 now){
    int spot=0;
    for(int i=0;i<256;i++){
        if(equal(new258[i].e,e)){
            if(now-new258[i].seen>4000)new258[i].since=now;
            new258[i].seen=now;return now-new258[i].since>=2500;
        }
        if(new258[i].seen<new258[spot].seen)spot=i;
    }
    new258[spot].e=e;new258[spot].since=new258[spot].seen=now;return 0;
}
static void t258_restore(Ent e){
    if(!exists(e))return;
    t258_collision(e,1);flag(FREEZE,e,0);flag(VIS,e,1);
}
static void t258_restore_all(void){
    while(local_n258)t258_restore(local258[--local_n258]);
    list_n258=list_i258=0;
}
static int t258_protected(Ent e){
    if(t258_ours(e)||group_reserved255(e)||equal(e,car)||equal(e,ped)||equal(e,target)||equal(e,collision_disabled_helper))return 1;
    for(u32 i=0;i<created_count&&i<CREATED_LIMIT;i++)if(equal(e,created_cars[i]))return 1;
    for(u32 i=0;i<8;i++)if(equal(e,own258[i]))return 1;
    return 0;
}
/* Where visible vehicles that are not ours stand. Asking the game for the
 * closest one faulted now and then, so keep a short list instead. */
static struct {Vec p;u64 until;} foreign258[48];static u32 foreign_n258;static u64 foreign_at258;
static void t258_foreign(Ent e,u64 until){
    Vec p=coords(e);if(!sane(p)||zero_position(p))return;
    foreign258[foreign_n258%48].p=p;foreign258[foreign_n258++%48].until=until;
}
static int t258_occupied(Vec p,u64 now){
    if(now>=foreign_at258){
        foreign_at258=now+200;
        Ent known[9];u32 n=0;known[n++]=car;for(u32 i=0;i<8;i++)known[n++]=own258[i];
        for(u32 i=0;i<n;i++)if(nz(known[i])&&!t258_ours(known[i])&&exists(known[i])&&query(ISVISIBLE,known[i]))t258_foreign(known[i],now+250);
        for(u32 i=0;i<created_count&&i<CREATED_LIMIT;i++)
            if(nz(created_cars[i])&&!equal(created_cars[i],car)&&exists(created_cars[i])&&query(ISVISIBLE,created_cars[i]))t258_foreign(created_cars[i],now+250);
    }
    for(u32 i=0;i<48;i++)if(now<foreign258[i].until&&d2(foreign258[i].p,p)<6.8f)return 1;
    return 0;
}
/* Hide, never delete, the vehicles this PC generates by itself. They are all
 * shown again when the session ends. A few entities per frame. */
static void t258_sweep(Ent local,Vec from,u64 now){
    for(u32 turn=0;turn<2&&local_n258;turn++){
        u32 i=purge258++%local_n258;Ent e=local258[i];
        int back=t258_protected(e);
        if(back||!exists(e)){
            if(back&&!t258_ours(e))t258_restore(e);
            local258[i]=local258[--local_n258];
            continue;
        }
        /* The game can fill a hidden car later, or show somebody again. */
        if(query(ISVISIBLE,e))flag(VIS,e,0);
        if(!query(ISVEH,e))continue;
        for(int seat=-1;seat<7;seat++){
            Ent x;if(!read_occupant253(e,seat,&x))break;
            if(!nz(x)||t258_protected(x)||!query(ISVISIBLE,x))continue;
            if(equal(x,local)){own258[own_n258++%8]=e;break;}
            flag(VIS,x,0);
            int listed=0;for(u32 k=0;k<local_n258&&!listed;k++)listed=equal(x,local258[k]);
            if(!listed&&local_n258<T258_LOCAL)local258[local_n258++]=x;
        }
    }
    if(list_i258>=list_n258){
        if(now<list_at258)return;
        list_at258=now+450;list_i258=list_n258=0;
        _Alignas(16) u64 buf[8]={0};u64 count=0;
        init(NEARBY);ent(local);push((u64)buf);call();
        if(buf[0]<0x10000ULL||buf[0]>0x00007FFFFFFFFFFFULL-0x2028ULL||!read_own(buf[0]+16,&count,8)||
           !count||count>512||!read_own(buf[0]+0x28,list258,count*sizeof(Ent)))return;
        list_n258=(u32)count;
    }
    for(u32 k=0;k<4&&list_i258<list_n258;){
        Ent e=list258[list_i258++];int known=!nz(e)||equal(e,local);
        for(u32 i=0;i<local_n258&&!known;i++)known=equal(e,local258[i]);
        if(known||t258_protected(e))continue;
        int old=t258_settled(e,now);
        if(!old&&exists(e)&&query(ISVEH,e)&&query(ISVISIBLE,e))t258_foreign(e,now+900);
        if(!old&&act_busy251)continue;
        k++;
        if(local_n258+9>T258_LOCAL)return;
        if(!exists(e)||!query(ISVEH,e)||!query(ISVISIBLE,e)||d2(coords(e),from)>90000.f)continue;
        Ent who[8];int people=0,mine=0;
        for(int seat=-1;seat<7;seat++){
            Ent x;if(!read_occupant253(e,seat,&x))break;
            if(!nz(x))continue;
            if(equal(x,local)||equal(x,ped)||equal(x,target)||group_reserved255(x)){mine=1;break;}
            who[people++]=x;
        }
        if(mine||(!old&&!people))continue;
        flag(VIS,e,0);t258_collision(e,0);flag(FREEZE,e,1);local258[local_n258++]=e;
        for(int i=0;i<people;i++){flag(VIS,who[i],0);local258[local_n258++]=who[i];}
    }
}
static void t258_place(TCar258*c,const TRow258*r,Vec p,float yaw,int freeze){
    setpos(c->e,p);init(SETROT);ent(c->e);vec((Vec){r->rot[0],r->rot[1],yaw});push(2);push(1);call();
    flag(FREEZE,c->e,freeze);c->frozen=freeze;
}
static void t258_seat(TCar258*c,const TRow258*r,float dist,u64 now){
    if(!r->driver){
        if(c->riding){flag(VIS,c->rider,0);c->riding=0;}
        return;
    }
    if(!nz(c->rider)){
        if(!rider258&&dist<8100.f&&!t258_failed(r->driver,now)){rider_key258=r->driver;rider258=1+(u32)(c-tc258);}
        return;
    }
    if(c->riding||now<c->seat_at)return;
    c->seat_at=now+400;
    if(!exists(c->rider)){c->rider=(Ent){0,0};return;}
    if(sitting_in(c->rider,c->e)){flag(VIS,c->rider,1);c->riding=1;c->tries=0;return;}
    if(c->tries>=5)return;
    c->tries++;flag(FREEZE,c->rider,0);
    init(PUTSEAT);ent(c->rider);ent(c->e);push(~0ULL);call();
}
static float frame258;
static void t258_step(TCar258*c,const TRow258*r,Ent local,Vec from,u64 now,u64 us){
    float age=(float)(us>snap258.sent?us-snap258.sent:0)*1e-6f;if(age>.35f)age=.35f;
    Vec v={r->vel[0],r->vel[1],r->vel[2]};
    age+=frame258;
    Vec p={r->pos[0]+age*v.x,r->pos[1]+age*v.y,r->pos[2]+age*v.z};
    float yaw=wrapped(r->rot[2]+age*r->turn),speed=cruise_speed(v),dist=d2(from,p);
    int near=dist<(r->moving?4900.f:900.f),rolling=r->moving&&speed>.15f;
    if(now-c->checked>3000){
        c->checked=now;
        if(!exists(c->e)||entity_model(c->e)!=c->key){
            /* The game removed the car: do not leave its driver in the air. */
            if(nz(c->rider)&&exists(c->rider))flag(VIS,c->rider,0);
            c->e=(Ent){0,0};t258_release(c);return;
        }
    }
    if(!c->shown){
        float room=speed>4.f?64.f:25.f;
        if(now<c->retry)return;
        c->retry=now+250;
        if(dist<room)return;
        /* Wait for a visible foreign vehicle in the same spot. */
        if(t258_occupied(p,now))return;
        t258_place(c,r,p,yaw,!near);
        t258_collision(c->e,1);flag(VIS,c->e,1);
        c->shown=1;c->stepped=now;c->off=0;c->retry=0;
        if(exists_native(ALPHA)&&exists_native(ALPHA_OFF)){init(ALPHA);ent(c->e);push(0);push(0);call();c->fade=now;}
        return;
    }
    if(c->fade){
        u64 shade=(now-c->fade)*255/600;
        if(shade>=255){init(ALPHA_OFF);ent(c->e);call();c->fade=0;}
        else{init(ALPHA);ent(c->e);push(shade);push(0);call();}
    }
    t258_seat(c,r,dist,now);
    if(rolling){
        int kin=dist>(c->kin?1600.f:2300.f);
        if(kin){
            Vec turn={r->rot[0],r->rot[1],yaw};
            if(!c->kin||!c->frozen){flag(FREEZE,c->e,1);c->frozen=1;c->driving=0;c->turned=(Vec){9,9,9};}
            setpos(c->e,p);
            if(ab(turn.x-c->turned.x)>.01f||ab(turn.y-c->turned.y)>.01f||ab(wrapped(turn.z-c->turned.z))>.008f){
                init(SETROT);ent(c->e);vec(turn);push(2);push(1);call();c->turned=turn;
            }
            c->kin=1;c->off=0;c->stepped=now;return;
        }
        c->kin=0;
    }else c->kin=0;
    if(now-c->stepped<(rolling?0u:(r->moving?150u:(near?700u:3000u))))return;
    c->stepped=now;
    Vec at=coords(c->e);
    if(!sane(at)||zero_position(at))return;
    float gap=d2(at,p);
    if(!rolling){
        if(c->driving&&(gap<.36f||!r->moving))t258_stop(c);
        if(c->frozen==near){flag(FREEZE,c->e,!near);c->frozen=!near;}
        /* A bumped car stays where it was pushed while the player is close. */
        if(gap<1.5f){c->off=0;return;}
        if(!c->off)c->off=now;
        if(now-c->off>3000&&dist>144.f&&d2(at,from)>144.f){t258_place(c,r,p,yaw,!near);c->off=0;}
        return;
    }
    if(gap>400.f){
        if(dist<100.f)return;
        t258_place(c,r,p,yaw,0);return;
    }
    if(!c->driving){
        flag(FREEZE,c->e,0);c->frozen=0;
        if(exists_native(HANDBRAKE)){init(HANDBRAKE);ent(c->e);push(0);call();}
        if(exists_native(SETENGINE)){init(SETENGINE);ent(c->e);push(1);push(1);push(0);call();}
        c->driving=1;
    }
    Vec move=cruise_velocity(at,p,v),have,pose;
    if(near&&ab(p.z-at.z)<1.3f&&vec_get(SPEED_VECTOR,c->e,0,&have))move.z=have.z<1.f?have.z:1.f;
    else move.z=v.z+clamp(4.f*(p.z-at.z),-3.f,3.f);
    if(!ride_vector25(move))return;
    init(SETVELOCITY);ent(c->e);vec(move);call();
    if(vec_get(ROTATION,c->e,2,&pose)&&(ab(wrapped(yaw-pose.z))>.02f||ab(r->turn)>.05f)){
        init(SETSPIN);ent(c->e);vec((Vec){0,0,cruise_yaw(pose.z,yaw,r->turn)});call();
    }
}
/* --- people on foot: the game walks them, we only give the orders --- */
static void t258_foot_hide(TFoot258*c,u64 now){
    if(c->shown&&exists(c->e)){
        if(c->walking){init(CLEAR);ent(c->e);push(1);push(1);call();}
        flag(VIS,c->e,0);t258_collision(c->e,0);flag(FREEZE,c->e,1);
    }
    c->shown=c->walking=c->id=0;c->idle=now;
}
static void t258_foot_release(TFoot258*c){
    if(nz(c->e)&&exists(c->e)&&exists_native(MISSION_ENTITY)){init(MISSION_ENTITY);ent(c->e);push(0);push(0);call();}
    *c=(TFoot258){0};
}
static void t258_foot_face(TFoot258*c,float yaw){
    if(exists_native(SETHEADING)){init(SETHEADING);ent(c->e);push(fl(yaw));call();}
}
static void t258_foot_step(TFoot258*c,const Walk258*r,Vec from,u64 now,u64 us){
    float age=(float)(us>snap258.sent?us-snap258.sent:0)*1e-6f;if(age>.4f)age=.4f;
    Vec v={r->vel[0],r->vel[1],r->vel[2]},p={r->pos[0]+age*v.x,r->pos[1]+age*v.y,r->pos[2]+age*v.z};
    float speed=norm2(v.x,v.y),dist=d2(from,p);int moving=speed>(c->walking?.15f:.35f);
    if(now-c->stepped<(c->shown?(moving||c->walking?220u:2500u):250u))return;
    c->stepped=now;
    if(now-c->checked>3000){
        c->checked=now;
        if(!exists(c->e)||entity_model(c->e)!=c->key){*c=(TFoot258){0};return;}
    }
    if(!c->shown){
        if(dist<36.f)return;
        setpos(c->e,p);t258_foot_face(c,r->yaw);t258_collision(c->e,1);
        flag(FREEZE,c->e,1);flag(VIS,c->e,1);c->shown=1;c->walking=0;return;
    }
    if(!moving){
        if(c->walking){
            init(CLEAR);ent(c->e);push(1);push(1);call();c->walking=0;c->stepped=now-2000;return;
        }
        Vec at=coords(c->e);
        if(!sane(at)||zero_position(at))return;
        if(d2(at,p)>1.f&&(dist>225.f||d2(at,p)>16.f))setpos(c->e,p);
        t258_foot_face(c,r->yaw);flag(FREEZE,c->e,1);return;
    }
    if((exists_native(RAGDOLL)&&query(RAGDOLL,c->e))||(exists_native(DEAD)&&query(DEAD,c->e)))return;
    Vec at=coords(c->e);if(!sane(at)||zero_position(at))return;
    float gap=d2(at,p);
    if(gap>49.f||ab(at.z-p.z)>2.5f){setpos(c->e,p);c->walking=0;gap=0;}
    /* A point ahead on the console's path, and a pace that closes the gap. */
    Vec goal={p.x+2.5f*v.x,p.y+2.5f*v.y,p.z+2.5f*v.z};
    float ahead=((p.x-at.x)*v.x+(p.y-at.y)*v.y)/speed;
    float pace=clamp((speed+clamp(.5f*ahead,-.6f,1.5f))/1.45f,1.f,3.f);
    if(!c->walking||now-c->ordered>1100||d2(goal,c->goal)>9.f||ab(pace-c->pace)>.5f){
        if(!c->walking)flag(FREEZE,c->e,0);
        direct_task_for256(c->e,goal,pace);flag(FORCE,c->e,1);
        c->walking=1;c->ordered=now;c->goal=goal;c->pace=pace;
    }
}
static const Walk258* t258_foot_row(const TFoot258*c){
    for(u32 i=0;i<T258_WALK;i++)if(snap258.walk[i].id==c->id&&snap258.walk[i].key==c->key)return &snap258.walk[i];
    return 0;
}
static void t258_feet(Vec from,u64 now,u64 begin){
    if(!exists_native(DIRECT)||!exists_native(CLEAR))return;
    for(u32 n=0;n<T258_FEET;n++){
        u32 j=(foot_i258+n)%T258_FEET;TFoot258*c=&tf258[j];if(!nz(c->e))continue;
        if(c->id){
            const Walk258*r=t258_foot_row(c);
            if(r)t258_foot_step(c,r,from,now,us258());else t258_foot_hide(c,now);
        }else if(now-c->idle>20000)t258_foot_release(c);
        if(us258()-begin>2600){foot_i258=j+1;return;}
    }
    for(u32 i=0;i<T258_WALK;i++){
        const Walk258*r=&snap258.walk[i];if(!r->id)continue;
        int have=0,fit=-1;
        for(u32 j=0;j<T258_FEET;j++){
            if(!nz(tf258[j].e))continue;
            if(tf258[j].id==r->id&&tf258[j].key==r->key)have=1;
            else if(!tf258[j].id&&tf258[j].key==r->key)fit=(int)j;
        }
        if(!have&&fit>=0){tf258[fit].id=r->id;tf258[fit].stepped=0;}
    }
}
/* One new person at a time, from the loader. */
static int t258_foot_spawn(u64 now){
    if(!exists_native(DIRECT)||!exists_native(CLEAR))return 0;
    Vec from=coords(me());const Walk258*best=0;float q=1e12f;
    for(u32 i=0;i<T258_WALK;i++){
        const Walk258*r=&snap258.walk[i];if(!r->id||t258_failed(r->key,now))continue;
        int have=0;for(u32 j=0;j<T258_FEET;j++)have|=nz(tf258[j].e)&&tf258[j].id==r->id&&tf258[j].key==r->key;
        float d=d2(from,(Vec){r->pos[0],r->pos[1],r->pos[2]});
        if(!have&&d>36.f&&d<q){q=d;best=r;}
    }
    if(!best)return 0;
    int cell=-1;for(u32 j=0;j<T258_FEET&&cell<0;j++)if(!nz(tf258[j].e))cell=(int)j;
    for(u32 j=0;j<T258_FEET&&cell<0;j++)if(!tf258[j].id){t258_foot_release(&tf258[j]);cell=(int)j;}
    if(cell<0)return 0;
    Walk258 r=*best;Ent e={0,0};
    act_busy251=1;int ok=act_create251(r.key,(MapVec24){r.pos[0],r.pos[1],r.pos[2],0},r.yaw,&e);act_busy251=0;
    now=GetTickCount64();spawn_at258=now+60;
    if(!ok||!nz(e)||!exists(e)||entity_model(e)!=r.key){t258_fail(r.key,now);return 1;}
    flag(VIS,e,0);t258_collision(e,0);flag(FREEZE,e,1);
    if(exists_native(MISSION_ENTITY)){init(MISSION_ENTITY);ent(e);push(1);push(1);call();}
    TFoot258*c=&tf258[cell];*c=(TFoot258){0};c->e=e;c->key=r.key;c->idle=c->checked=now;
    if(!active258)t258_foot_release(c);
    return 1;
}
static void t258_off(void){
    u64 now=GetTickCount64();
    if(active258){
        for(u32 j=0;j<T258_POOL;j++)if(nz(tc258[j].e)){t258_hide(&tc258[j],now);t258_release(&tc258[j]);}
        for(u32 j=0;j<T258_FEET;j++)if(nz(tf258[j].e)){t258_foot_hide(&tf258[j],now);t258_foot_release(&tf258[j]);}
        t258_restore_all();
    }
    active258=0;want258.id=0;rider258=0;
}
static HANDLE back_map258;static volatile Back258*back258;
static void t258_close(void){
    if(back258)UnmapViewOfFile((const void*)back258);
    if(back_map258)CloseHandle(back_map258);
    back258=0;back_map258=0;
    if(map258)UnmapViewOfFile((const void*)map258);
    if(mapping258)CloseHandle(mapping258);
    map258=0;mapping258=0;
}
static void t258_unload(void){t258_off();t258_close();act_unload251();}
static int t258_ready(void){
    const u64 ids[]={EX,ME,MODEL,POS,VIS,ISVISIBLE,SETPOS,SETROT,FREEZE,COLLISION,VEHICLE_IN,ENTERING,
        SITTING,PUTSEAT,SETVELOCITY,SETSPIN,SPEED_VECTOR,ROTATION,ISVEH,OCCUPANT,NEARBY};
    if(!act_create251||!act_create_car255||!init||!push||!call||!exists_native)return 0;
    for(u32 i=0;i<sizeof(ids)/sizeof(ids[0]);i++)if(!exists_native(ids[i]))return 0;
    return 1;
}
static int t258_read(void){
    static TSnap258 s; /* too large for a script stack */
    if(snap258.sent&&__atomic_load_n(&map258->seq,__ATOMIC_ACQUIRE)==snap258.seq)return 1;
    for(int i=0;i<4;i++){
        u32 a=__atomic_load_n(&map258->seq,__ATOMIC_ACQUIRE);
        if(!a||(a&1))continue;
        for(u32 k=0;k<sizeof(s)/8;k++)((u64*)&s)[k]=((volatile u64*)map258)[k];
        __atomic_thread_fence(__ATOMIC_ACQUIRE);
        if(a==__atomic_load_n(&map258->seq,__ATOMIC_ACQUIRE)){snap258=s;snap258.seq=a;return 1;}
    }
    return 0;
}
/* One car, one copy. Five times a second, compare the rows with the cars this
 * player has used, and with the one the console player drives. */
static void t258_same(Ent in,u64 now){
    static u64 at;static struct {Ent e;Vec p;u64 when;} was[8];static Ent lent;static u64 lent_at;
    if(now<at)return;
    at=now+200;
    const Rider258*r=&snap258.rider;
    for(u32 k=0;k<8;k++){
        Ent e=own258[k];if(!nz(e))continue;
        int again=0;for(u32 j=0;j<k;j++)again|=equal(own258[j],e);
        if(again)continue;
        if(!exists(e)){own258[k]=(Ent){0,0};continue;}
        if(!query(ISVISIBLE,e))continue;
        Vec p=coords(e);if(!sane(p)||zero_position(p))continue;
        float speed=0;
        if(equal(was[k].e,e)&&now>was[k].when&&now-was[k].when<1000)speed=norm2(p.x-was[k].p.x,p.y-was[k].p.y)*1000.f/(float)(now-was[k].when);
        was[k].e=e;was[k].p=p;was[k].when=now;
        u64 model=entity_model(e);float reach=sq(2.4f+.5f*(speed>40.f?40.f:speed));
        for(u32 i=0;i<32;i++)if(taken258[i].id&&equal(taken258[i].car,e)&&equal(e,in))taken258[i].until=now+10000;
        for(u32 i=0;i<T258_N;i++){
            const TRow258*w=&snap258.row[i];
            if(w->id&&w->key==model&&d2(p,(Vec){w->pos[0],w->pos[1],w->pos[2]})<reach)t258_take(w->id,e,now+10000);
        }
        /* The console player drives off in it: the link shows that car, so the
         * one left standing here has to go. */
        if(equal(e,in)||equal(e,car))continue;
        if(r->on==2&&(u32)model==r->key&&d2(p,(Vec){r->pos[0],r->pos[1],r->pos[2]})<16.f){lent=e;lent_at=now;}
        if(equal(lent,e)&&now-lent_at<15000&&car_visible&&nz(car)&&exists(car)&&entity_model(car)==model&&query(ISVISIBLE,car)){
            int empty=1;for(int seat=-1;seat<4&&empty;seat++){Ent x;if(!read_occupant253(e,seat,&x))break;empty=!nz(x);}
            if(!empty)continue;
            flag(VIS,e,0);t258_collision(e,0);flag(FREEZE,e,1);
            if(exists_native(MISSION_ENTITY)){init(MISSION_ENTITY);ent(e);push(0);push(0);call();}
            for(u32 j=0;j<8;j++)if(equal(own258[j],e))own258[j]=(Ent){0,0};
            for(u32 j=0;j<32;j++)if(equal(taken258[j].car,e))taken258[j].until=0;
            lent=(Ent){0,0};
        }
    }
}
static void t258_pump(u64 now){
    t258_read();
    u64 begin=us258();
    if(!snap258.sent||begin>snap258.sent+2000000){t258_off();return;}
    Ent local=me();if(!nz(local)||!exists(local))return;
    Vec from=coords(local);if(!sane(from)||zero_position(from))return;
    active258=1;
    {static u64 last;u64 gap=begin>last?begin-last:0;last=begin;if(gap>60000)gap=60000;frame258+=(gap*1e-6f*.5f-frame258)*.2f;}
    Ent in={0,0},entering={0,0};
    if(!read_vehicle253(local,VEHICLE_IN,&in)||!read_vehicle253(local,ENTERING,&entering))return;
    for(int k=0;k<2;k++){
        Ent e=k?entering:in;if(!nz(e))continue;
        int known=0;for(u32 i=0;i<8;i++)known|=equal(own258[i],e);
        for(u32 j=0;j<T258_POOL;j++)if(equal(tc258[j].e,e)){t258_give(&tc258[j],now);known=1;}
        if(!known)own258[own_n258++%8]=e;
    }
    t258_same(in,now);
    int of[T258_N];
    for(u32 i=0;i<T258_N;i++)of[i]=-1;
    for(u32 j=0;j<T258_POOL;j++){
        TCar258*c=&tc258[j];if(!nz(c->e))continue;
        if(c->id){
            int found=-1;
            for(u32 i=0;i<T258_N;i++)if(snap258.row[i].id==c->id&&snap258.row[i].key==c->key)found=(int)i;
            if(found>=0&&!t258_taken(c->id,now))of[found]=(int)j;else t258_hide(c,now);
        }else if(now-c->idle>20000)t258_release(c);
    }
    want258.id=0;float best=1e12f;
    for(u32 i=0;i<T258_N;i++){
        const TRow258*r=&snap258.row[i];
        if(!r->id||of[i]>=0||t258_taken(r->id,now))continue;
        int fit=-1;
        for(u32 j=0;j<T258_POOL;j++){
            TCar258*c=&tc258[j];
            if(!nz(c->e)||c->id||c->key!=r->key)continue;
            if(fit<0||(nz(c->rider)!=0)==(r->driver!=0))fit=(int)j;
        }
        if(fit>=0){tc258[fit].id=r->id;tc258[fit].look=0;tc258[fit].tries=0;of[i]=fit;continue;}
        Vec p={r->pos[0],r->pos[1],r->pos[2]};float q=d2(from,p);
        if(q<25.f||t258_failed(r->key,now)||t258_failed(t258_far(r),now))continue;
        if(r->moving)q*=.25f;
        if(q<best){best=q;want258=*r;}
    }
    /* Moving cars first, then the rest in turn, within a fixed time. */
    for(int pass=0;pass<2;pass++)for(u32 n=0;n<T258_N;n++){
        u32 i=(cursor258+n)%T258_N;
        if(of[i]<0||(snap258.row[i].moving!=0)!=(pass==0))continue;
        t258_step(&tc258[of[i]],&snap258.row[i],local,from,now,us258());
        if(us258()-begin>2200){cursor258=i+1;t258_feet(from,now,us258()-2000);return;}
    }
    t258_feet(from,now,begin);
    if((++foot_turn258&1)&&snap258.count>=4&&us258()-begin<1600)t258_sweep(local,from,now);
}
/* The exact paint of the console, taken from its complete part list. */
static void t258_paint(void){
    static u32 parts[T258_PARTS];
    if(!map258||!p24_add||!p25_supported())return;
    for(u32 j=0;j<T258_POOL;j++){
        TCar258*c=&tc258[j];if(!c->id||!c->shown)continue;
        for(u32 i=0;i<T258_N;i++){
            const TRow258*r=&snap258.row[i];
            if(r->id!=c->id||r->key!=c->key||!r->look||r->look==c->look||!r->nparts||r->nparts>T258_PARTS)continue;
            u32 look=r->look,n=r->nparts,found=0,count=0;u32 id=c->id;Ent e=c->e;
            for(u32 k=0;k<n;k++)parts[k]=map258->parts[i][k];
            if(map258->row[i].look!=look)return;
            for(u32 k=0;k<n;k++){
                if(p25_is_primary(parts[k])){found=parts[k];count++;}
                if(k%10==9){waitms(0);if(!map258||c->id!=id||!equal(c->e,e))return;}
            }
            c->look=look;
            if(count==1&&exists(e)&&p25_read(e)!=found)p24_add(e,found);
            return;
        }
    }
}
static void t258_spawn(void){
    u64 now=GetTickCount64();
    if(act_busy251||now<spawn_at258)return;
    static u32 turn;
    if(active258&&(++turn%3==0||(!rider258&&!want258.id))&&t258_foot_spawn(now))return;
    if(rider258){
        u32 j=rider258-1;u64 key=rider_key258;TCar258*c=&tc258[j];Ent car0=c->e,e={0,0};
        if(!nz(car0)||nz(c->rider)||!c->shown||!exists(car0)){rider258=0;return;}
        Vec p=coords(car0);
        act_busy251=1;int ok=act_create251(key,(MapVec24){p.x,p.y,p.z+1.5f,0},0,&e);act_busy251=0;
        now=GetTickCount64();spawn_at258=now+60;rider258=0;
        if(!ok||!nz(e)||!exists(e)||entity_model(e)!=key){t258_fail(key,now);return;}
        flag(VIS,e,0);flag(FREEZE,e,1);t258_collision(e,0);
        if(exists_native(MISSION_ENTITY)){init(MISSION_ENTITY);ent(e);push(1);push(1);call();}
        if(!equal(c->e,car0)||nz(c->rider)||!active258){
            init(MISSION_ENTITY);ent(e);push(0);push(0);call();return;
        }
        c->rider=e;c->seat_at=0;c->tries=0;return;
    }
    TRow258 r=want258;if(!r.id||!active258)return;
    want258.id=0;
    int cell=-1;u64 oldest=~0ULL;
    for(u32 j=0;j<T258_POOL&&cell<0;j++)if(!nz(tc258[j].e))cell=(int)j;
    if(cell<0){
        for(u32 j=0;j<T258_POOL;j++)if(!tc258[j].id&&tc258[j].idle<oldest){oldest=tc258[j].idle;cell=(int)j;}
        if(cell<0)return;
        t258_release(&tc258[cell]);
    }
    if(!model_runtime_strict(r.key)){t258_fail(r.key,now+50000);return;}
    Ent e={0,0};
    act_busy251=1;int ok=act_create_car255(r.key,(MapVec24){r.pos[0],r.pos[1],r.pos[2],0},r.rot[2],&e);act_busy251=0;
    now=GetTickCount64();spawn_at258=now+60;
    if(!ok||!nz(e)||!exists(e)||t258_protected(e)||entity_model(e)!=r.key||!query(ISVEH,e)){
        Vec w=coords(me());t258_fail(d2(w,(Vec){r.pos[0],r.pos[1],r.pos[2]})<14400.f?r.key:t258_far(&r),now);return;
    }
    flag(VIS,e,0);t258_collision(e,0);flag(FREEZE,e,1);
    if(exists_native(MISSION_ENTITY)){init(MISSION_ENTITY);ent(e);push(1);push(1);call();}
    TCar258*c=&tc258[cell];*c=(TCar258){0};c->e=e;c->key=r.key;c->frozen=1;c->idle=c->checked=now;
    if(!active258)t258_release(c);
}
/* --- the console player as a passenger ---------------------------------------
 * The console often reports the front seat with the number of a rear one, and
 * the regular route then leaves the body hanging at the door. Seat it directly
 * in the car this player drives, and take it out again when the console does. */
static u32 ride258,ride_tries258;static Ent ride_car258;static u64 ride_at258,ride_out258,ride_lost258,ride_wait258;
static void t258_unbind(void){
    /* Drop the regular link only. The car belongs to the local player. */
    car_ready=car_visible=car_seats=car_adopted=0;car_cruise=car_engine=remote_seated=0;
    car_model=seat_attempt_at=exit_since=exit_retry_at=car_heading_tick=0;reset_ride_state();reset_seat_confirmation();reset_exit252();car_diag_valid=0;
}
static void t258_leave(u64 now,int quick){
    if(exists(ped)&&exists(ride_car258)&&sitting_in(ped,ride_car258)){
        flag(FREEZE,ped,0);init(TASK_LEAVE);ent(ped);ent(ride_car258);push(quick?8:0);push(0);push(0);push(0);push(0);call();
    }
    ride258=2;ride_out258=now;
}
static void t258_ride_end(void){
    ride258=0;ride_car258=(Ent){0,0};ride_tries258=0;ride_wait258=0;
    active=0;task_on=0;moving_state=0;reveal_after=0;
}
static int t258_free_seat(Ent x,const Rider258*r){
    int n=(int)vehicle_seats(x,entity_model(x)),want=r->seat;
    if(n<2)n=2; /* the game gave two different counts: only the front seat is sure */
    if(want>=n-1||(want==1&&r->along>-.6f))want=0;
    for(int i=-1;i<n-1;i++){
        int seat=i<0?want:i;Ent who;
        if(read_occupant253(x,seat,&who)&&(!nz(who)||equal(who,ped)))return seat;
    }
    return 99;
}
/* 1 while this code owns the console player's body. */
static int t258_ride(u64 now){
    const Rider258*r=&snap258.rider;
    int claim=active258&&r->on==1&&us258()<snap258.sent+900000;
    if(!claim&&!ride258){ride_wait258=0;ride_tries258=0;return 0;}
    if(!armed||!exists(ped)||equal(ped,me())||limp()){if(ride258)t258_ride_end();return 0;}
    if(ride258==2){
        if(sitting_in(ped,ride_car258)){
            if(now-ride_out258>4500){t258_ride_end();return 0;}
            if(now-ride_out258>2600&&now-ride_at258>1000){
                ride_at258=now;init(TASK_LEAVE);ent(ped);ent(ride_car258);push(8);push(0);push(0);push(0);push(0);call();
            }
            return 1;
        }
        if(now-ride_out258<700)return 1;
        t258_ride_end();return 0;
    }
    Vec goal={r->pos[0],r->pos[1],r->pos[2]};
    if(ride258==1){
        int ok=claim&&exists(ride_car258)&&(u32)entity_model(ride_car258)==r->key&&d2(coords(ride_car258),goal)<10000.f;
        if(ok)ride_lost258=0;
        else{
            if(!ride_lost258)ride_lost258=now;
            if(now-ride_lost258>450){t258_leave(now,0);ride_lost258=0;}
            return 1;
        }
        if(sitting_in(ped,ride_car258)){ride_tries258=0;return 1;}
        if(ride_tries258>=6){t258_ride_end();ride_tries258=6;return 0;}
    }
    Ent x=ride_car258;
    if(!ride258){
        Ent local=me(),driver;Vec v={0};
        if(ride_tries258>=6)return 0;
        if(!read_vehicle253(local,VEHICLE_IN,&x)||!nz(x)||!exists(x)||(u32)entity_model(x)!=r->key||
           !read_occupant253(x,-1,&driver)||!equal(driver,local))return 0;
        vec_get(SPEED_VECTOR,x,0,&v);
        if(d2(coords(x),goal)>sq(5.f+cruise_speed(v)))return 0;
        if(car_cruise){
            /* The regular route seated it by itself: leave it alone. */
            if(equal(car,x)&&sitting_in(ped,x)){ride_wait258=0;return 0;}
            if(!ride_wait258)ride_wait258=now;
            if(now-ride_wait258<(equal(car,x)?600u:1200u))return 0;
            t258_unbind();
        }
    }
    if(now<ride_at258+600)return ride258!=0;
    int seat=t258_free_seat(x,r);if(seat==99)return ride258!=0;
    ride_at258=now;ride_tries258++;ride_car258=x;ride258=1;ride_wait258=0;
    active=0;task_on=0;moving_state=0;
    clear();flag(FREEZE,ped,0);flag(VIS,ped,1);init(PUTSEAT);ent(ped);ent(x);push((u64)(long long)seat);call();
    return 1;
}
/* --- weapon in hand, both ways ---------------------------------------------- */
static HANDLE back_map258;static volatile Back258*back258;
static int (*give_weapon258)(const Ent*,u32);
static u32 t258_held(Ent e){init(HELD_WEAPON);ent(e);u64*r=call();return r?(u32)r[0]:0;}
static int t258_weapon_ok(u32 w){init(WEAPON_VALID);push(w);u64*r=call();return r&&(u32)r[0]!=0;}
static void t258_weapon(void){
    static u64 next,retry;static Ent who;static u32 last,tries;
    u64 now=GetTickCount64();if(now<next)return;
    next=now+150;
    if(!exists_native(HELD_WEAPON)||!exists_native(SET_WEAPON)||!exists_native(HAS_WEAPON)||!exists_native(WEAPON_VALID))return;
    Ent local=me();
    if(back258&&nz(local)&&exists(local)){
        u32 w=t258_held(local);if(!w||(w!=UNARMED258&&!t258_weapon_ok(w)))w=UNARMED258;
        back258->weapon=w;back258->at=us258();
    }
    u32 want=snap258.rider.weapon;Ent body=ped;
    if(!want||!armed||!nz(body)||equal(body,local)||!exists(body)||limp()||!query(ISVISIBLE,body)||ride258||car_cruise)return;
    if(!equal(body,who)||want!=last){who=body;last=want;tries=0;retry=0;}
    u32 held=t258_held(body);
    if(back258)back258->held=held;
    if(held==want||(want==UNARMED258&&!held)){
        tries=0;if(back258){back258->want=want;back258->state=1;}
        return;
    }
    if(tries>=4){if(back258){back258->want=want;back258->state=2;}return;}
    if(now<retry)return;
    retry=now+700;tries++;
    if(want!=UNARMED258){
        if(!t258_weapon_ok(want)){tries=4;return;}
        init(HAS_WEAPON);ent(body);push(want);push(0);push(0);u64*r=call();
        if(!r||!(u32)r[0]){
            if(!give_weapon258){tries=4;return;}
            give_weapon258(&body,want);waitms(120);
            if(!active258||!equal(body,ped)||!exists(body)||limp())return;
        }
    }
    init(SET_WEAPON);ent(body);push(want);push(1);push(0);push(0);push(0);push(0);call();
}
static void t258_loader(void){
    for(;;){
        if(active258){t258_weapon();t258_spawn();t258_paint();}
        waitms(active258?25:300);
    }
}
static void t258_script(void){
    for(;;){
        u64 now=GetTickCount64();
        if(!map258){
            if(now>=open_at258){
                open_at258=now+1000;
                mapping258=OpenFileMappingA(4,0,"Local\\ViceLAN258_traffic_v4");
                if(mapping258)map258=MapViewOfFile(mapping258,4,0,0,sizeof(TMap258));
                if(!map258||!t258_ready())t258_close();
                else{
                    back_map258=OpenFileMappingA(6,0,"Local\\ViceLAN258_traffic_v4_back");
                    if(back_map258)back258=MapViewOfFile(back_map258,6,0,0,sizeof(Back258));
                }
            }
        }else{
            t258_pump(now);
            /* A closed server leaves the page behind: let a new one replace it. */
            if(!active258){t258_close();snap258.sent=0;open_at258=now+1000;}
        }
        waitms(map258?0:250);
    }
}
#endif

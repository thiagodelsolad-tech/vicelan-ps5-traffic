#ifndef VICELAN_GROUP255_CARS
#define VICELAN_GROUP255_CARS
/* Secondary drivers are visual only. A group peer never grants a seat,
   supplies a GUID or nominates a world vehicle. Pair each directly created
   vehicle with its own driver so a delayed seat animation cannot swallow a
   returning foot actor. Keep a bounded, reusable cache instead of deleting
   world entities, borrowing a primary car or spawning on each dismount. */
#define GROUP_POOL255 32
typedef struct {
    u64 key,actor,retry,seat_at;
    Ent e,rider;
    u32 owner,seats,visible,riding,attempts,failed,seat_tries,pending;
    Vec rot;
    /* Independent motion state. Never borrow the primary vehicle's
       heading, current speed, motor state or acknowledgement window. */
    u64 sampled256,blocked256,fallback256;
    Vec sample256,velocity256;
    float heading256,turn256;
    u32 driving256,spinning256,motor256;
} GroupCar255;
static GroupCar255 gc255[GROUP_POOL255];
/* PS5 traffic is solid while shown. Never leave a hidden car solid. */
static int group_traffic258(const GroupCar255*g){
    return g->owner&&g->owner<=ACT_N251&&av251[g->owner-1].pose.cid>=65001;
}
static void group_solid258(GroupCar255*g){
    if(!group_traffic258(g))return;
    init(COLLISION);ent(g->e);push(1);push(0);push(0);call();
}
static int group_driving256(u32 i){
    if(i>=ACT_N251||av251[i].state!=6)return 0;
    for(u32 j=0;j<GROUP_POOL255;j++){
        GroupCar255*g=&gc255[j];
        if(g->owner==i+1)return g->visible&&g->riding&&g->driving256;
    }
    return 0;
}
static int group_reserved255(Ent e){
    if(!nz(e))return 0;
    if(t258_ours(e))return 1;
    for(u32 j=0;j<GROUP_POOL255;j++)
        if(equal(e,gc255[j].e)||equal(e,gc255[j].rider))return 1;
    for(u32 j=0;j<ACT_N251;j++)
        if(equal(e,av251[j].copy[0].handle)||equal(e,av251[j].copy[1].handle))return 1;
    return 0;
}
static int group_supported255(void){
    static int available;
    if(!available)available=act_create_car255&&(!p24_has||p24_has("spawnVehicle")==1)&&
       car_native_ok()&&exists_native(CLOSEST_CAR)&&exists_native(MODEL_VALID)&&
       exists_native(MODEL_VEHICLE)?1:-1;
    return available>0;
}
static GroupCar255* group_get255(u32 owner,u64 key,u64 actor){
    GroupCar255 *match=0,*vacant=0;
    for(u32 j=0;j<GROUP_POOL255;j++){
        GroupCar255*g=&gc255[j];
        if(g->owner==owner)return g->key==key&&g->actor==actor?g:0;
        if(!g->owner&&g->key==key&&g->actor==actor)match=g;
        if(!vacant&&!g->key)vacant=g;
    }
    GroupCar255*g=match?match:vacant;
    if(g){g->owner=owner;g->key=key;g->actor=actor;g->seat_tries=0;}
    return g;
}
/* Query all seats including driver. A failed native read is not an empty
   seat. Never move a car containing an unknown actor or a local entrant. */
static int group_owned255(GroupCar255*g,Ent local,int*seated){
    Ent e=g->e,x;
    *seated=0;
    if(!act_owned251(e,local,g->key,0)||!query(ISVEH,e)||
       !read_vehicle253(local,VEHICLE_IN,&x)||equal(x,e)||
       !read_vehicle253(local,ENTERING,&x)||equal(x,e))return 0;
    if(!g->seats)g->seats=vehicle_seats(e,g->key);
    if(!g->seats||g->seats>seat_limit257(g->key))return 0;
    if(nz(g->rider)&&!act_owned251(g->rider,local,g->actor,0))return 0;
    for(u32 n=0;n<g->seats;n++){
        if(!read_occupant253(e,(int)n-1,&x))return 0;
        if(nz(x)){
            if(n||!equal(x,g->rider))return 0;
            *seated=1;
        }
    }
    return 1;
}
/* Stop only after rechecking the GUID, model, entrant and all seats.
   If a local occupant appears, defer all car writes to cleanup. */
static void group_park256(GroupCar255*g){
    if(g->driving256){
        if(exists_native(SETVELOCITY)){
            init(SETVELOCITY);ent(g->e);vec((Vec){0});call();
        }
        if(g->spinning256&&exists_native(SETSPIN)){
            init(SETSPIN);ent(g->e);vec((Vec){0});call();
        }
        flag(FREEZE,g->e,1);
        if(!craft_kind253(g->key)&&exists_native(HANDBRAKE)){init(HANDBRAKE);ent(g->e);push(1);call();}
        if(g->motor256&&exists_native(SETENGINE)){
            init(SETENGINE);ent(g->e);push(0);push(1);push(0);call();
        }
    }
    g->motor256=g->spinning256=g->driving256=0;
    g->sampled256=g->blocked256=0;
}
/* Use capture timestamps, not the script frame rate, for yaw and speed.
   One velocity spike cannot launch a stationary replica. Sustained fast
   motion is confirmed by the distance travelled along the sampled vector. */
static void group_sample256(GroupCar255*g,const ActPose251*r,Vec measured){
    u64 t=r->observed;
    if(g->sampled256&&t>=g->sampled256&&t-g->sampled256<15)return;
    Vec v=r->vel;
    float speed=cruise_speed(v),observed=cruise_speed(measured),turn=0;
    if(g->sampled256&&t>g->sampled256&&t-g->sampled256<=350){
        float dt=.001f*(float)(t-g->sampled256);
        Vec d={r->pos.x-g->sample256.x,r->pos.y-g->sample256.y,r->pos.z-g->sample256.z};
        if(speed>.01f)observed=maxf(observed,(d.x*v.x+d.y*v.y+d.z*v.z)/(speed*dt));
        turn=clamp(wrapped(r->yaw-g->heading256)/dt,-3.f,3.f);
    }
    float limit=1.25f*observed+40.f;
    if(speed>limit){float k=limit/speed;v.x*=k;v.y*=k;v.z*=k;}
    g->sampled256=t;g->sample256=r->pos;g->heading256=r->yaw;
    g->velocity256=v;g->turn256=turn;
}
/* Keep collision disabled for display copies. Release the vehicle's
   original spawn freeze only with a verified driver. Use the same linear
   controller and yaw tracking as the primary car but independent state.
   The game is responsible for tire and driver animation. */
static float minf258(float a,float b){return a<b?a:b;}
static int group_drive256(GroupCar255*g,const ActPose251*r,Vec p,Vec rot,u64 now){
    if(now<g->fallback256||!exists_native(SETVELOCITY)||
       (!group_traffic258(g)&&d2(r->vel,(Vec){0})<(g->driving256?.0225f:.09f)))return 0;
    Vec old=coords(g->e),measured,attitude;
    if(!ride_vector25(old)||zero_position(old)||d2(old,p)>sq(20.f)||
       !vec_get(SPEED_VECTOR,g->e,0,&measured)||!ride_vector25(measured)||
       !vec_get(ROTATION,g->e,2,&attitude)||!valid_heading(attitude.x)||
       !valid_heading(attitude.y)||!valid_heading(attitude.z))return 0;
    /* A streamed-out or frozen SDK object may ignore velocity writes.
       Keep the former transform path usable until physics recovers. */
    if(g->driving256&&d2(measured,(Vec){0})<.04f&&d2(old,p)>1.f){
        if(!g->blocked256)g->blocked256=now;
        if(now-g->blocked256>=(group_traffic258(g)?4000u:300u)){g->fallback256=now+2000;return 0;}
    }else g->blocked256=0;
    group_sample256(g,r,measured);
    int kind=craft_kind253(g->key);
    Vec velocity;
    if(kind)velocity=craft_velocity253(kind,old,p,g->velocity256,0);
    else{
        velocity=cruise_velocity(old,p,g->velocity256);
        /* Without contact forces allow a bounded correction on a slope. */
        velocity.z=g->velocity256.z+clamp(4.f*(p.z-old.z),-3.f,3.f);
        /* Far from the player the road may have no collision loaded. */
        if(group_traffic258(g)&&ab(p.z-old.z)<1.3f&&d2(coords(me()),old)<4900.f)
            velocity.z=minf258(measured.z,1.f);
    }
    if(!ride_vector25(velocity))return 0;
    if(!g->driving256){
        flag(FREEZE,g->e,0);
        if(!kind&&exists_native(HANDBRAKE)){init(HANDBRAKE);ent(g->e);push(0);call();}
        if(exists_native(SETENGINE)){
            init(SETENGINE);ent(g->e);push(1);push(1);push(0);call();g->motor256=1;
        }
        g->driving256=1;
    }
    init(SETVELOCITY);ent(g->e);vec(velocity);call();
    if(kind){
        u64 last=av251[g->owner-1].rendered;
        float dt=last&&now>last?.001f*(float)(now-last):.05f;
        Vec step=craft_attitude253(kind,attitude,rot,dt);
        if(d2(step,attitude)>.000001f){
            init(SETROT);ent(g->e);vec(step);push(2);push(1);call();
        }
    }else if(exists_native(SETSPIN)){
        float turn=now-r->observed<140?g->turn256:0.f;
        Vec spin={clamp(4.f*wrapped(rot.x-attitude.x),-2.f,2.f),
                  clamp(4.f*wrapped(rot.y-attitude.y),-2.f,2.f),
                  cruise_yaw(attitude.z,rot.z,turn)};
        if(group_traffic258(g)){
            spin.x=spin.y=0;
            if(ab(spin.z)<.12f&&ab(wrapped(rot.z-attitude.z))<.03f)return 1;
        }
        init(SETSPIN);ent(g->e);vec(spin);call();g->spinning256=1;
    }else if(d2(attitude,rot)>.0004f){
        Vec step=craft_attitude253(3,attitude,rot,.05f);
        init(SETROT);ent(g->e);vec(step);push(2);push(1);call();
    }
    return 1;
}
/* If a seat read failed during a leave, recheck only these direct copies.
   An occupied car is always left alone. Bound this work even after unlink. */
static u64 group_cleanup_at255;
static void group_cleanup255(u64 now){
    if(!group_cleanup_at255||now<group_cleanup_at255)return;
    group_cleanup_at255=0;
    for(u32 j=0;j<GROUP_POOL255;j++){
        GroupCar255*g=&gc255[j];
        if(!g->pending||g->owner)continue;
        int seated;
        if(group_owned255(g,me(),&seated)){group_park256(g);act_nocollision251(g->e);flag(VIS,g->e,0);g->pending=0;}
        else if(--g->pending)group_cleanup_at255=now+1000;
    }
}
static void group_hide255(ActView251*v){
    u32 owner=1+(u32)(v-av251);
    for(u32 j=0;j<GROUP_POOL255;j++){
        GroupCar255*g=&gc255[j];
        if(g->owner!=owner)continue;
        if(g->visible||g->riding||g->driving256){
            Ent local=me();int seated;
            if(!nz(local)){act_cleanup251=1;return;}
            if(g->riding&&act_owned251(g->rider,local,g->actor,0))flag(VIS,g->rider,0);
            if(g->visible||g->driving256){
                if(group_owned255(g,local,&seated)){group_park256(g);act_nocollision251(g->e);flag(VIS,g->e,0);}
                else g->pending=20;
            }
        }
        /* Empty failed reservations never consume cache slots. */
        if(!nz(g->e)&&!g->failed)*g=(GroupCar255){0};
        g->owner=g->riding=g->visible=0;g->fallback256=0;v->rendered=0;
        if(g->pending&&!group_cleanup_at255)group_cleanup_at255=GetTickCount64()+1000;
    }
}
static int group_clear255(Vec p,Ent ignore,int kind,u32 road){
    float clearance=road?road_clearance257(road):craft_clearance253(kind);
    /* Match the primary craft probe around the intended location. The
       additional queries run only before creation or a fresh reveal. */
    const Vec offsets[]={{0,0,0},{1.5f,0,0},{-1.5f,0,0},{0,1.5f,0},{0,-1.5f,0}};
    for(u32 i=0;i<(kind||road?5u:1u);i++){
        Vec q={p.x+offsets[i].x,p.y+offsets[i].y,p.z};
        init(CLOSEST_CAR);vec(q);push(fl(clearance));push(0);push(70);
        u64*r=call();if(!r)return 0;
        Ent e={r[0],r[1]};
        if(nz(e)&&!equal(e,ignore)&&!(group_reserved255(e)&&!query(ISVISIBLE,e)))return 0;
    }
    return 1;
}
static int group_conflict255(GroupCar255*g,Vec p){
    if(car_ready&&car_model==g->key&&exists(car)){
        Vec q=coords(car);
        if(!sane(q)||d2(q,p)<64.f)return 1;
    }
    for(u32 j=0;j<GROUP_POOL255;j++){
        GroupCar255*h=&gc255[j];
        if(h!=g&&h->visible&&h->owner&&h->key==g->key&&d2(av251[h->owner-1].last,p)<64.f)return 1;
    }
    return 0;
}
static void group_schedule255(u32 i,GroupCar255*g,u64 now){
    if(!g->failed&&g->attempts<3&&!act_busy251&&!act_pending251&&
       now>=g->retry&&now>=act_spawn_at251)act_pending251=i+1;
}
static void group_move255(u32 i,Ent local,Vec from,u64 now){
    ActView251*v=&av251[i];ActPose251*r=&v->pose;
    if(!group_supported255()){v->state=5;return;}
    u64 key=act_car255(r);
    int kind=craft_kind253(key);
    u32 road=road_class257(key);
    float minimum=kind?sq(craft_clearance253(kind)):sq(road_clearance257(road));
    float dist=d2(from,r->pos);
    if(!sane(from)||zero_position(from)||dist>21025.f){
        group_hide255(v);v->state=3;return;
    }
    GroupCar255*g=group_get255(i+1,key,r->model);
    if(!g){v->state=5;return;}
    if(!g->visible&&(dist>9025.f||((kind||road)&&dist<minimum))){group_hide255(v);v->state=3;return;}
    if(group_conflict255(g,r->pos)){group_hide255(v);v->state=8;return;}
    if(!nz(g->e)){
        if(dist<minimum){v->state=3;return;}
        v->state=g->failed||g->attempts>=3?5:4;
        group_schedule255(i,g,now);return;
    }
    int seated;
    if(!group_owned255(g,local,&seated)){group_hide255(v);v->state=8;return;}
    float dt=.001f*(float)(now-r->observed);if(dt>(group_traffic258(g)?.35f:.12f))dt=group_traffic258(g)?.35f:.12f;
    float speed=cruise_speed(r->vel);
    if(speed*dt>10.f)dt=10.f/speed;
    Vec p={r->pos.x+dt*r->vel.x,r->pos.y+dt*r->vel.y,r->pos.z+dt*r->vel.z};
    Vec rot=act_rotation255(r);
    if(!sane(p)||ab(p.x)>=10000||ab(p.y)>=10000||ab(p.z)>=10000||
       (!g->visible&&(((kind||road)&&d2(from,p)<minimum)||(group_traffic258(g)&&d2(from,p)<36.f)||!group_clear255(p,g->e,kind,road)))){
        group_hide255(v);v->state=8;return;
    }
    Ent current,entering;
    int verified=seated&&sitting_in(g->rider,g->e)&&
        read_vehicle253(g->rider,VEHICLE_IN,&current)&&equal(current,g->e);
    if(g->visible&&act_check_visibility258(v,i,now)){
        /* An invisible body must pass fresh clearance before being shown.
           A lost rider alone can be restored on the same verified seat. */
        if(!query(ISVISIBLE,g->e)){group_hide255(v);v->state=4;return;}
        if(g->riding&&verified&&!query(ISVISIBLE,g->rider)){
            flag(VIS,g->rider,1);
            if(!query(ISVISIBLE,g->rider)){group_hide255(v);v->state=4;return;}
        }
    }
    if(g->visible&&g->riding&&verified){
        /* An old sample is not renewed by fresh mailbox writes. */
        if(now-r->observed>240){
            /* Let a solid car roll on through a short gap instead of freezing. */
            if(!group_traffic258(g)||now-r->observed>800)group_park256(g);
            v->state=6;return;
        }
        if(group_drive256(g,r,p,rot,now)){
            v->rendered=now;v->last=p;g->rot=rot;v->state=6;return;
        }
    }
    int was_moving=g->driving256;
    if(was_moving)group_park256(g);
    if(was_moving||!g->visible||!v->rendered||d2(v->last,p)>.0001f||d2(rot,g->rot)>.00001f){
        /* Never place a solid car on top of the local player. */
        if(g->visible&&group_traffic258(g)&&d2(from,p)<12.25f){v->state=8;return;}
        setpos(g->e,p);init(SETROT);ent(g->e);vec(rot);push(2);push(1);call();
        v->rendered=now;v->last=p;g->rot=rot;
    }
    if(!g->visible){
        Vec check=coords(g->e);
        if(!sane(check)||d2(check,p)>1.f){v->state=5;return;}
        flag(VIS,g->e,1);
        if(!query(ISVISIBLE,g->e)){flag(VIS,g->e,0);v->state=5;return;}
        g->pending=0;g->visible=1;
        group_solid258(g);
    }
    v->state=7;
    if(!nz(g->rider)){
        if(exists_native(PUTSEAT)&&dist>=minimum&&dist<=9025.f)group_schedule255(i,g,now);
        return;
    }
    if(verified){
        if(!g->riding){
            flag(VIS,g->rider,1);
            if(!query(ISVISIBLE,g->rider)){flag(VIS,g->rider,0);return;}
            g->riding=1;
        }
        v->state=6;return;
    }
    if(g->riding){flag(VIS,g->rider,0);g->riding=0;}
    if(!seated&&now>=g->seat_at&&g->seat_tries<3&&exists_native(PUTSEAT)&&
       read_vehicle253(g->rider,VEHICLE_IN,&current)&&!nz(current)&&
       read_vehicle253(g->rider,ENTERING,&entering)&&!nz(entering)){
        g->seat_at=now+800;g->seat_tries++;
        flag(FREEZE,g->rider,0);
        init(PUTSEAT);ent(g->rider);ent(g->e);push(~0ULL);call();
    }
}
/* One yielding SDK creation on the loader fiber. Never retain a mailbox
   pointer across it. Hide a confirmed return immediately, even after leave.
   The main fiber rechecks the latest membership before anything is shown. */
static void group_spawn255(u32 i,ActPose251 r,u64 now){
    if(!group_supported255())return;
    Ent local=me();if(!nz(local)||!exists(local))return;
    Vec from=coords(local);float dist=d2(from,r.pos);
    u64 key=act_car255(&r);int kind=craft_kind253(key);
    u32 road=road_class257(key);
    float clearance=kind?craft_clearance253(kind):road_clearance257(road);
    if(!sane(from)||zero_position(from)||dist<sq(clearance)||dist>9025.f)return;
    GroupCar255*g=group_get255(i+1,key,r.model);
    if(!g||g->failed||g->attempts>=3||now<g->retry||group_conflict255(g,r.pos))return;
    int rider=nz(g->e),seated;
    if(rider){
        if(!g->visible||nz(g->rider)||!exists_native(PUTSEAT)||
           !group_owned255(g,local,&seated)||seated)return;
    }else{
        if(!model_runtime_strict(key)){g->retry=now+4000;g->attempts++;return;}
        if(road){
            u32 seats=model_seats(key);
            if(!seats||seats>seat_limit257(key)||(seats>8&&!exists_native(MAX_PASSENGERS))||
               !exists_native(PUTSEAT)){g->retry=now+4000;g->attempts++;return;}
        }
        if(!group_clear255(r.pos,(Ent){0},kind,road)){g->retry=now+750;av251[i].state=8;return;}
    }
    Ent e={0,0};u64 wanted=rider?r.model:key;
    MapVec24 pos={r.pos.x,r.pos.y,r.pos.z,0};
    /* Keep this cache cell reserved if membership changes during the yield. */
    g->failed=1;act_busy251=1;
    int ok=(rider?act_create251:act_create_car255)(wanted,pos,r.yaw,&e);
    act_busy251=0;now=GetTickCount64();act_spawn_at251=now+600;
    local=me();
    if(!ok||group_reserved255(e)||!act_owned251(e,local,wanted,0)){
        act_refused251++;g->retry=now+4500;g->attempts++;
        if(!ok&&!nz(e))g->failed=0;
        return;
    }
    if(rider){
        if(!act_unseated251(e))return;
        g->rider=e;
    }else{
        if(!query(ISVEH,e))return;
        g->e=e;
        if(!group_owned255(g,local,&seated)){
            g->e=(Ent){0,0};act_refused251++;return;
        }
    }
    flag(VIS,e,0);flag(FREEZE,e,1);act_nocollision251(e);
    g->attempts=g->failed=0;g->retry=0;act_made251++;
}
#endif

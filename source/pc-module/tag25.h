#ifndef VICELAN_TAG25
#define VICELAN_TAG25
/* ViceHook read-only camera getters and overlay. Fixed build 1794606036 native IDs.
   No external header, camera setters or pointer output parameters. Primary tag from local entity. Group labels use fresh, authenticated position
   estimates for display only. No input to movement, camera or entity setters. */
static void (*tag_init25)(uint64_t);
static void (*tag_push25)(uint64_t);
static uint64_t *(*tag_call25)(void);
static int (*tag_exists25)(uint64_t);
static HANDLE (*foreground25)(void);
static uint32_t (*window_pid25)(HANDLE,uint32_t*);
static int (*client_rect25)(HANDLE,int32_t*);
static int camera_ready251;
static uint64_t tag_sample_at251;
static void tag_import25(HANDLE dll){
    camera_ready251=0;tag_sample_at251=0;
    tag_init25=GetProcAddress(dll,"nativeInit");
    tag_push25=GetProcAddress(dll,"nativePush64");
    tag_call25=GetProcAddress(dll,"nativeCall");
    tag_exists25=GetProcAddress(dll,"nativeExists");
    HANDLE win=GetModuleHandleA("user32.dll");
    if(win){
        foreground25=GetProcAddress(win,"GetForegroundWindow");
        window_pid25=GetProcAddress(win,"GetWindowThreadProcessId");
        client_rect25=GetProcAddress(win,"GetClientRect");
    }
}
/* Kerosene camera notes and ScriptHook VI NativeDB 1794606036,
   GET_FINAL_RENDERED_CAM_COORD, ROT(order 2), FOV. Angles differ
   between wrappers. Calibrate in third person against the local ped. */
#define CAM_POS25 0x13D4BE90ACAD1FDAULL
#define CAM_ROT25 0x7A22D9359FD97A42ULL
#define CAM_FOV25 0xE1AF7095FB508868ULL
#define PLAYER25 0x6471F11FF69D8A77ULL
#define ENTITY_POS25 0x6C660BB25792A0F9ULL
static int unit_votes25;
static uint64_t calibration252;
static float as_float25(uint32_t bits){
    union{uint32_t bits;float value;} f={bits};return f.value;
}
static float sin25(float x){
    const float pi=3.14159265359f;
    if(x>pi)x-=2*pi;else if(x< -pi)x+=2*pi;
    if(x>pi*.5f)x=pi-x;else if(x< -pi*.5f)x=-pi-x;
    float t=x*x;
    return x*(1.f-t*(.1666666667f-t*(.0083333333f-t*(.0001984127f-t*.00000275573f))));
}
static float cos25(float x){return sin25(x+1.570796327f);}
static void camera_units25(const float *cam,const float *r){
    const float rad=.01745329252f;
    if(unit_votes25>=12||unit_votes25<=-12)return;
    for(int i=0;i<3;i++){
        if(!(r[i]>=-361&&r[i]<=361&&cam[i]>-12000&&cam[i]<12000))return;
        if(r[i]>6.3f||r[i]<-6.3f){unit_votes25=12;return;}
    }
    if(!tag_exists25(PLAYER25)||!tag_exists25(ENTITY_POS25))return;
    tag_init25(PLAYER25);uint64_t *a=tag_call25();if(!a||!(a[0]|a[1]))return;
    uint64_t lo=a[0],hi=a[1];tag_init25(ENTITY_POS25);tag_push25(lo);tag_push25(hi);tag_push25(0);
    uint64_t *b=tag_call25();if(!b)return;
    float dx=as_float25((uint32_t)b[0])-cam[0],dy=as_float25((uint32_t)(b[0]>>32))-cam[1];
    float d=dx*dx+dy*dy;
    if(!(d>1.f&&d<256.f))return;
    float deg=dy*cos25(r[2]*rad)-dx*sin25(r[2]*rad),radians=dy*cos25(r[2])-dx*sin25(r[2]);
    float delta=deg-radians;
    if(delta*delta>.05f*d){
        if(deg>radians&&deg>0&&deg*deg>.60f*d)unit_votes25++;
        if(deg<radians&&radians>0&&radians*radians>.60f*d)unit_votes25--;
    }
}
static int project25(const float *p,const float *cam,const float *rot,float fov,float aspect,float *x,float*y){
    const float rad=.01745329252f;
    for(int i=0;i<3;i++){
        if(!(cam[i]>-12000.f&&cam[i]<12000.f&&p[i]>-10100.f&&p[i]<10100.f&&
            rot[i]>-361.f&&rot[i]<361.f))return 0;
    }
    if(!(aspect>.5f&&aspect<5.f&&fov>.15f&&fov<=155.f))return 0;
    float pitch=rot[0],roll=rot[1],yaw=rot[2];
    if(unit_votes25>0||pitch>6.3f||pitch< -6.3f||yaw>6.3f||yaw< -6.3f){pitch*=rad;roll*=rad;yaw*=rad;}
    if(fov>3.142f)fov*=rad;
    if(!(pitch>=-1.6f&&pitch<=1.6f&&roll>=-3.15f&&roll<=3.15f&&yaw>=-6.3f&&yaw<=6.3f&&fov<3.12f))return 0;
    float dx=p[0]-cam[0],dy=p[1]-cam[1],dz=p[2]-cam[2];
    float right=dx*cos25(yaw)+dy*sin25(yaw),front=dy*cos25(yaw)-dx*sin25(yaw);
    float depth=front*cos25(pitch)+dz*sin25(pitch),up=dz*cos25(pitch)-front*sin25(pitch);
    if(!(depth>.55f))return 0;
    float scale=.5f*cos25(.5f*fov)/(depth*sin25(.5f*fov));
    *x=.5f+(right*cos25(roll)-up*sin25(roll))*scale/aspect;
    *y=.5f-(up*cos25(roll)+right*sin25(roll))*scale;
    return *x>.09f&&*x<.91f&&*y>.045f&&*y<.94f;
}
typedef struct {float cam[3],rot[3],fov,aspect;} Camera251;
static int sample_camera251(Camera251* frame,uint64_t now){
    float *cam=frame->cam,*rot=frame->rot;
    frame->aspect=16.f/9.f;
    if(foreground25&&window_pid25&&client_rect25){
        int32_t rc[4];uint32_t pid=0;HANDLE win=foreground25();
        if(!win||!window_pid25(win,&pid)||pid!=GetCurrentProcessId())return 3;
        if(client_rect25(win,rc)&&rc[2]>0&&rc[3]>0)frame->aspect=(float)rc[2]/rc[3];
    }
    const uint64_t ids[3]={CAM_POS25,CAM_ROT25,CAM_FOV25};
    if(!camera_ready251){
        for(int i=0;i<3;i++)if(!tag_exists25(ids[i]))return 2;
        camera_ready251=1;
    }
    hud_flags252|=CAMERA_READ252;
    for(int i=0;i<3;i++){
        tag_init25(ids[i]);if(i==1)tag_push25(2);
        uint64_t *v=tag_call25();if(!v)return 2;
        if(i==2){frame->fov=as_float25((uint32_t)v[0]);break;}
        float *dest=i?rot:cam;
        dest[0]=as_float25((uint32_t)v[0]);dest[1]=as_float25((uint32_t)(v[0]>>32));dest[2]=as_float25((uint32_t)v[1]);
    }
    /* Avoid per-sample local-player reads for an ambiguous camera
       orientation while the optional labels are on. */
    if(!calibration252||now<calibration252||now-calibration252>=120){
        camera_units25(cam,rot);calibration252=now;
    }
    return 1;
}
static void group_toggle251(void*u,int32_t on){(void)u;group_enabled251=!!on;tag_sample_at251=0;}
static void slot_name251(char*name,uint32_t slot){
    if(slot&1){
        copy(name,6,"PS5-A");name[4]=(char)('A'+slot/2);
    }else{
        copy(name,6,"PC1");name[2]=(char)('1'+slot/2);
    }
}
static int group_header251(Group251* g){
    if(!block||(block->state!=4&&block->state!=8))return 0;
    volatile const Group251 *m=&block->group;
    uint32_t a=__atomic_load_n(&m->seq,__ATOMIC_ACQUIRE);
    if(!a||(a&1))return 0;
    g->seq=a;g->joined=m->joined;g->own=m->own;g->active=m->active;
    __atomic_thread_fence(__ATOMIC_ACQUIRE);
    if(m->seq!=a||!g->joined||g->joined>65535||g->own>15||
       !(g->joined&(1u<<g->own))||(g->active&~g->joined))return 0;
    uint32_t mask=g->joined;
    for(int i=0;mask&&i<8;i++)mask&=mask-1;
    return !mask;
}
static void group_slots251(void*u,char*out,uint32_t cap){
    Group251 g;
    uint32_t side=(uint32_t)(uintptr_t)u;
    if(!group_header251(&g)){copy(out,cap,"--");return;}
    char slots[80]="",name[6];
    for(uint32_t slot=side;slot<16;slot+=2){
        if(!(g.joined&(1u<<slot)))continue;
        if(slots[0])cat(slots,sizeof(slots),", ");
        slot_name251(name,slot);cat(slots,sizeof(slots),name);
        if(slot==g.own)cat(slots,sizeof(slots)," (you)");
    }
    copy(out,cap,slots[0]?slots:"--");
}
static int valid_group_position251(const float*p){
    for(int i=0;i<3;i++)if(!(p[i]>=-10000.f&&p[i]<=10000.f))return 0;
    return 1;
}
static uint32_t group_status255(Group251*g,uint64_t now){
    if(!group_header251(g)||!g->active)return 0;
    volatile const Group251*m=&block->group;
    for(int i=0;i<3;i++)g->origin[i]=m->origin[i];
    if(!valid_group_position251(g->origin))return 0;
    /* The paired player already has a verified local replica and name tag.
       Other slots have independent view states. Never report a duplicate local pair. */
    uint32_t pending=g->active&~(3u<<(g->own&14)),n=0;
    for(int i=0;pending&&i<7;i++){
        volatile const GroupPoint251*src=&m->points[i];
        uint32_t slot=src->slot,flags=src->flags;
        uint64_t t=src->stamp;
        if(slot>15||!(pending&(1u<<slot))||flags>1||!t||now<t||now-t>850)continue;
        GroupPoint251 *dest=&g->points[n];
        for(int j=0;j<3;j++)dest->pos[j]=src->pos[j];
        if(!valid_group_position251(dest->pos))continue;
        dest->slot=slot;dest->flags=flags;dest->view255=src->view255;pending&=~(1u<<slot);n++;
    }
    __atomic_thread_fence(__ATOMIC_ACQUIRE);
    return m->seq==g->seq?n:0;
}
static uint32_t group_read251(Group251*g,uint64_t now){
    return group_enabled251?group_status255(g,now):0;
}
/* Read only when the Session page requests it. No camera access or actor
   creation. Use fresh receiver status even if overhead labels are off. */
static void extra_info255(void*u,char*out,uint32_t cap){
    (void)u;
    Group251 g;
    uint32_t total=group_status255(&g,GetTickCount64()),riders=0,cars=0,foot=0;
    if(!total){copy(out,cap,"--");return;}
    for(uint32_t i=0;i<total;i++){
        uint32_t code=g.points[i].view255;
        if(code==6)riders++;
        else if(code==7)cars++;
        else if(code==2)foot++;
    }
    char info[80]="",digit[12];
    decimal(digit,foot);cat(info,sizeof(info),digit);cat(info,sizeof(info)," foot | ");
    decimal(digit,riders);cat(info,sizeof(info),digit);cat(info,sizeof(info)," driving | ");
    decimal(digit,cars);cat(info,sizeof(info),digit);cat(info,sizeof(info)," vehicle | ");
    decimal(digit,total-foot-riders-cars);cat(info,sizeof(info),digit);cat(info,sizeof(info)," tracking");
    copy(out,cap,info);
}
static uint32_t distance251(const float*origin,const float*p){
    float d=0;
    for(int i=0;i<3;i++){float v=origin[i]-p[i];d+=v*v;}
    /* Bounded integer bisection. No CRT sqrt import. */
    uint32_t lo=0,hi=35000;
    while(lo<hi){
        uint32_t mid=(lo+hi)/2;
        if((mid+.5f)*(mid+.5f)<=d)lo=mid+1;else hi=mid;
    }
    return lo;
}
static int primary_location251(uint64_t now,float*p){
    if(!tag_enabled25)return 4;
    uint32_t seq=__atomic_load_n(&block->pose25,__ATOMIC_ACQUIRE);
    if(!seq||(seq&1))return 5;
    uint32_t veh=block->visible25;uint64_t t=block->at25;
    for(int i=0;i<3;i++)p[i]=block->pos25[i];
    __atomic_thread_fence(__ATOMIC_ACQUIRE);
    if(veh<1||veh>2||now<t||now-t>240||seq!=block->pose25)return 5;
    p[2]+=veh==2?1.52f:2.08f;
    return 1;
}
static void draw_tag251(const char*tag,float x,float y,uint32_t accent){
    unsigned n=0;while(tag[n])n++;
    float w=.035f+.0068f*n;
    draw_rect(x-w/2,y-.029f,w,.026f,0x0C1626DB);
    draw_rect(x-.009f,y-.004f,.018f,.0025f,accent);
    draw_text(tag,x,y-.027f,.016f,0xF5FBFFFF,1);
}
static int tag_draw25(uint64_t now){
    if(!tag_enabled25&&!group_enabled251)return 4;
    if(!draw_text||!draw_rect||!tag_init25||!tag_call25||!tag_push25||!tag_exists25)return 2;
    float p[3];
    int primary=primary_location251(now,p);
    Group251 group;
    uint32_t n=0;
    /* In a group a local PC may be unpaired. The old primary location
       can outlive a departing console, so require current membership.
       A zero group sequence is the original private two-player mode. */
    uint32_t gs=__atomic_load_n(&block->group.seq,__ATOMIC_ACQUIRE);
    if(gs){
        if(!group_header251(&group)||group.seq!=gs)return 5;
        if(primary==1&&!(group.joined&(1u<<(group.own^1u))))primary=5;
        n=group_read251(&group,now);
        __atomic_thread_fence(__ATOMIC_ACQUIRE);
        if(gs!=block->group.seq)return 5;
    }
    if(primary!=1&&!n)return primary;
    /* One camera batch shared by all labels. Position and freshness checks
       are repeated even on frames that can reuse the previous camera. */
    static Camera251 frame;
    static int result;
    if(!tag_sample_at251||now<tag_sample_at251||now-tag_sample_at251>=30){
        result=sample_camera251(&frame,now);
        tag_sample_at251=now;
    }
    if(result!=1)return primary==1?result:primary;
    float used_x[7],used_y[7],x,y;
    unsigned drawn=0;
    if(primary==1){
        if(project25(p,frame.cam,frame.rot,frame.fov,frame.aspect,&x,&y)){
            char tag[26];remote_name253(tag,sizeof(tag));
            hud_flags252|=PRIMARY_DRAW252;draw_tag251(tag,x,y,0x7CE6DFFF);
            used_x[drawn]=x;used_y[drawn++]=y;
        }else primary=3;
    }
    for(uint32_t i=0;i<n&&drawn<7;i++){
        GroupPoint251*t=&group.points[i];
        float label_pos[3]={t->pos[0],t->pos[1],t->pos[2]+(t->flags?1.52f:2.08f)};
        if(!project25(label_pos,frame.cam,frame.rot,frame.fov,frame.aspect,&x,&y))continue;
        /* Stagger nearby occupants instead of printing over the driver. */
        for(unsigned pass=0;pass<drawn;pass++){
            int clash=0;
            for(unsigned j=0;j<drawn;j++){
                float dx=x-used_x[j],dy=y-used_y[j];
                if(dx>-.14f&&dx<.14f&&dy>-.031f&&dy<.031f){clash=1;break;}
            }
            if(!clash)break;
            y+=used_y[0]>.5f?-.033f:.033f;
        }
        if(y<.046f||y>.94f)continue;
        char label[24],meters[12];slot_name251(label,t->slot);
        decimal(meters,distance251(group.origin,t->pos));
        cat(label,sizeof(label),"  ");cat(label,sizeof(label),meters);cat(label,sizeof(label)," m");
        if(t->view255==9)cat(label,sizeof(label)," [model]");
        else if(t->view255==8)cat(label,sizeof(label)," [busy]");
        else if(t->view255==10)cat(label,sizeof(label)," [seat]");
        hud_flags252|=GROUP_DRAW252;draw_tag251(label,x,y,(t->slot&1)?0x72BBFFFF:0xF6AFDFFF);
        used_x[drawn]=x;used_y[drawn++]=y;
    }
    return primary;
}
static void tag_toggle25(void*u,int32_t on){(void)u;tag_enabled25=!!on;tag_sample_at251=0;}
static void tag_label25(void*u,char*out,uint32_t cap){
    (void)u;uint32_t v=block?block->tag_status25:0;
    copy(out,cap,!tag_enabled25?"Off":v==1?"On screen":v==2?"Camera unavailable":v==3?"Outside view":v==5?"Waiting for visible player":"Waiting");
}
#endif

#ifndef VICELAN_PS5CARS
#define VICELAN_PS5CARS
/* PS5 traffic: history, playback clock and the direct channel to the game. */
#include "ps5cars_models.h"
typedef struct {long long us;double pos[3];float q[4],vel[3];} Pose;
typedef struct {U id,key;double pos[3];float q[4],vel[3];B state;U64 at,live;Pose past[8];int count;} Traffic;
unsigned long long vl_micros(void);
/* PS5 clock (microseconds) of the least delayed list, on this PC's clock. */
static long long play_offset;static int play_ready;
/* Aim slightly ahead: the game module smooths corrections by itself. */
#define PLAY_LEAD 110000
static Traffic traffic_row[256];
static U64 cars_report;
static int car_kind(U key){ /* 0 no, 1 car, 2 bike, 3 large */
 int a=0,b=sizeof(ps5_models)/sizeof(ps5_models[0]);
 while(a<b){int i=(a+b)/2;if(ps5_models[i].key==key)return ps5_models[i].kind;if(ps5_models[i].key<key)a=i+1;else b=i;}
 return 0;
}
static double car_abs(double v){return v<0?-v:v;}
static double car_dist2(const double*a,const double*b){double r=0;for(int i=0;i<3;i++)r+=(a[i]-b[i])*(a[i]-b[i]);return r;}
static float car_atan2(double y,double x){
 double ax=car_abs(x),ay=car_abs(y),hi=ax>ay?ax:ay,lo=ax>ay?ay:ax;
 if(hi<1e-9)return 0;
 double t=lo/hi,s=t*t,r=((((-0.0464964749*s+0.15931422)*s-0.327622764)*s)*t+t);
 if(ay>ax)r=1.57079632679-r;
 if(x<0)r=3.14159265359-r;
 return (float)(y<0?-r:r);
}
static void walker_store(const B*row);
static void look_forget258(U id);
static void traffic_store(const Client*c,U64 clock,const B*row){
 if(c->cid!=ambient_cid||row[2]>1)return;
 if(row[2]){walker_store(row);return;}
 Traffic t={0};Pose p={0};t.id=rh(row);t.key=rd(row+3);t.state=row[59];t.at=now;
 for(int i=0;i<3;i++){p.pos[i]=dbl(row+7+8*i);p.vel[i]=fl(row+47+4*i);if(!bound(p.pos[i],9900)||!bound(p.vel[i],150))return;}
 double norm=0,flat;for(int i=0;i<4;i++){p.q[i]=fl(row+31+4*i);norm+=(double)p.q[i]*p.q[i];}
 flat=(double)p.q[2]*p.q[2]+(double)p.q[3]*p.q[3];
 if(!(norm>.991&&norm<1.009)){
  /* Stopped rows reuse the first two fields. The heading is still valid. */
  if(!(flat>.97&&flat<1.03))return;
  p.q[0]=p.q[1]=0;
 }
 long long lag=(long long)vl_micros()-(long long)clock;
 if(!play_ready||lag<play_offset||lag>play_offset+2000000){play_offset=lag;play_ready=1;}
 else play_offset+=(lag-play_offset)/20000;
 p.us=(long long)clock;
 Traffic*spot=0;
 for(int i=0;i<256;i++){
  Traffic*x=traffic_row+i;
  if(x->at&&x->id==t.id){spot=x;break;}
  if(!spot||x->at<spot->at)spot=x;
 }
 if(!spot->at||spot->id!=t.id||spot->key!=t.key)look_forget258(t.id);
 if(spot->at&&spot->id==t.id&&spot->key==t.key&&spot->count&&now-spot->at<1500){
  Pose*last=spot->past+spot->count-1;
  if(p.us<=last->us)return;
  if(car_dist2(last->pos,p.pos)<900){
   t.live=spot->live;t.count=spot->count;copy(t.past,spot->past,sizeof(t.past));
  }
 }
 if(t.count==8){for(int i=0;i<7;i++)t.past[i]=t.past[i+1];t.count=7;}
 t.past[t.count++]=p;
 copy(t.pos,p.pos,sizeof(p.pos));copy(t.q,p.q,sizeof(p.q));copy(t.vel,p.vel,sizeof(p.vel));
 if(t.state!=64)t.live=now;
 *spot=t;
}
/* Position on the console clock, not on arrival time, so uneven delivery is
 * not visible. */
static Pose traffic_pose(const Traffic*t){
 long long at=(long long)vl_micros()-play_offset+PLAY_LEAD;
 int n=t->count,i=0;Pose r=t->past[0];
 if(at<=r.us)return r;
 while(i<n&&t->past[i].us<=at)i++;
 if(i==n){
  r=t->past[n-1];double ahead=(at-r.us)*1e-6;if(ahead>.35)ahead=.35;
  for(int j=0;j<3;j++)r.pos[j]+=ahead*r.vel[j];
  return r;
 }
 const Pose*a=t->past+i-1,*b=t->past+i;double k=(double)(at-a->us)/(double)(b->us-a->us),dot=0,norm=0;
 for(int j=0;j<4;j++)dot+=(double)a->q[j]*b->q[j];
 for(int j=0;j<3;j++){r.pos[j]=a->pos[j]+k*(b->pos[j]-a->pos[j]);r.vel[j]=(float)(a->vel[j]+k*(b->vel[j]-a->vel[j]));}
 for(int j=0;j<4;j++){r.q[j]=(float)((1-k)*a->q[j]+k*(dot<0?-b->q[j]:b->q[j]));norm+=(double)r.q[j]*r.q[j];}
 if(!(norm>.25))return *b;
 double inv=1;for(int j=0;j<12;j++)inv=inv*(1.5-.5*norm*inv*inv);
 for(int j=0;j<4;j++)r.q[j]=(float)(r.q[j]*inv);
 r.us=at;return r;
}
/* A player's own vehicle is drawn by the normal route. Do not copy it. */
static int car_player(const Traffic*t){
 EACH(p)if(p->joined&&p->radar_size251>=129&&(p->radar251[0]&1)&&now-p->radar_at251<1500){
  double q[3];for(int i=0;i<3;i++)q[i]=dbl(p->radar251+59+8*i);
  /* Parked cars of the same model next to the player are not the player's. */
  double v=car_abs(t->vel[0])+car_abs(t->vel[1]),near=v>.5?20:4;
  if(rd(p->radar251+53)==t->key&&car_dist2(q,t->pos)<near*near)return 1;
 }
 return 0;
}
/* --- direct channel to the game module on this PC ---------------------------
 * Up to T258_N cars around the local player, with their real driver model and
 * vehicle parts. Shared memory only: nothing is sent to other machines. */
/* The console sends at most 128 rows in a list: room for every one. */
#define T258_N 128
#define T258_PARTS 192
#define T258_WALK 32
typedef struct {U id,moving;U64 key,driver;float pos[3],rot[3],vel[3],turn;U nparts,look;} TRow258;
typedef struct {U on,key;int seat;float along,pos[3];U weapon;} Rider258;
typedef struct {U64 at;U weapon,held,want,state;} Back258;

typedef struct {U id,pad;U64 key;float pos[3],yaw,vel[3];U end;} Walk258;
typedef struct {U seq,count;U64 sent;Rider258 rider;TRow258 row[T258_N];Walk258 walk[T258_WALK];U parts[T258_N][T258_PARTS];} TMap258;
_Static_assert(sizeof(TRow258)==72&&sizeof(TMap258)==48+72*T258_N+48*T258_WALK+T258_N*T258_PARTS*4,"traffic page ABI");
void*vl_shared(unsigned size);
typedef struct {U id,key;U64 at;double pos[3];float yaw,vel[3];long long us;} Walker;
typedef struct {U id,n,gen;U64 at;U part[T258_PARTS];} Look258;
typedef struct {U id,key;U64 driver,driver_at;} Slot258;
static Walker walker[256];
static Look258 look258[512];
static Slot258 slot258[T258_N];
static TMap258*page258;
void*vl_back(unsigned size);
static volatile Back258*back258;
static int page_tried258;
static U look_rev258;
static U64 publish258,think258;
static U64 car_key64(U key){
 int a=0,b=sizeof(ps5_models)/sizeof(ps5_models[0]);
 while(a<b){int i=(a+b)/2;if(ps5_models[i].key==key)return ((U64)ps5_models[i].high<<32)|key;if(ps5_models[i].key<key)a=i+1;else b=i;}
 return 0;
}
static U64 ped_key64(U key){
 int a=0,b=sizeof(ps5_peds)/sizeof(ps5_peds[0]);
 while(a<b){int i=(a+b)/2;if((U)ps5_peds[i]==key)return ps5_peds[i];if((U)ps5_peds[i]<key)a=i+1;else b=i;}
 return 0;
}
static void walker_store(const B*row){
 Walker w={0};w.id=rh(row);w.key=rd(row+3);w.at=now;
 for(int i=0;i<3;i++){w.pos[i]=dbl(row+7+8*i);if(!bound(w.pos[i],9900))return;w.vel[i]=fl(row+47+4*i);if(!bound(w.vel[i],150))return;}
 float q[4];double norm=0;for(int i=0;i<4;i++){q[i]=fl(row+31+4*i);norm+=(double)q[i]*q[i];}
 if(!(norm>.991&&norm<1.009)){
  double flat=(double)q[2]*q[2]+(double)q[3]*q[3];
  if(!(flat>.97&&flat<1.03))return;
  q[0]=q[1]=0;
 }
 w.yaw=car_atan2(2*(q[3]*q[2]-q[0]*q[1]),1-2*(q[0]*q[0]+q[2]*q[2]));w.us=(long long)vl_micros();
 /* Somebody who walks looks where they go. */
 if((double)w.vel[0]*w.vel[0]+(double)w.vel[1]*w.vel[1]>.36)w.yaw=car_atan2(-w.vel[0],w.vel[1]);
 Walker*spot=0;
 for(int i=0;i<256;i++){Walker*x=walker+i;if(x->at&&x->id==w.id){spot=x;break;}if(!spot||x->at<spot->at)spot=x;}
 *spot=w;
}
/* Event 19: 13 00, id u16, count u8, then the complete list of part hashes. */
static void look_event258(const B*e,int n){
 if(n<5||e[0]!=19||e[1]||n!=5+4*e[4]||e[4]>T258_PARTS||!e[4])return;
 U id=rh(e+2);Look258*spot=0;
 for(int i=0;i<512;i++){Look258*x=look258+i;if(x->at&&x->id==id){spot=x;break;}if(!spot||x->at<spot->at)spot=x;}
 int same=spot->at&&spot->id==id&&spot->n==e[4];
 for(int i=0;same&&i<e[4];i++)if(spot->part[i]!=rd(e+5+4*i))same=0;
 spot->at=now;if(same)return;
 spot->id=id;spot->n=e[4];spot->gen=++look_rev258;
 for(int i=0;i<e[4];i++)spot->part[i]=rd(e+5+4*i);
}
/* The console player as a passenger, read from its own packet. The regular
 * check drops the whole state when the seat number looks wrong. */
static Rider258 rider258;static U64 rider_at258;
static Rider258 rider_now(void){Rider258 r={0};return rider_at258&&now-rider_at258<1000?rider258:r;}
static void rider_store258(const B*b,int n){
 if(n<21||b[6]!=5||b[7]>1)return;
 int at=20;
 if(b[7]){
  at=21;
  for(int i=0;i<b[20];i++){if(at+4>n)return;at+=4+rh(b+at+2);if(at>n)return;}
 }
 at+=8;if(n-at<53)return;
 b+=at;n-=at;rider_at258=now;zero(&rider258,sizeof(rider258));
 rider258.weapon=rd(b+49);
 if(!(b[0]&1)||n<129||b[58]>4)return;
 double me[3],car[3];float q[4];
 for(int i=0;i<3;i++){me[i]=dbl(b+2+8*i);car[i]=dbl(b+59+8*i);if(!bound(me[i],9900)||!bound(car[i],9900))return;}
 for(int i=0;i<4;i++){q[i]=fl(b+83+4*i);if(!bound(q[i],1.01))return;}
 if(car_dist2(me,car)>36)return;
 double fx=2*(q[0]*q[1]-q[3]*q[2]),fy=1-2*(q[0]*q[0]+q[2]*q[2]);
 rider258.along=(float)((me[0]-car[0])*fx+(me[1]-car[1])*fy);
 rider258.key=rd(b+53);rider258.seat=b[58]-1;for(int i=0;i<3;i++)rider258.pos[i]=(float)car[i];
 rider258.on=b[58]?1:2;
}
static void look_events258(const Client*c,const B*b,int n){
 if(c->cid!=ambient_cid)return;
 rider_store258(b,n);
 if(n<21||b[7]!=1)return;
 int at=21;
 for(int i=0;i<b[20];i++){
  if(at+4>n)return;
  int z=rh(b+at+2);if(at+4+z>n)return;
  look_event258(b+at+4,z);at+=4+z;
 }
}
/* The list of parts comes just before or after the car. Older ones belong to
 * a previous car with the same number. */
static void look_forget258(U id){
 for(int i=0;i<512;i++)if(look258[i].at&&look258[i].id==id&&now-look258[i].at>3000)look258[i].at=0;
}
static Look258* look_find258(U id){
 for(int i=0;i<512;i++)if(look258[i].at&&look258[i].id==id)return look258+i;
 return 0;
}
static Traffic* row258(const Slot258*s){
 for(int i=0;i<256;i++){Traffic*t=traffic_row+i;if(t->at&&t->id==s->id&&t->key==s->key&&now-t->at<3000)return t;}
 return 0;
}
static int moving258(const Traffic*t){return t->live&&now-t->live<60000;}
static void drivers258(Slot258*s,const Traffic*t){
 double best=1.7;Walker*w=0;
 for(int i=0;i<256;i++){
  Walker*x=walker+i;if(!x->at||now-x->at>900)continue;
  double q=car_dist2(x->pos,t->pos);if(q<best&&ped_key64(x->key)){best=q;w=x;}
 }
 if(w){s->driver=ped_key64(w->key);s->driver_at=now;}
 else if(!moving258(t)&&now-s->driver_at>2500)s->driver=0;
 /* A car in motion always has somebody at the wheel. */
 else if(moving258(t)&&!s->driver&&now-s->driver_at>600)s->driver=0xBF7AE364541B5534ULL;
}
/* --- people on foot --- */
static struct {U id,key;} foot258[T258_WALK];
static int foot_ok(const Walker*w){
 if(!w->at||now-w->at>1500||!ped_key64(w->key))return 0;
 /* Never a second copy of the two main characters. */
 if(w->key==0x3F959856U||w->key==0x1545B75DU)return 0;
 double v=(double)w->vel[0]*w->vel[0]+(double)w->vel[1]*w->vel[1];if(v>64)return 0;
 for(int i=0;i<256;i++){Traffic*t=traffic_row+i;if(t->at&&now-t->at<1500&&car_dist2(t->pos,w->pos)<2.6)return 0;}
 return 1;
}
static Walker* foot_find(U id,U key){for(int i=0;i<256;i++)if(walker[i].at&&walker[i].id==id&&walker[i].key==key)return walker+i;return 0;}
static void foot_think(const double*me){
 for(int i=0;i<T258_WALK;i++)if(foot258[i].key){
  Walker*w=foot_find(foot258[i].id,foot258[i].key);
  if(!w||!foot_ok(w)||car_dist2(me,w->pos)>150*150)foot258[i].id=foot258[i].key=0;
 }
 for(int turn=0;turn<6;turn++){
  int vacant=-1;for(int i=0;i<T258_WALK;i++)if(!foot258[i].key){vacant=i;break;}
  if(vacant<0)return;
  Walker*best=0;double bestd=135*135;
  for(int i=0;i<256;i++){
   Walker*w=walker+i;double q=w->at?car_dist2(me,w->pos):1e12;if(q>=bestd)continue;
   int used=0;for(int j=0;j<T258_WALK;j++)if(foot258[j].key==w->key&&foot258[j].id==w->id)used=1;
   if(!used&&foot_ok(w)){best=w;bestd=q;}
  }
  if(!best)return;
  foot258[vacant].id=best->id;foot258[vacant].key=best->key;
 }
}
static int foot_write(TMap258*m){
 int n=0;long long us=(long long)vl_micros();
 for(int i=0;i<T258_WALK;i++){
  Walk258 r={0};Walker*w=foot258[i].key?foot_find(foot258[i].id,foot258[i].key):0;
  if(w){
   double age=(us-w->us)*1e-6+.05;if(age>.5)age=.5;
   r.id=w->id+1;r.key=ped_key64(w->key);r.yaw=w->yaw;n++;
   for(int j=0;j<3;j++){r.vel[j]=w->vel[j];r.pos[j]=(float)(w->pos[j]+age*w->vel[j]);}
  }
  m->walk[i]=r;
 }
 return n;
}
/* Weapon in the hand of the PC player, as its own game reports it. */
static U pc_weapon258(void){
 if(!back258)return 0x5595784FU;
 U64 at=back258->at,us=vl_micros();U w=back258->weapon;
 return at&&us<at+1000000&&w?w:0x5595784FU;
}
static void weapon_report258(void){
 static U shown,shown_state;if(!back258)return;
 U want=back258->want,state=back258->state;
 if(!state||(want==shown&&state==shown_state))return;
 shown=want;shown_state=state;if(want==0x5595784FU)return;
 char text[110];
 sprintf(text,state==1?"The PC shows weapon %08X of the PS5 player.":"The PC could not equip weapon %08X (it has %08X).",want,back258->held);
 notice258("WEAPON",text);
}
static void cars_tick(void){
 if(!ambient_host()||now<publish258)return;
 Client*c=0;EACH(x)if(x->joined&&x->pc&&x->radar_size251>=53&&now-x->radar_at251<3000){c=x;break;}
 if(!c)return;
 if(!page_tried258){
  page_tried258=1;page258=vl_shared(sizeof(TMap258));back258=vl_back(sizeof(Back258));
  if(!page258)notice258("ERROR","Cannot open the channel to the game. There will be no cars.");
 }
 if(!page258)return;
 publish258=now+15;
 double me[3],nearest=1e12;for(int i=0;i<3;i++)me[i]=dbl(c->radar251+2+8*i);
 for(int i=0;i<T258_N;i++)if(slot258[i].id||slot258[i].key){
  Traffic*t=row258(slot258+i);double q=t?car_dist2(me,t->pos):0;
  if(!t||q>420*420||car_player(t))zero(slot258+i,sizeof(Slot258));
 }
 if(now>=think258){
  think258=now+100;foot_think(me);
  for(int turn=0;turn<16;turn++){
   Slot258*vacant=0,*worst=0;double worstd=-1;
   for(int i=0;i<T258_N;i++){
    Slot258*s=slot258+i;
    if(!s->key){if(!vacant)vacant=s;continue;}
    Traffic*t=row258(s);double q=car_dist2(me,t->pos);if(moving258(t))q*=.25;
    if(q>worstd){worstd=q;worst=s;}
   }
   Traffic*best=0;double bestd=1e12;
   for(int i=0;i<256;i++){
    Traffic*t=traffic_row+i;if(!t->at||now-t->at>900||!car_kind(t->key))continue;
    double q=car_dist2(me,t->pos);if(q<nearest)nearest=q;
    if(q>400*400||car_player(t))continue;
    int used=0;for(int j=0;j<T258_N;j++)if(slot258[j].key==t->key&&slot258[j].id==t->id)used=1;
    if(used)continue;
    if(moving258(t))q*=.25;
    if(q<bestd){bestd=q;best=t;}
   }
   if(!best)break;
   if(!vacant){if(!worst||bestd*2>worstd)break;vacant=worst;}
   zero(vacant,sizeof(*vacant));vacant->id=best->id;vacant->key=best->key;vacant->driver_at=now;
  }
  for(int i=0;i<T258_N;i++)if(slot258[i].key){Traffic*t=row258(slot258+i);if(t)drivers258(slot258+i,t);}
 }
 TMap258*m=page258;int total=0,driving=0;
 U seq=m->seq|1;__atomic_store_n(&m->seq,seq,__ATOMIC_SEQ_CST);
 m->sent=vl_micros();m->rider=rider_now();
 for(int i=0;i<T258_N;i++){
  Slot258*s=slot258+i;TRow258 r={0};Traffic*t=s->key?row258(s):0;
  if(t){
   Pose p=traffic_pose(t);double x=p.q[0],y=p.q[1],z=p.q[2],w=p.q[3];
   r.id=t->id+1;r.key=car_key64(t->key);r.moving=moving258(t);r.driver=s->driver;
   for(int j=0;j<3;j++){r.pos[j]=(float)p.pos[j];r.vel[j]=p.vel[j];}
   double pitch=2*(w*x+y*z);if(pitch>.7)pitch=.7;if(pitch<-.7)pitch=-.7;
   r.rot[0]=(float)pitch;r.rot[1]=car_atan2(2*(w*y-x*z),1-2*(x*x+y*y));
   r.rot[2]=car_atan2(2*(w*z-x*y),1-2*(x*x+z*z));
   if(t->count>1){
    const Pose*a=t->past+t->count-2,*b=a+1;double dt=(b->us-a->us)*1e-6;
    if(dt>.02&&dt<.4){
     double d=car_atan2(2*(b->q[3]*b->q[2]-b->q[0]*b->q[1]),1-2*(b->q[0]*b->q[0]+b->q[2]*b->q[2]))-
              car_atan2(2*(a->q[3]*a->q[2]-a->q[0]*a->q[1]),1-2*(a->q[0]*a->q[0]+a->q[2]*a->q[2]));
     if(d>3.14159)d-=6.283185;if(d<-3.14159)d+=6.283185;
     d/=dt;r.turn=(float)(d>2?2:d<-2?-2:d);
    }
   }
   Look258*l=look_find258(t->id);
   if(l){
    r.nparts=l->n;r.look=l->gen;
    if(m->row[i].look!=l->gen)copy(m->parts[i],l->part,4*l->n);
   }
   total++;driving+=!!r.moving;
  }
  m->row[i]=r;
 }
 weapon_report258();
 m->count=total;int people=foot_write(m);
 __atomic_store_n(&m->seq,seq+1,__ATOMIC_RELEASE);
 if(!cars_report)cars_report=now+5000;
 if(now>=cars_report){
  char text[140];cars_report=now+15000;
  if(total)sprintf(text,"%d PS5 cars (%d moving) and %d pedestrians near the PC",total,driving,people);
  else sprintf(text,"No PS5 cars near the PC. Move closer to the PS5 player.");
  notice258("CARS",text);
 }
}
#endif

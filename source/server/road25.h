#ifndef VICELAN_ROAD25_H
#define VICELAN_ROAD25_H
/*
 * One joined PC and one PS5 per LAN session. The compact console vehicle
 * records have no persistent vehicle GUID. Preserve short-lived evidence,
 * never an authority claim, and erase it on every membership change.
 */
typedef struct {
 U64 at;
 double pos[3],v[3],v2;
} Trace25;
typedef struct {
 U64 at,next,renewed;
 U pc_member,ps_member,ref;
 B pose[129],confirmed,local255;
} Seat25;
static struct {
 Trace25 path[16];
 U model,next;
 Seat25 seat;
} pair_road25[8];
#define road25 (pair_road25[active251])
static void reset_ride25(void){zero(&road25,sizeof(road25));}

static int driver25(const Client*ps){
 const B*d=ps->driverpose;
 if(!ps->seatmodel||rd(d+53)!=ps->seatmodel||d[58]||now-ps->tick_at>250)return 0;
 double norm=0,dist=0;
 for(int i=0;i<4;i++){double q=fl(d+83+i*4);norm+=q*q;}
 for(int i=0;i<3;i++){
  double centre=dbl(d+59+i*8),actor=dbl(d+2+i*8);
  if(!bound(centre,10000)||!bound(actor,10000)||!bound(fl(d+99+i*4),10000))return 0;
  dist+=(centre-actor)*(centre-actor);
 }
 return norm>=.99&&norm<=1.011&&dist<=64;
}

static void road25_sample(Client*ps){
 int valid_driver=driver25(ps);
 Trace25 t={0};t.at=now;
 if(valid_driver)for(int i=0;i<3;i++){
  t.pos[i]=dbl(ps->driverpose+59+i*8);t.v[i]=fl(ps->driverpose+99+i*4);
  t.v2+=t.v[i]*t.v[i];
 }
 // A break in ownership, sampling or motion invalidates the track. A
 // passenger cannot attach to a replacement of the same model after a jump.
 Trace25*last=&road25.path[(road25.next-1)&15];
 double dt=(now-last->at)*.001,dist=0;
 for(int i=0;i<3;i++)dist+=(t.pos[i]-last->pos[i])*(t.pos[i]-last->pos[i]);
 if(!valid_driver||road25.model!=ps->seatmodel||dt>.35||
    dist>9+2.25*dt*dt*(t.v2>last->v2?t.v2:last->v2)){
  zero(road25.path,sizeof(road25.path));road25.next=road25.model=0;
  if(road25.seat.pose[58])zero(&road25.seat,sizeof(road25.seat));
 }
 if(valid_driver){
  road25.model=ps->seatmodel;
  road25.path[road25.next++&15]=t;
 }
}

// Verify a delayed passenger against the road already traversed, including
// bends and braking. Restrict a sample's interpolation to one 50 ms interval
// either side, with a 320 ms history horizon and the original lateral margin.
static int road25_match(const B*d,U model){
 if(model!=road25.model)return 0;
 for(int k=0;k<16;k++){
  const Trace25*t=&road25.path[k];
  if(!t->at||now-t->at>320)continue;
  double gap=0,along=0,dv2=0;
  for(int i=0;i<3;i++){
   double delta=dbl(d+59+8*i)-t->pos[i],dv=fl(d+99+4*i)-t->v[i];
   gap+=delta*delta;along+=delta*t->v[i];dv2+=dv*dv;
  }
  if(dv2>121&&dv2>.1225*t->v2)continue;
  double shift=t->v2>1?along/t->v2:0;
  if(shift<-.05)shift=-.05;
  if(shift>.05)shift=.05;
  double lag=(now-t->at)*.001-shift;
  if(lag<0||lag>.32)continue;
  if(gap-2*shift*along+shift*shift*t->v2<=5.0625)return 1;
 }
 return 0;
}

// A quick turn during a delay must rotate the passenger seat too. Transform
// the offset from the old car frame to the latest verified driver's frame.
static void rotate25(const B*q,double*a,int inverse){
 double x=fl(q),y=fl(q+4),z=fl(q+8),w=fl(q+12);
 double scale=2/(x*x+y*y+z*z+w*w);
 double tx=scale*(y*a[2]-z*a[1]),ty=scale*(z*a[0]-x*a[2]),tz=scale*(x*a[1]-y*a[0]);
 if(inverse)w=-w;
 a[0]+=w*tx+y*tz-z*ty;
 a[1]+=w*ty+z*tx-x*tz;
 a[2]+=w*tz+x*ty-y*tx;
}
// These fields are presentation hints from v0.7 samples, not seat grants.
// Project into right/forward/up before matching the measured front seat.
// Unknown models and all other seats keep their previous representation.
static int spot255(const B*d,double x,double y,double z,double tolerance){
 double v[3];
 for(int i=0;i<3;i++)v[i]=dbl(d+2+i*8)-dbl(d+59+i*8);
 rotate25(d+83,v,1);
 double dx=v[0]-x,dy=v[1]-y,dz=v[2]-z;
 return dx*dx+dy*dy+dz*dz<=tolerance*tolerance;
}
static B pcseat255(const B*d,U64 model,B local){
 if(!local){
  static const struct {U64 key;double x,y,z;} right[]={
   {0x5E9E7A5F19DC7A1AULL,.4311,-.0827,.0974},
   {0x9132B1FA6B156C7CULL,.3952,-.0157,.0950},
   {0xC5DFEB180225A12AULL,.4057,.2464,.0267},
   {0x973E6181F0D879DDULL,.4160,-.0120,.2146},
   {0xAB50F48174204E80ULL,.4983,-.2928,-.1133},
   {0x53A3F4AE497E0C3BULL,.3599,.0620,.0049}
  };
  for(U i=0;i<sizeof(right)/sizeof(*right);i++)
   if(right[i].key==model&&spot255(d,right[i].x,right[i].y,right[i].z,.20))return 2;
 }
 return 1+local;
}
static B pcvariant255(const B*d,U64 model){
 // Only the observed unextended Buzzard pilot layout, never a passenger.
 if(model==0x964E35F77D2E6F77ULL&&rh(d)==1&&!d[58]&&
    spot255(d,-.3731,.8802,.5199,.20))return 5;
 if(model==0x6C0088BE0B1440A1ULL&&spot255(d,0,4.245,.33,.35))return 1;
 if(model==0x0664E3ECEF2012C2ULL||model==0x303FCE14BF767611ULL||
    model==0x736D06980A834213ULL||model==0x94A0AD092C470C9DULL||
    model==0xBBE573F0B7DA49A8ULL)return 7;
 return 0;
}
static int seat25_follow(B*d,const B*src){
 double offset[3];
 for(int i=0;i<3;i++)offset[i]=dbl(d+2+i*8)-dbl(d+59+i*8);
 rotate25(d+83,offset,1);rotate25(src+83,offset,0);
 for(int i=0;i<3;i++){
  double actor=dbl(src+59+i*8)+offset[i];
  if(!bound(actor,10000))return 0;
  copy(d+2+i*8,&actor,8);
 }
 B seat=d[58];
 copy(d+53,src+53,76);d[58]=seat;copy(d+30,src+99,12);
 zero(d+111,18); // Passenger never transmits duplicate driver controls.
 return 1;
}

static void seat25_accept(Client*pc,Client*ps,const B*d,U ref,B local){
 Seat25*h=&road25.seat;
 if(!pc->ride25||!ref){zero(h,sizeof(*h));return;}
 h->confirmed=h->at&&now-h->at<=350&&h->pc_member==pc->membership&&
              h->ps_member==ps->membership&&h->ref==ref&&h->local255==local&&
              rd(h->pose+53)==rd(d+53)&&h->pose[58]==d[58];
 h->at=h->renewed=now;h->next=now+220;h->pc_member=pc->membership;h->ps_member=ps->membership;
 h->local255=local;h->ref=ref;copy(h->pose,d,129);
}

// A suspended game thread cannot supply fresh poses. The live PC client
// may renew its existing seat once per second. No new seat, pose, velocity
// or vehicle can be introduced with a pause marker, even after expiry.
static void seat25_renew(Client*pc,const B*b,U q){
 Client*ps=member(0);
 Seat25*h=&road25.seat;
 if(!pc->ride25||!pc->rid||pc->high!=q||!h->confirmed||!ps||!ps->rid||
    !ps->fresh||now-ps->fresh>=500||pc->membership!=h->pc_member||
    ps->membership!=h->ps_member||now-h->renewed>6500||now-h->renewed<500||
    rd(b)!=epoch||b[4]!=ps->rid||!eq(b+5,(const B*)"HLD1",4)||rd(b+9)!=h->ref)return;
 if(h->pose[58]&&(!driver25(ps)||ps->seatmodel!=rd(h->pose+53)))return;
 h->renewed=now;pause_renewals25++;
}

// A brief loss of native samples is not an exit. Hold only seats confirmed
// by consecutive accepted frames from the negotiated PC. Never extend the
// lease from a synthetic frame, change lastseq, or count this as PC traffic.
static void seat25_pump(Client*ps){
 Seat25*h=&road25.seat;
 if(!h->confirmed||now<h->next)return;
 Client*pc=member(1);
 if(!pc||!pc->ride25||!pc->rid||pc->membership!=h->pc_member||
    ps->membership!=h->ps_member||now-pc->seen>3000||now-h->renewed>6500){
  zero(h,sizeof(*h));return;
 }
 h->next=now+100;
 if(!ps->fresh)return;
 // The PS5 can stop sending poses while still sending normal heartbeats
 // or K7 pings. A silent console cannot keep a passenger lease alive.
 int frozen=now-ps->fresh>250;
 if(frozen&&(now-ps->fresh>6500||now-ps->seen>2100))return;
 B out[141]={0},*d=out+12;out[8]=1;out[9]=pc->rid;copy(d,h->pose,129);
 if(d[58]){
  if(ps->seatmodel!=rd(d+53))return;
  if(frozen){zero(d+30,13);zero(d+99,30);}
  else if(!driver25(ps)||!seat25_follow(d,ps->driverpose))return;
 }else{
  // No extrapolation through a PC pause, no duplicate ownership on switch.
  if(ps->seatmodel==rd(d+53)&&driver25(ps)){
   double gap=0;
   for(int i=0;i<3;i++){
    double delta=dbl(d+59+i*8)-dbl(ps->driverpose+59+i*8);
    gap+=delta*delta;
   }
   if(gap<=64){zero(h,sizeof(*h));return;}
  }
  zero(d+30,13);zero(d+99,30);
 }
 if(snapshot(ps,out,sizeof(out),estimate(ps))){
  ps->pump=now+1000;
  // Keep the most recent *verified* car orientation if console updates
  // subsequently pause. Never refresh the original PC confirmation time.
  if(d[58]&&!frozen)copy(h->pose,d,129);
  if(d[58])held_passenger25++;else held_driver25++;
 }
}
#endif

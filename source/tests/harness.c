#define HARNESS
#define _fltused my_fltused
#include "tick_bridge_08a.c"
int printf(const char*,...);
__declspec(dllimport) void __stdcall Sleep(u32);
typedef struct{Ent e;u64 model;Vec p,v,r;int used,veh,vis,solid,frozen;Ent in;int seat;u32 held,has;int alpha,mine;}Obj;
static Obj o[400];static int no=1;static u64 cur,arg[32],ret[4];static int na;static int bad,placed_near,setpos_count;
static Obj*find(u64 a,u64 b){for(int i=0;i<no;i++)if(o[i].used&&o[i].e.a==a&&o[i].e.b==b)return o+i;return 0;}
static void m_init(u64 id){cur=id;na=0;} static void m_push(u64 v){if(na<32)arg[na++]=v;}
static unsigned char m_has(u64 id){(void)id;return 1;}
static Vec gv(int i){return (Vec){uf((u32)arg[i]),uf((u32)(arg[i]>>32)),uf((u32)arg[i+1])};}
static void pv(Vec v){ret[0]=fl(v.x)|(fl(v.y)<<32);ret[1]=fl(v.z);}
static int closest,maxp=3,seatn=4,walkers,orders;static float wt,king;static int kinn;static Ent steal2,late1,late2;static u64 calls;
static u64*m_call(void){calls++;Obj*x=na>1?find(arg[0],arg[1]):0;ret[0]=ret[1]=0;
 switch(cur){
 case ME:ret[0]=o[0].e.a;ret[1]=o[0].e.b;break; case EX:ret[0]=!!x;break; case MODEL:if(x)ret[0]=x->model;break;
 case POS:if(!x)return 0;pv(x->p);break; case ROTATION:if(!x)return 0;pv(x->r);break; case SPEED_VECTOR:if(!x)return 0;pv(x->v);break;
 case ISVEH:ret[0]=x&&x->veh;break; case ISVISIBLE:ret[0]=x&&x->vis;break; case VIS:if(x)x->vis=(int)arg[2];break;
 case FREEZE:if(x){x->frozen=(int)arg[2];if(x->frozen)x->v=(Vec){0};}break; case COLLISION:if(x)x->solid=(int)arg[2];break;
 case SETPOS:if(x){Vec q=gv(2);setpos_count++;if(x->solid&&x->vis&&d2(q,o[0].p)<9.f)placed_near++;x->p=q;}break;
 case SETROT:if(x)x->r=gv(2);break; case SETVELOCITY:if(x)x->v=gv(2);break;
 case VEHICLE_IN:if(!x)return 0;ret[0]=x->in.a;ret[1]=x->in.b;break; case ENTERING:break;
 case SITTING:ret[0]=x&&nz(x->in)&&x->in.a==arg[2];break; case SEAT_COUNT:ret[0]=seatn;break; case MAX_PASSENGERS:ret[0]=maxp;break;
 case OCCUPANT:for(int i=0;i<no;i++)if(x&&o[i].used&&o[i].seat==(int)arg[2]&&equal(o[i].in,x->e)){ret[0]=o[i].e.a;ret[1]=o[i].e.b;}break;
 case NEARBY:{static struct{u64 pad[2],n,pad2[2];Ent e[300];}L;L.n=0;for(int i=1;i<no;i++)if(o[i].used&&o[i].veh&&L.n<300)L.e[L.n++]=o[i].e;*(u64*)arg[2]=(u64)&L;break;}
 case PUTSEAT:if(x){x->in=(Ent){arg[2],arg[3]};x->seat=(int)arg[4];}break; case TASK_LEAVE:if(x)x->in=(Ent){0,0};break; case CLOSEST_CAR:closest++;break; case MISSION_ENTITY:if(x)x->mine=(int)arg[2];break; case DIRECT:orders++;if(x){Vec g=gv(2);float dx=g.x-x->p.x,dy=g.y-x->p.y,l=norm2(dx,dy),sp=1.45f*uf((u32)arg[4]);if(l>.01f)x->v=(Vec){sp*dx/l,sp*dy/l,0};}break; case CLEAR:if(x)x->v=(Vec){0};break; case SETHEADING:if(x)x->r.z=uf((u32)arg[2]);break; case HELD_WEAPON:if(x)ret[0]=x->held;break; case WEAPON_VALID:ret[0]=(u32)arg[0]!=0xBAD;break; case HAS_WEAPON:if(x)ret[0]=x->has==(u32)arg[2];break;
 case SET_WEAPON:if(x&&((u32)arg[2]==UNARMED258||x->has==(u32)arg[2]))x->held=(u32)arg[2];break; case ALPHA:if(x)x->alpha=255-(int)arg[2];break; case ALPHA_OFF:if(x)x->alpha=0;break;
 case MODEL_VALID:case MODEL_VEHICLE:ret[0]=1;break;
 default:break;}return ret;}
static int mk(u64 m,MapVec24 p,float yaw,Ent*e,int veh){Obj*x=&o[no];*x=(Obj){.e={100+no,1},.model=m,.p={(float)p.x,(float)p.y,(float)p.z},.r={0,0,yaw},.used=1,.veh=veh,.vis=1,.solid=1,.seat=-1};no++;*e=x->e;return 1;}
static int mkp(u64 m,MapVec24 p,float y,Ent*e){return mk(m,p,y,e,0);} static int mkc(u64 m,MapVec24 p,float y,Ent*e){return mk(m,p,y,e,1);}
static void m_wait(u32 n){(void)n;}

static TMap258 page;static int fadd;static int m_add(Ent e,u32 p){(void)e;(void)p;fadd++;return 1;}
static int gives;static int m_give(const Ent*e,u32 w){gives++;Obj*x=find(e->a,e->b);if(x)x->has=w;return 1;}
static TRow258 extra[2];
static void put_rows(float t,int n){page.seq|=1;page.count=n;page.sent=us258();
 for(int i=0;i<T258_N;i++){TRow258*r=&page.row[i];*r=(TRow258){0};if(i>=n)continue;r->id=100+i;r->key=0x19DC7A1Au|((u64)0x5E9E7A5Fu<<32);
  int m=i<4;r->moving=m;r->driver=m?0xBF7AE364541B5534ULL:0;r->pos[0]=100.f+6*i;r->pos[1]=200.f+(m?8.f*t:0);r->pos[2]=30.f;r->vel[1]=m?8.f:0;}
 for(int i=0;i<2;i++)if(extra[i].id){page.row[126+i]=extra[i];page.count=128;}
 for(int i=0;i<T258_WALK;i++){Walk258*w=&page.walk[i];*w=(Walk258){0};if(i>=walkers)continue;w->id=500+i;w->key=0xBF7AE364541B5534ULL;int m=i<6;w->pos[0]=60.f+3*i;w->pos[1]=220.f+(m?1.4f*(t-wt):0);w->pos[2]=30.f;w->vel[1]=m?1.4f:0;w->yaw=.5f;}
 page.seq++;}
static void run(int n,float secs,float*t){u64 t0=GetTickCount64(),last=t0,fr=0,c0=calls,mx=0;float base=*t;
 while(GetTickCount64()-t0<(u64)(secs*1000)){u64 k=GetTickCount64();float dt=(k-last)*.001f;last=k;*t=base+(k-t0)*.001f;if(n>=0)put_rows(*t,n);
  for(int i=1;i<no;i++)if(o[i].used&&!o[i].frozen){o[i].p.y+=o[i].v.y*dt;o[i].p.x+=o[i].v.x*dt;if(o[i].veh&&o[i].solid){o[i].p.z-=2*dt;if(o[i].p.z<29.6f)o[i].p.z=29.6f;}}
  u64 a=calls;t258_pump(k);for(u32 j=0;j<T258_POOL;j++)if(n>=0&&tc258[j].kin){Obj*x=find(tc258[j].e.a,tc258[j].e.b);if(!x)continue;float y=200.f+8.f*(*t),g=ab(x->p.y-y);kinn++;if(g>king)king=g;}if(calls-a>mx)mx=calls-a;if(active258)t258_spawn();fr++;Sleep(8);}
 printf("rows %d frames %llu natives/frame %llu max %llu\n",n,fr,(calls-c0)/(fr?fr:1),mx);}
static void count(const char*w,int*vis,int*solid,int*ride,int*bad,float t){*vis=*solid=*ride=*bad=0;float lag=0;for(u32 j=0;j<T258_POOL;j++){TCar258*c=&tc258[j];if(!nz(c->e))continue;Obj*x=find(c->e.a,c->e.b);*vis+=x->vis;*solid+=x->vis&&x->solid;*bad+=!x->vis&&x->solid;*ride+=c->riding;if(c->id&&c->id<104){float g=x->p.y-(200.f+8.f*t);if(ab(g)>lag)lag=ab(g);}}
 printf("%s: visible %d solid %d riders %d hidden-solid %d worst lag cm %d objects %d\n",w,*vis,*solid,*ride,*bad,(int)(lag*100),no);}
__declspec(dllimport) int setvbuf(void*,char*,int,unsigned long long);__declspec(dllimport) void*__acrt_iob_func(unsigned);int main(void){setvbuf(__acrt_iob_func(1),0,4,0);init=m_init;push=m_push;call=m_call;exists_native=m_has;waitms=m_wait;act_create251=mkp;act_create_car255=mkc;map258=&page;p24_add=m_add;
 o[0]=(Obj){.e={1,1},.model=ACT_JASON251,.p={118,170,30},.used=1,.vis=1,.solid=1,.seat=-1};Ent mine,amb,npc;
 mk(5,(MapVec24){118,165,30,0},0,&mine,1);mk(5,(MapVec24){140,240,30,0},0,&amb,1);mk(6,(MapVec24){140,240,30,0},0,&npc,0);find(npc.a,npc.b)->in=amb;o[0].in=mine;
 float t=0;int v,s,r,b,ok=1;run(12,7,&t);count("12 rows",&v,&s,&r,&b,t);ok&=v==12&&s==12&&r==4&&!b;
 int h=find(amb.a,amb.b)->vis+find(npc.a,npc.b)->vis,m=find(mine.a,mine.b)->vis;printf("ambient+npc visible %d own visible %d\n",h,m);ok&=!h&&m;
 o[0].in=(Ent){0,0};Ent steal=tc258[8].e;o[0].in=steal;run(12,1.5f,&t);printf("taken car left alone %d\n",!t258_ours(steal)&&find(steal.a,steal.b)->vis);ok&=!t258_ours(steal)&&find(steal.a,steal.b)->vis;
 run(6,1.5f,&t);count("6 rows",&v,&s,&r,&b,t);ok&=v==6&&!b;int before=no;run(11,2,&t);count("11 rows again",&v,&s,&r,&b,t);ok&=v>=10&&no-before<=2;
 run(128,14,&t);count("128 rows",&v,&s,&r,&b,t);ok&=v>=125&&!b;
 {Ent n2,a2;mk(5,(MapVec24){150,260,30,0},0,&a2,1);mk(6,(MapVec24){150,260,30,0},0,&n2,0);find(n2.a,n2.b)->in=a2;run(128,.9f,&t);printf("new ambient car hidden fast %d\n",!find(a2.a,a2.b)->vis);ok&=!find(a2.a,a2.b)->vis;
  Ent l1,l2;mk(7,(MapVec24){150,260,30,0},0,&l1,0);mk(8,(MapVec24){150,260,30,0},0,&l2,0);find(l1.a,l1.b)->in=a2;find(l1.a,l1.b)->seat=0;find(l2.a,l2.b)->in=a2;find(l2.a,l2.b)->seat=2;find(n2.a,n2.b)->vis=1;run(128,.9f,&t);
  int left=find(l1.a,l1.b)->vis+find(l2.a,l2.b)->vis+find(n2.a,n2.b)->vis;printf("people floating in a hidden car %d\n",left);ok&=!left;late1=l1;late2=l2;
  TCar258*k0=0;for(u32 j=0;j<T258_POOL;j++)if(tc258[j].riding)k0=&tc258[j];Ent rr=k0->rider;find(k0->e.a,k0->e.b)->used=0;run(128,3.6f,&t);printf("driver left after car loss %d\n",find(rr.a,rr.b)->vis);ok&=!find(rr.a,rr.b)->vis;}
 /* people on foot */
 {walkers=20;wt=t;run(128,6,&t);int shown=0,far=0,wk=0;float worst=0;for(u32 j=0;j<T258_FEET;j++){TFoot258*c=&tf258[j];if(!nz(c->e)||!c->id)continue;Obj*x=find(c->e.a,c->e.b);shown+=x->vis;wk+=c->walking;const Walk258*r=t258_foot_row(c);float d=h2(x->p,(Vec){r->pos[0],r->pos[1],0});if(d>worst)worst=d;}
  printf("people shown %d walking %d worst gap2 cm2 %d orders %d\n",shown,wk,(int)(worst*10000),orders);ok&=shown==20&&wk==6&&worst<2.f&&orders<120;
  walkers=3;run(128,.6f,&t);shown=0;for(u32 j=0;j<T258_FEET;j++)if(nz(tf258[j].e))shown+=find(tf258[j].e.a,tf258[j].e.b)->vis;printf("people after leaving %d\n",shown);ok&=shown==3;}
 /* passenger */
 {Ent p2;Ent truck;mk(0x1111111183210AAAULL,(MapVec24){118,165,30,0},0,&truck,1);mk(ACT_LUCIA251,(MapVec24){119,165,30,0},0,&p2,0);ped=p2;armed=1;o[0].in=truck;Obj*q=find(p2.a,p2.b);
  int res[5];
  for(int k=0;k<5;k++){maxp=k%4==0?1:3;seatn=k==4?2:4;page.rider=(Rider258){.on=1,.key=0x83210AAA,.seat=k==3?0:1,.along=k==2?-1.f:-.1f,.pos={118,165,30}};
   u64 z=GetTickCount64();car_cruise=k==3;car=truck;car_ready=k==3;while(GetTickCount64()-z<1800){put_rows(t,128);t258_pump(GetTickCount64());t258_ride(GetTickCount64());Sleep(8);}
   res[k]=equal(q->in,truck)?q->seat:77;int kept=ride258==1&&q->vis&&!car_cruise;page.rider.on=0;z=GetTickCount64();while(GetTickCount64()-z<1700){put_rows(t,128);t258_pump(GetTickCount64());t258_ride(GetTickCount64());Sleep(8);}
   printf("rider case %d seat %d kept %d out %d idle %d\n",k,res[k],kept,!nz(q->in),ride258==0);ok&=kept&&!nz(q->in)&&!ride258;}
  ok&=res[0]==0&&res[1]==0&&res[2]==1&&res[3]==0&&res[4]==0;maxp=3;seatn=4;
  page.rider=(Rider258){.on=1,.key=0x83210AAA,.seat=0,.pos={218,165,30}};put_rows(t,128);t258_pump(GetTickCount64());int far=t258_ride(GetTickCount64());printf("other car far away ignored %d\n",!far);ok&=!far;page.rider.on=0;
  o[0].in=(Ent){0,0};steal2=truck;armed=0;ped=(Ent){0,0};}
 /* the user's case: in, second player in, out, new number, in again, drive off */
 {Ent mycar;u64 K=0x00408EADCA42BEF4ULL;mk(K,(MapVec24){118,150,30,0},0,&mycar,1);Obj*c=find(mycar.a,mycar.b);o[0].p=(Vec){118,151,30};o[0].in=mycar;run(20,.8f,&t);
  o[0].in=(Ent){0,0};extra[0]=(TRow258){.id=900,.key=K,.pos={118.4f,150.3f,30}};run(20,1.5f,&t);int copies=0,peak=0;for(int i=1;i<no;i++)copies+=o[i].used&&o[i].model==K&&o[i].vis;
  o[0].in=mycar;for(int k=0;k<20;k++){c->p.y+=2.f;o[0].p.y+=2.f;run(20,.1f,&t);int n=0;for(int i=1;i<no;i++)n+=o[i].used&&o[i].model==K&&o[i].vis;if(n>peak)peak=n;}
  printf("same car under a new number: copies parked %d, after driving off %d\n",copies,peak);ok&=copies==1&&peak==1&&c->vis;
  /* a different car of the same model, clearly elsewhere, still appears */
  extra[0]=(TRow258){.id=901,.key=K,.pos={90,150,30}};run(20,2,&t);int n=0;for(int i=1;i<no;i++)n+=o[i].used&&o[i].model==K&&o[i].vis;printf("another of the same model %d\n",n);ok&=n==2;
  /* the console player drives away in it */
  extra[0].id=0;o[0].in=(Ent){0,0};run(20,.5f,&t);Ent link;mk(K,(MapVec24){c->p.x,c->p.y+8,30,0},0,&link,1);
  page.rider=(Rider258){.on=2,.key=(u32)K,.seat=-1,.pos={c->p.x,c->p.y,30}};run(20,.5f,&t);int before=c->vis;page.rider.pos[1]+=30;car=link;car_visible=1;run(20,.8f,&t);
  printf("lent car before %d after %d, link car %d\n",before,c->vis,find(link.a,link.b)->vis);ok&=before&&!c->vis&&!c->solid&&find(link.a,link.b)->vis;
  page.rider=(Rider258){0};car=(Ent){0,0};car_visible=0;find(link.a,link.b)->used=0;}
 /* a car is not shown on top of a visible one that is not ours */
 {Ent wall;mk(9,(MapVec24){60,150,30,0},0,&wall,1);car=wall;extra[0]=(TRow258){.id=950,.key=0x5E9E7A5F19DC7A1AULL,.pos={60.5f,150,30}};run(20,1.5f,&t);
  int on=0;for(u32 j=0;j<T258_POOL;j++)on+=tc258[j].id==950&&tc258[j].shown;find(wall.a,wall.b)->vis=0;run(20,1.2f,&t);int later=0;for(u32 j=0;j<T258_POOL;j++)later+=tc258[j].id==950&&tc258[j].shown;
  printf("occupied place: shown %d, once free %d, closest-vehicle calls %d\n",on,later,closest);ok&=!on&&later==1&&!closest;car=(Ent){0,0};extra[0].id=0;find(wall.a,wall.b)->used=0;}
 /* taking a car with a driver gives the driver back to the game */
 {TCar258*k=0;for(u32 j=0;j<T258_POOL;j++)if(tc258[j].riding)k=&tc258[j];Ent rd=k->rider,ce=k->e;int was=find(rd.a,rd.b)->mine;o[0].in=ce;run(20,.3f,&t);
  printf("driver of a taken car: ours before %d after %d\n",was,find(rd.a,rd.b)->mine);ok&=was==1&&!find(rd.a,rd.b)->mine;o[0].in=(Ent){0,0};find(ce.a,ce.b)->used=0;find(rd.a,rd.b)->used=0;}
 /* weapons, both ways */
 {static Back258 bk;Ent p3;back258=&bk;give_weapon258=m_give;mk(ACT_LUCIA251,(MapVec24){119,165,30,0},0,&p3,0);ped=p3;armed=1;ride258=0;car_cruise=0;Obj*q=find(p3.a,p3.b);q->held=UNARMED258;o[0].held=0x1234;
  u32 seq[]={0x362C337E,UNARMED258,0x362C337E,0xBAD,UNARMED258},exp[]={0x362C337E,UNARMED258,0x362C337E,0x362C337E,UNARMED258};int fine=1;
  for(int k=0;k<5;k++){page.rider.weapon=seq[k];u64 z=GetTickCount64();while(GetTickCount64()-z<1100){put_rows(t,20);t258_pump(GetTickCount64());t258_weapon();Sleep(8);}printf("weapon %X shown %X state %u\n",seq[k],q->held,bk.state);fine&=q->held==exp[k]&&bk.state==(k==3?2u:1u);}
  printf("gives %d, own weapon %X\n",gives,bk.weapon);ok&=fine&&gives==1&&bk.weapon==0x1234&&bk.at;page.rider=(Rider258){0};back258=0;armed=0;ped=(Ent){0,0};q->used=0;}
 {int stuck=0;for(u32 j=0;j<T258_POOL;j++)if(nz(tc258[j].e)&&tc258[j].shown&&!tc258[j].fade)stuck+=find(tc258[j].e.a,tc258[j].e.b)->alpha!=0;printf("cars left transparent %d\n",stuck);ok&=!stuck;}
 run(-1,2.6f,&t);h=0;for(int i=1;i<no;i++)if(o[i].used&&o[i].veh&&!equal(o[i].e,steal)&&!equal(o[i].e,steal2)&&o[i].model!=5&&o[i].model!=0x00408EADCA42BEF4ULL&&!equal(o[i].e,mine)&&!equal(o[i].e,amb))h+=o[i].vis||o[i].solid;
 for(int i=1;i<no;i++)if(o[i].used&&!o[i].veh&&o[i].model==0xBF7AE364541B5534ULL)h+=o[i].vis;printf("server gone: ours left %d ambient back %d\n",h,find(amb.a,amb.b)->vis&&find(npc.a,npc.b)->vis&&!find(amb.a,amb.b)->frozen);ok&=!h&&find(amb.a,amb.b)->vis&&find(npc.a,npc.b)->vis;
 {int up=find(late1.a,late1.b)->vis&&find(late2.a,late2.b)->vis;printf("late people back %d\n",up);ok&=up;}
 printf("far cars: %d frames, worst error cm %d\n",kinn,(int)(king*100));ok&=kinn>100&&king<1.2f;
 printf("RESULT %s\n",ok?"PASS":"FAIL");return !ok;}

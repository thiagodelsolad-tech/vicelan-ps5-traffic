#ifndef VICELAN_WORLD23_H
#define VICELAN_WORLD23_H
/*
 * STATEFIX RVV0. Reliable event IDs start at zero for each receiver.
 * They form a stream independent of the snapshot number and player pose.
 * Keep one immutable batch in flight, repeat with fresh packet numbers and
 * retire it when a returned ACK or its preceding 32-bit mask covers a send.
 * IDs can wrap. A missing datagram must never create a hole in this stream.
 */
#define WORLD_PENDING_MAX 896
#include "outbound24.h"
typedef struct {U slot,cid,member,rid,model,origin,source,version;} IdentityKey255;
enum { EXTRA_IDENTITY255=1, EXTRA_PAINT255=2, EXTRA_WORLD255=3, EXTRA_HOST=4 };
typedef struct {
 Outbound24 outbound;
 IdentityKey255 delivered255[16],sending255;
 U64 refresh255[16],next_extra255,report_actor255;
 U sent_actor255,ack_actor255,retired255;
 B next_actor255,extra_kind255,paint_turn255,reclaimed255;
 U cid,session,pending_pc,pending_membership;
 U shared_host255,shared_pc255,shared_roster255,shared_sent255,shared_ack255;
 U64 start,source_at,next_time,next_weather,report_at;
 U source,sent_weather,transmitted,acknowledged,weather_rx,ignored,pc_frames;
 U alias_rx,endpoint_rx,bad_size,bad_code,bad_blend,rejected_first,rejected_last;
 U64 next_host,sent6;
 H acked6;B host_value,host_told;
 H next_id,source_id,minute,packets[32],size;
 B started,ready,sampled,has_minute,cursor,count,pending[WORLD_PENDING_MAX],config;
} World23;
static World23 worlds23[32];
// The automatic clock belongs to the backend run, not to an RV membership.
// A rejoining console gets fresh event IDs, ACKs and weather in world_slot.
static struct {
 U session;
 U64 anchor;
 B started;
} pair_automatic23[8];
#define automatic23 (pair_automatic23[active251])
static struct {
 U64 check_at,anchor;
 U seconds,rate,weather;
 B manual,revision,change;
} pair_setting23[8];
#define setting23 (pair_setting23[active251])

static World23 *world_slot(Client*c){
 World23*w=&worlds23[c-clients];
 if(w->session!=epoch||w->cid!=c->cid){
  zero(w,sizeof(*w));w->session=epoch;w->cid=c->cid;
 }
 return w;
}
#include "identity255.h"
// Called only for an accepted, authenticated, in-range PC pose. A nonzero
// model here must belong to this PC's confirmed driver seat.
static void outbound24_state(Client*pc,Client*ps,U64 ped,U64 driver,U part){
 if(!pc||!ps||pc!=member(1)||ps!=member(0)||!pc->rid||!ps->rid||
    pc->rid==ps->rid||!ps->fresh||now-ps->fresh>=500)return;
 Outbound24*t=&world_slot(ps)->outbound;
 if(!known_actor251(pc,ped)){t->rid=0;return;}
 if(t->sender!=pc->cid||t->membership!=pc->membership||t->rid!=pc->rid||
    now<t->sample||now-t->sample>=2500){
  t->renew_base=t->renew_paint=t->paint_after=0;
  t->sender=pc->cid;t->rid=pc->rid;t->membership=pc->membership;
 }
 t->sample=now;
 t->model=(U)driver;
 t->paint=outbound24_paint_allowed(driver,part)?part:0;
 if(!driver)t->sent_model=t->sent_paint=0;
}
static void world_reset(Client*c){
 zero(&worlds23[c-clients],sizeof(World23));
 c->nextworld=0;
}
static int world_known(U w){
 const U codes[]={0x1A537E25,0xFA4D667F,0x45FE30AC,0x57F53C65,0x2F55E2BE,
                  0xA3B49346,0x600EB461,0x744768B7,0xCF3A0F21,
                  // Six observed PS5 event-15 keys. Preserve the actual ID
                  // instead of guessing labels such as clear or rain.
                   0x065B91AE,0xE7392360,0x84AFB8DC,0x839EF13C,0x4965BB04,0x93874CE2};
 for(U i=0;i<sizeof(codes)/sizeof(*codes);i++)if(w==codes[i])return 1;
 return 0;
}
// Inbound PS5 menu keys only. Both supplied menus use these 32-bit JOAAT
// values. PC names come from world_demo.WEATHER_NAMES. The local sampler
// still receives only its existing allowlisted PC keys. No nearest match.
static U world_pc_key(U wire){
 static const U pairs[][2]={
  {0x614A1F91,0x57F53C65}, // Sunny
  {0x36A83D84,0xCF3A0F21}, // Clear
  {0x30FDAF5C,0x744768B7}, // Clouds
  {0x5974E8E5,0x600EB461}, // Misty
  {0x995C7F44,0x1A537E25}, // Drizzle
  {0xE72679D5,0x45FE30AC}, // Shower
  {0x54A69840,0x2F55E2BE}, // Rain
  {0x7C1C4A13,0xFA4D667F}  // Thunderstorm
 };
 if(world_known(wire))return wire;
 for(U i=0;i<sizeof(pairs)/sizeof(*pairs);i++)
  if(pairs[i][0]==wire)return pairs[i][1];
 return 0;
}
static int world_inactive_key(U wire){
 // Empty slots and known console-only types are harmless at zero weight.
 // An arbitrary unrecognized code still rejects the complete event.
 return !wire||wire==0xffffffffU||wire==0xBB898D2D||wire==0x19D4F1D9||
        wire==0xD61BDE01||wire==0xB677829F||wire==0x320D0951||wire==0xB17F6111;
}
static void world_settings(void){
 if(now<setting23.check_at)return;
 setting23.check_at=now+1000;
 File*f=fopen("ViceLAN-world.txt","r");
 U h=0,m=0,s=0,r=0,w=0,v=0;
 int ok=0;
 if(f){
  ok=fscanf(f,"%u:%u:%u %u %x %u",&h,&m,&s,&r,&w,&v)==6;
  fclose(f);
 }
 if(!ok||h>=24||m>=60||s>=60||r>60||v>255||(w&&!world_known(w))){
  if(setting23.manual){
   setting23.manual=0;setting23.weather=0;setting23.change++;
   logline("world_auto",0,0);
  }
  return;
 }
 U seconds=h*3600+m*60+s;
 if(setting23.manual&&setting23.seconds==seconds&&setting23.rate==r&&
    setting23.weather==w&&setting23.revision==v)return;
 setting23.seconds=seconds;setting23.rate=r;setting23.weather=w;
 setting23.manual=1;setting23.revision=v;setting23.anchor=now;
 setting23.change++;logline("manual_world",0,0);
}
// Chat controls are transient, tied to this authenticated pair. The console
// remains lobby host and can lock changes to itself. An explicit local server
// file always has priority. No commands are passed to an OS or written to disk.
static struct {
 U epoch,roster,seconds,rate,weather;
 U64 anchor;
 B clock,locked,revision,handoff;
 struct {U q,sec,received,behind,ahead,late_sec; U64 advanced,late_at; B started;} natural;
} pair_live25[8];
#define live25 (pair_live25[active251])
static void world_live_reset(void){
 if(live25.epoch!=epoch || live25.roster!=rev || setting23.manual){
  if(live25.clock||live25.weather)setting23.change++;
  zero(&live25,sizeof(live25));
  live25.epoch=epoch;live25.roster=rev;
 }
}
static U world_selected(void){
 return setting23.manual?setting23.weather:live25.weather;
}
static U world_rate(void){
 return setting23.manual?setting23.rate:live25.clock?live25.rate:30;
}
// Only clients that negotiated CLK1 can supply the natural clock.
// Use whole game seconds sampled on the PC. No local machine date or time
// is transmitted. A paused or blocked sampler coasts at 10 game s/s after
// a 1.5 s grace period. Small late readings cannot turn the clock back.
static int world_natural(void){
 Client*pc=member(1);
 return pc&&pc->clock25&&!setting23.manual&&!live25.clock;
}
static U world_natural_seconds(void){
 U64 age=now>=live25.natural.advanced?now-live25.natural.advanced:0;
 U offset=age>1500?(U)(((age-1500)/100)%86400):0;
 return (live25.natural.sec+offset)%86400;
}
static U world_seconds(World23*w){
 if(world_natural()&&live25.natural.started)return world_natural_seconds();
 // No evidence that K5 uptime is game time. Keep one automatic clock
 // per backend run. Commands leave the automatic anchor intact.
 U64 anchor=setting23.manual?setting23.anchor:live25.clock?live25.anchor:w->start;
 U64 elapsed=now>=anchor?now-anchor:0;
 U origin=setting23.manual?setting23.seconds:live25.clock?live25.seconds:43200;
 return (origin+(elapsed%86400000ULL)*world_rate()/1000)%86400;
}
static void world_clock_sample(Client*pc,const B*b,int n,U q){
 Client*ps=member(0);
 if(!pc->pc||!pc->clock25||pc!=member(1)||!ps||!ps->rid||!pc->rid||
    !ps->fresh||now<ps->fresh||now-ps->fresh>=500||
    n!=9||rd(b)!=epoch||b[4]!=ps->rid||rd(b+5)>=86400||q<=pc->membership)return;
 world_live_reset();
 if(setting23.manual||q<=live25.natural.q)return;
 live25.natural.q=q;
 U sec=rd(b+5);
 if(live25.clock){
  if(!live25.handoff)return;
  // A time without a rate sets the clock once, then hands control back
  // to the local game after a coherent native readback.
  U target=world_seconds(world_slot(ps));
  U off=(sec+86400-target)%86400;
  if(off>15&&off<86385)return;
  live25.clock=live25.handoff=0;
  live25.natural.started=0;
 }
 live25.natural.received++;
 if(live25.natural.started){
  U delta=(sec+86400-world_natural_seconds())%86400;
  if(!delta)return;
  if(delta>=43200){
   live25.natural.behind++;
   // After a short pause, a resumed 8-9x game clock might otherwise
   // pursue the 10x coast forever. Hold at the last projected second
   // while successive fresh readings advance towards it. Never rewind.
   U step=(sec+86400-live25.natural.late_sec)%86400;
   if(86400-delta<90&&live25.natural.late_at&&now>=live25.natural.late_at&&
      now-live25.natural.late_at<=1000&&step&&step<=60){
    live25.natural.sec=world_natural_seconds();
    live25.natural.advanced=now;
   }
   live25.natural.late_sec=sec;live25.natural.late_at=now;
   return;
  }
  // Exclude abrupt third-party clock jumps. /time is an explicit reset.
  U64 age=now>=live25.natural.advanced?now-live25.natural.advanced:0;
  if(delta>12+age*60/1000){live25.natural.ahead++;return;}
 }
 live25.natural.late_at=0;
 live25.natural.started=1;
 live25.natural.advanced=now;
 live25.natural.sec=sec;
}
static U world_weather_target(World23*w){
 U manual=world_selected();
 if(manual||setting23.manual)return manual;
 return w->sampled&&now>=w->source_at&&now-w->source_at<16000?w->source:0;
}
static const struct {char name[10];U key;} presets25[]={
 {"auto",0},{"drizzle",0x1A537E25},{"storm",0xFA4D667F},
 {"showers",0x45FE30AC},{"sunny",0x57F53C65},{"rain",0x2F55E2BE},
 {"heavy",0xA3B49346},{"misty",0x600EB461},{"clouds",0x744768B7},
 {"clear",0xCF3A0F21}
};
#define PRESETS25 (sizeof(presets25)/sizeof(*presets25))
static const char* sky258(U key){
 if(!key)return "pending";
 for(U i=1;i<PRESETS25;i++)if(presets25[i].key==key)return presets25[i].name;
 return "PS5 live";
}
static int world_equal(const char*s,const char*t){
 while(*t){if(*s++!=*t++)return 0;}
 return !*s;
}
static int world_word(const char*s,const char*t){
 while(*t){if(*s++!=*t++)return 0;}
 return !*s||*s==' ';
}
static int world_digit(char c){return c>='0'&&c<='9';}
static int world_time(const char*s,U*seconds,U*rate){
 if(!world_digit(s[0])||!world_digit(s[1])||s[2]!=':'||
    !world_digit(s[3])||!world_digit(s[4]))return 0;
 U h=10*(s[0]-'0')+s[1]-'0',m=10*(s[3]-'0')+s[4]-'0';
 if(h>23||m>59)return 0;
 U r=30;
 if(s[5]){
  if(s[5]!=' '||!world_digit(s[6]))return 0;
  r=s[6]-'0';
  if(s[7]){
   if(!world_digit(s[7])||s[8])return 0;
   r=10*r+s[7]-'0';
  }
  if(r>60)return 0;
 }
 *seconds=3600*h+60*m;*rate=r;return 1;
}
static void world_notice(Client*c,const char*message){
 // Dedicated server id and colour, never impersonate a player.
 B out[196]={0};
 put(out,SID);out[8]=40;out[9]=200;out[10]=170;
 copy(out+12,"ViceLAN",7);copy(out+36,"[LAN] ",6);
 for(int i=0;i<94&&message[i];i++)out[42+i]=(B)message[i];
 sendmsg19(c,0x27,out,sizeof(out));
}
static int world_command25(Client*c,Client*peer,const B*clean){
 if(clean[0]!='/')return 0;
 char cmd[161]={0};
 for(int i=0;i<160&&clean[i];i++){
  B ch=clean[i];
  cmd[i]=(char)((ch>='A'&&ch<='Z')?ch+32:ch);
 }
 int clock=world_word(cmd,"/time"),weather=world_word(cmd,"/weather");
 int help=world_word(cmd,"/commands")||world_word(cmd,"/help");
 if(!help&&!clock&&!weather&&!world_word(cmd,"/world"))return 0;
 Client*ps=member(0),*pc=member(1);
 if(help){
  // K39 goes only to the authenticated requester. Even a mistyped
  // argument is consumed here, never broadcast as a chat message.
  if(!ps||!pc||!ps->rid||!pc->rid||host_id!=ps->cid||!world_slot(ps)->started)
   world_notice(c,"Connect a PC and PS5 to use /world, /time and /weather.");
  else if(setting23.manual)
   world_notice(c,"Use /world for status. Server settings control time and weather.");
  else if(c!=ps&&live25.locked)
   world_notice(c,"Use /world for status. Only the PS5 host can change time and weather.");
  else world_notice(c,c==ps?
    "/world | /world lock | /world unlock | /time HH:MM [0-60] | /time auto | /weather (list)":
    "/world | /time HH:MM [0-60] | /time auto | /weather (list)");
  return 1;
 }
 if(!ps||!pc||!ps->rid||!pc->rid||host_id!=ps->cid||member(c->pc)!=c||member(!c->pc)!=peer){
  world_notice(c,"Waiting for both LAN players.");return -1;
 }
 world_settings();world_live_reset();
 World23*w=world_slot(ps);
 if(!w->started){world_notice(c,"Waiting for PS5 world sync.");return -1;}
 int show=world_equal(cmd,"/world")||world_equal(cmd,"/time"),lock=world_equal(cmd,"/world lock"),unlock=world_equal(cmd,"/world unlock");
 if(!show){
  if(setting23.manual){world_notice(c,"Server override. Run Set-World on server and choose OFF.");return -1;}
  if((live25.locked||lock||unlock)&&c!=ps){
   world_notice(c,"PS5 host only. Host can use /world unlock.");return -1;
  }
  if(lock||unlock)live25.locked=!!lock;
  else if(clock){
   if(world_equal(cmd,"/time auto"))live25.clock=live25.handoff=0;
   else if(cmd[5]==' '&&world_time(cmd+6,&live25.seconds,&live25.rate)){
    live25.clock=1;live25.anchor=now;
    live25.handoff=pc->clock25&&!cmd[11];
    if(live25.handoff)live25.rate=10;
   }else{world_notice(c,"Use /time HH:MM, /time HH:MM 0-60 or /time auto.");return -1;}
   live25.natural.started=0;
  }else if(weather){
   if(world_equal(cmd,"/weather")){
    world_notice(c,"/weather rain | also auto, sunny, clear, clouds, drizzle, showers, storm, heavy, misty");
    return 1;
   }
   U i=0;
   if(cmd[8]==' ')for(;i<PRESETS25;i++){if(world_equal(cmd+9,presets25[i].name))break;}
   if(cmd[8]!=' '||i>=PRESETS25){
    world_notice(c,"/weather auto sunny clear clouds rain drizzle showers storm heavy misty");return -1;
   }
   live25.weather=presets25[i].key;
  }else{world_notice(c,"Use /world, /time HH:MM or /weather sunny.");return -1;}
  if(!lock&&!unlock){
   // Changing only the weather must not reset console clock calibration.
   if(clock||!pc->clock25){
    live25.revision=live25.revision%255+1;
    setting23.change++;
   }else w->next_weather=0;
   pc->nextworld=0;
  }
  world_action258(c,clock?1:weather?2:3);
  if(journal)fprintf(journal,"{\"event\":\"world_control25\",\"time\":%u,\"pc\":%u,\"action\":%u,\"locked\":%u}\n",
    timestamp(),(U)c->pc,(U)(clock?1:weather?2:lock?3:4),(U)live25.locked);
 }
 U sec=world_seconds(w);
 const char*sky=world_selected()?"manual":world_weather_target(w)?"PS5 live":setting23.manual?"off":"waiting";
 char live_sky[32];
 for(U i=1;i<PRESETS25;i++){
  if(world_selected()==presets25[i].key)sky=presets25[i].name;
  else if(!world_selected()&&world_weather_target(w)==presets25[i].key){
   sprintf(live_sky,"PS5 live %s",presets25[i].name);sky=live_sky;
  }
 }
 const char*owner=setting23.manual?"server file":live25.locked?"PS5 only":"shared";
 char summary[96];
 // Every substituted value is bounded above or selected from a constant list.
 if(world_natural()&&!live25.natural.started)
  sprintf(summary,"Host PS5 | waiting for PC clock | %s | %s",sky,owner);
 else if(world_natural()||live25.handoff)
  sprintf(summary,"Host PS5 | %02u:%02u natural | %s | %s",sec/3600,sec/60%60,sky,owner);
 else sprintf(summary,"Host PS5 | %02u:%02u x%u | %s | %s",sec/3600,sec/60%60,world_rate(),sky,owner);
 world_notice(c,summary);
 if(!show)world_notice(peer,summary);
 return 1;
}
static void world_weather(World23*w,H id,const B*d){
 // Weather changes are sparse. Do not rewind a more recent report on retry.
 if(w->sampled&&(id==w->source_id||(H)(id-w->source_id)>=0x8000))return;
 U a=rd(d+1),b=rd(d+5),first=world_pc_key(a),last=world_pc_key(b);float blend;
 copy(&blend,d+9,4);
 int alias=(first&&first!=a)||(last&&last!=b);
 int valid_blend=blend>=0.0f&&blend<=1.0f;
 if(blend==0.0f&&first&&!last&&world_inactive_key(b)){
  last=first;w->endpoint_rx++;
 }else if(blend==1.0f&&last&&!first&&world_inactive_key(a)){
  first=last;w->endpoint_rx++;
 }
 if(!first||!last||!valid_blend){
  if(!first||!last)w->bad_code++;
  if(!valid_blend)w->bad_blend++;
  w->rejected_first=a;w->rejected_last=b;
  w->ignored++;return;
 }
 if(alias)w->alias_rx++;
 w->source_id=id;w->sampled=1;w->source_at=now;w->weather_rx++;
 // The PC sampler accepts only a single weather hash. Keep the last
 // dominant endpoint through the middle of a transition to avoid flapping.
 if(first==last||blend<=0.4f)w->source=first;
 else if(blend>=0.6f)w->source=last;
 else if(w->source!=first&&w->source!=last)w->source=blend<0.5f?first:last;
}
static void world_receive(Client*c,const B*p,int extlen){
 // Called after the complete RV envelope and its K5/K7 body were validated.
 if(c->pc||!c->joined||!c->rid||rd(p+8)!=epoch||(p[6]!=5&&p[6]!=7))return;
 if(extlen<0||extlen>1156||p[7]>1||!!extlen!=p[7])return;
 World23*w=world_slot(c);
 const B*next=p+20;
 if(extlen){
  U items=*next++;
  if(!items||items>8)return;
  int left=extlen-1;
  for(U i=0;i<items;i++){
   if(left<4)return;
   int size=rh(next+2);
   if(size<1||size>left-4)return;
   left-=4+size;next+=4+size;
  }
  if(left)return;
  next=p+21;
  for(U i=0;i<items;i++){
   int size=rh(next+2);
   if(next[4]==15){
    if(size==13)world_weather(w,rh(next),next+4);
    else {w->bad_size++;w->ignored++;}
   }
   next+=4+size;
  }
 }
 if(!w->size)return;
 H ack=rh(p+14);U mask=rd(p+16);
 for(int i=0;i<w->count;i++){
  H back=(H)(ack-w->packets[i]);
  if(!back||(back<=32&&(mask&(1U<<(back-1))))){
   // If a former membership disappeared before the ACK, its event
   // IDs may already have reached the client. Retry new looks on a
   // fresh ID before counting them as delivered.
   if(w->extra_kind255==EXTRA_HOST){
    // A reclaimed event ID may have been discarded. Send it again.
    if(w->reclaimed255)w->next_host=0;
    else{record_ambient_acks++;record_note("host_ack",c->cid,c->rid);}
   }else if(w->extra_kind255==EXTRA_IDENTITY255){
    if(!w->reclaimed255)identity_ack255(w);
   }else if(w->extra_kind255==EXTRA_PAINT255){
    if(!w->reclaimed255)look_ack255(c);else look_cancel255(c);
   }else if(w->extra_kind255==EXTRA_WORLD255){
    if(w->reclaimed255)w->has_minute=w->sent_weather=0;
    else w->shared_ack255++;
   }else if(w->reclaimed255){
    // ACK confirms this packet but the receiver may have discarded
    // a reused event ID. Publish current values again on fresh IDs.
    Outbound24*t=&w->outbound;
    if(t->mirror_inflight||t->base_inflight)t->renew_base=0;
    if(t->paint_inflight)t->renew_paint=t->paint_after=0;
    t->base_inflight=t->mirror_inflight=t->paint_inflight=0;
    w->sent_weather=w->has_minute=0;
   }else outbound24_ack(&w->outbound);
   w->reclaimed255=w->reclaimed255>w->pending[0]?w->reclaimed255-w->pending[0]:0;
   w->extra_kind255=0;
   w->acknowledged++;w->size=0;w->cursor=0;w->count=0;break;
  }
 }
}
static int world_fresh(Client*ps,Client*pc){
 return ps&&pc&&ps->rid&&pc->rid&&ps->fresh&&now-ps->fresh<500;
}
// Only mirror actual paired world values to otherwise unpaired consoles.
// A view is a value copy, never a shared ACK window, seat, or command source.
typedef struct {U host,pc,roster,minute,sky;int clock,hold;} SharedWorld255;
static SharedWorld255 shared_world255(void){
 SharedWorld255 result={0};
 int restore=active251;
 for(int lane=0;lane<8;lane++){
  if(lane==restore)continue;
  active251=lane;
  Client*ps=member(0),*pc=member(1);
  if(!world_fresh(ps,pc)||!pc->rvhello||host_id!=ps->cid||
     !pc->seen||now<pc->seen||now-pc->seen>=3000||
     (result.host&&result.host<ps->cid))continue;
  World23*src=world_slot(ps);
  if(!src->started||!src->ready||live25.epoch!=epoch||live25.roster!=rev)continue;
  result.host=ps->cid;result.pc=pc->cid;result.roster=rev;
  result.clock=!world_natural()||live25.natural.started;
  result.minute=result.clock?world_seconds(src)/60:0;
  result.hold=!world_rate();result.sky=world_weather_target(src);
 }
 active251=restore;
 return result;
}
// The receiver predicts motion between two changing minutes. Repeated
// unchanged minutes can disturb its estimate, except during an explicit hold.
static int world_events255(World23*w,B*b,int acquired,H minute,int held,U selected){
 int n=1;b[0]=0;
 if(acquired&&(!w->has_minute||w->minute!=minute||(held&&now>=w->next_time))){
  ph(b+n,w->next_id++);ph(b+n+2,3);b[n+4]=9;ph(b+n+5,minute);n+=7;
  b[0]++;w->minute=minute;w->has_minute=1;w->next_time=now+1000;
 }
 if(selected&&(selected!=w->sent_weather||now>=w->next_weather)){
  ph(b+n,w->next_id++);ph(b+n+2,13);b[n+4]=15;
  put(b+n+5,selected);put(b+n+9,selected);put(b+n+13,0);n+=17;
  b[0]++;w->next_weather=now+5000;
 }
 w->sent_weather=selected;
 return n;
}
// Reliable RV event 12 carries one byte: the recipient-local RV ID of the
// player who owns traffic and pedestrians, or 0 for nobody. Exactly one
// console owns it, and keeps it until it leaves.
static U ambient_cid;
static Client* ambient_host(void){
 Client*first=0;
 EACH(x)if(x->joined&&!x->pc&&x->rid){
  if(x->cid==ambient_cid)return x;
  if(!first||x->cid<first->cid)first=x;
 }
 ambient_cid=first?first->cid:0;
 return first;
}
// The console forgets its host on every welcome. Tell it again at once.
static void ambient_forget(Client*c){if(!c->pc)world_slot(c)->next_host=0;}
static int world_prefix(Client*c,B*out,H packet_seq){
 if(c->pc||!c->joined||!c->rid||!c->fresh||now<c->fresh||now-c->fresh>=500)return 0;
 World23*w=world_slot(c);
 Client*pc=member(1);
 int paired=world_fresh(c,pc)&&w->ready;
 if(!paired&&!party254)return 0;
 SharedWorld255 feed={0};
 if(party254&&!pc)feed=shared_world255();
 int changed_source=feed.host!=w->shared_host255||feed.pc!=w->shared_pc255||feed.roster!=w->shared_roster255;
 if(changed_source){
  w->shared_host255=feed.host;w->shared_pc255=feed.pc;w->shared_roster255=feed.roster;
  w->has_minute=0;w->sent_weather=0;
 }
 if(party254){
  identity_report255(c,w);
  // A stale event cannot target a recycled RV ID. Reclaim its occupied
  // sequence space and consume that space with real, current events.
  // Never synthesize a time setting for a console-only room.
  if(w->size&&((w->extra_kind255==EXTRA_IDENTITY255&&identity_stale255(c,w))||
               (w->extra_kind255==EXTRA_PAINT255&&look_stale255(c))||
               (w->extra_kind255==EXTRA_WORLD255&&changed_source)||
               (!w->extra_kind255&&!paired))){
   if(w->extra_kind255==EXTRA_PAINT255)look_cancel255(c);
   w->next_id=rh(w->pending+1);
   if(w->pending[0]>w->reclaimed255)w->reclaimed255=w->pending[0];
   w->size=w->cursor=w->count=w->extra_kind255=0;
   w->outbound.mirror_inflight=w->outbound.base_inflight=w->outbound.paint_inflight=0;
   w->sent_weather=w->has_minute=0;
   w->retired255++;
  }
 }
 // A sender can leave while the console still owes an ACK. Its actor ID
 // may be reused by an entirely different peer. Retire only old-sender
 // appearance batches. Preserve occupied event IDs with the current clock
 // minute so neither a hole nor a former player's outfit follows a rejoin.
 // The console ignores IDs it already received. Never reset a clock before
 // acquiring a real sample, or let old ACKs acknowledge the new batch.
 int invalid_mirror=w->outbound.mirror_inflight&&
    (w->outbound.mirror_pending!=w->outbound.mirror_version||
     !outfit_match254(&w->outbound,c,pc));
 if(paired&&w->size&&!w->extra_kind255&&(invalid_mirror||
    ((w->outbound.base_inflight||w->outbound.paint_inflight||w->outbound.mirror_inflight)&&
     (w->pending_pc!=pc->cid||w->pending_membership!=pc->membership)))){
  if(world_natural()&&!live25.natural.started)return 0;
  B *b=w->pending;
  H id=rh(b+1),minute=world_seconds(w)/60;
  int n=1;
  for(int i=0;i<b[0];i++){
   ph(b+n,id++);ph(b+n+2,3);b[n+4]=9;ph(b+n+5,minute);n+=7;
  }
  w->size=(H)n;w->count=w->cursor=0;
  w->outbound.base_inflight=w->outbound.paint_inflight=0;
  w->outbound.mirror_inflight=0;
  w->sent_weather=w->has_minute=0;
 }
 if(!w->size&&now>=w->next_host){
  B value=ambient_host()==c?(B)c->rid:0;
  // A console that was never host needs no message.
  if(value||w->host_told){
   B*b=w->pending;
   b[0]=1;ph(b+1,w->next_id++);ph(b+3,2);b[5]=12;b[6]=value;
   w->size=7;w->extra_kind255=EXTRA_HOST;w->next_host=now+5000;w->host_told=!!value;
   if(record_ambient_host!=c->cid||w->host_value!=value){record_ambient_host=c->cid;record_note("host_sent",c->cid,value);}
   w->host_value=value;
  }
 }
 if(feed.host&&!w->size){
  int n=world_events255(w,w->pending,feed.clock,(H)feed.minute,feed.hold,feed.sky);
  if(n>1){
   w->extra_kind255=EXTRA_WORLD255;w->size=(H)n;
   if(journal&&!(w->shared_sent255%20))
    fprintf(journal,"{\"event\":\"world_extra255\",\"time\":%u,\"clock\":%u,\"weather\":%u,\"batches\":%u,\"acks\":%u}\n",
       timestamp(),(U)feed.clock,(U)!!feed.sky,w->shared_sent255+1,w->shared_ack255);
   w->shared_sent255++;
  }
 }
 if(paired&&!w->size){
  B*b=w->pending;
  int n=world_events255(w,b,!world_natural()||live25.natural.started,(H)(world_seconds(w)/60),
                        !world_rate(),world_selected());
  n=outbound24_append(&w->outbound,c,pc,b,n,&w->next_id);
  if(b[0]){w->size=(H)n;w->pending_pc=pc->cid;w->pending_membership=pc->membership;}
 }
 if(!w->size&&party254&&now>=w->next_extra255){
  w->next_extra255=now+80;
  B*b=w->pending;b[0]=0;
  for(int step=0;step<2&&!w->size;step++){
   int paint=w->paint_turn255^step;
   int n=paint?look_append255(c,b,1,&w->next_id):identity_append255(c,w);
   if(n==1)continue;
   if(n<8||n>WORLD_PENDING_MAX||b[0]!=1)return 0;
   w->extra_kind255=paint?EXTRA_PAINT255:EXTRA_IDENTITY255;
   w->paint_turn255=!paint;w->size=(H)n;
  }
 }
 if(!w->size)return 0;
 copy(out,w->pending,w->size);
 w->packets[w->cursor]=packet_seq;
 w->cursor=(w->cursor+1)&31;
 if(w->count<32)w->count++;
 w->transmitted++;
 return w->size;
}
static void syncworld(void){
 world_settings();world_live_reset();
 Client*pc=member(1),*ps=member(0);
 if(!ps)return;
 World23*w=world_slot(ps);
 w->ready=world_fresh(ps,pc);
 if(!w->ready)return;
 if(!w->started){
  int resume=automatic23.started&&automatic23.session==epoch;
  if(!resume){
   automatic23.session=epoch;automatic23.anchor=now;automatic23.started=1;
  }
  w->started=1;w->start=automatic23.anchor;
  logline(setting23.manual?"world_manual_start":
          resume?"world_auto_resume":"world_auto_start",0,0);
 }
 if(w->config!=setting23.change){
  w->config=setting23.change;w->has_minute=0;w->next_weather=0;
 }
 U weather=world_weather_target(w);
 if(now>=pc->nextworld){
  B b[14];put(b,epoch);b[4]=ps->rid;b[5]=setting23.manual?(setting23.revision?setting23.revision:1):
    (live25.clock||(!pc->clock25&&live25.weather)?live25.revision:0);
  // No synthetic noon before the first natural reading. Weather remains
  // independent even when the PC user has disabled clock following.
  U clock=world_natural()&&!live25.natural.started?0xffffffffU:world_seconds(w);
  put(b+6,clock);put(b+10,weather);
  if(sendmsg19(pc,44,b,sizeof(b))){w->pc_frames++;target258(pc,ps,clock,weather);}
  pc->nextworld=now+150;
 }
 if(journal&&now>=w->report_at){
  fprintf(journal,"{\"event\":\"world23\",\"time\":%u,\"manual\":%u,\"weather_active\":%u,\"weather_rx\":%u,\"weather_rejected\":%u,"
    "\"ps5_host\":%u,\"session_time\":%u,\"session_weather\":%u,\"locked\":%u,"
    "\"weather_alias\":%u,\"weather_endpoint\":%u,\"weather_bad_size\":%u,\"weather_bad_code\":%u,\"weather_bad_blend\":%u,"
    "\"weather_rejected_first\":%u,\"weather_rejected_last\":%u,\"ps5_copies\":%u,\"batch_acks\":%u,\"pc_frames\":%u}\n",
    timestamp(),(U)setting23.manual,(U)!!weather,w->weather_rx,w->ignored,
    (U)(host_id==ps->cid),(U)live25.clock,(U)!!live25.weather,(U)live25.locked,
    w->alias_rx,w->endpoint_rx,w->bad_size,w->bad_code,w->bad_blend,
    w->rejected_first,w->rejected_last,
    w->transmitted,w->acknowledged,w->pc_frames);
  fprintf(journal,"{\"event\":\"world_target258\",\"time\":%u,\"pair\":%d,\"clock_seconds\":%d,\"weather_key\":%u,\"clock_source\":\"%s\",\"weather_source\":\"%s\"}\n",
    timestamp(),active251+1,world_natural()&&!live25.natural.started?-1:(int)world_seconds(w),weather,
    setting23.manual?"file":live25.clock?"command":world_natural()?"pc":"automatic",!weather?"none":setting23.manual?"file":live25.weather?"command":"ps5");
  if(pc->clock25)
   fprintf(journal,"{\"event\":\"clock25\",\"time\":%u,\"natural\":%u,\"samples\":%u,\"behind\":%u,\"ahead\":%u,\"coasting\":%u}\n",
    timestamp(),(U)world_natural(),live25.natural.received,live25.natural.behind,live25.natural.ahead,
    (U)(world_natural()&&live25.natural.started&&now-live25.natural.advanced>1500));
  Outbound24*t=&w->outbound;
  fprintf(journal,"{\"event\":\"outbound24\",\"time\":%u,\"base_batches\":%u,\"base_acks\":%u,\"paint_batches\":%u,\"paint_acks\":%u}\n",
    timestamp(),t->base_batches,t->base_acks,t->paint_batches,t->paint_acks);
  fprintf(journal,"{\"event\":\"outfit254\",\"time\":%u,\"items\":%u,\"matching\":%u,\"rejected\":%u,\"batches\":%u,\"acks\":%u}\n",
    timestamp(),(U)t->local254.count,(U)outfit_match254(t,ps,pc),t->mirror_rejected,t->mirror_batches,t->mirror_acks);
  w->report_at=now+5000;
 }
}
#endif

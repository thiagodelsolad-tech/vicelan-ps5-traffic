#ifndef VICELAN_OUTBOUND24_H
#define VICELAN_OUTBOUND24_H
#include "look23.h"
/*
 * Bounded PC appearance for STATEFIX. No PC-supplied outfit lists, native
 * pointers, ambient selectors, plates or invented RGB. The client transmits
 * a complete native driver layout only. A partial layout can remove slots
 * at the receiving menu (STATEFIX compare/apply at 0xaa75f).
 * Both supported models use their verified pose key. A partial appearance
 * list is unsafe for Jason: the console acknowledged the resource
 * but the player reported a visible bag and no body. Never synthesize a
 * default outfit. A matching console can reuse its own verified live list.
 * Event 10 cache: menu 3ad74, checked at 9bf20. Event 19: 3b01b, 3e8fa.
 * Delivery shares the existing ordered clock stream and its ACK bitmask.
 */
#define JASON251 0xFBF1DAE41545B75DULL
#define LUCIA251 0x6B13B6B43F959856ULL
static int known_actor251(const Client*pc,U64 ped){
 return (ped==JASON251||(ped==LUCIA251&&pc->ride25&&pc->ped2))&&
        (!pc->actor251||pc->actor251==ped);
}
// The cache belongs to one source console and one membership. Only known
// stock sets reach other consoles in the session. No item list reaches PC.
// The v0.7 logs contain counts and folds, not the actual item lists.
enum { MAX_LOCAL_ITEMS254=41 };
typedef struct {
 U console,membership,model;
 U64 at;
 B rid,count,items[8*MAX_LOCAL_ITEMS254];
} LocalOutfit254;
typedef struct {
 U sender,membership,model,paint;
 U sent_model,sent_paint,instance25,layout_count25;
 U layout25[192];
 U64 sample,renew_base,renew_paint,paint_after;
 U base_batches,paint_batches,base_acks,paint_acks;
 B rid,base_inflight,paint_inflight;
 LocalOutfit254 local254;
 U mirror_version,mirror_pending,mirror_batches,mirror_acks,mirror_rejected;
 B mirror_inflight;
} Outbound24;

// Read once, before the first packet. A setting left by earlier builds must
// not silently turn the speculative Jason outfit back on after an upgrade.
enum { AVATAR_POSE_ONLY254=23 };
static U avatar25_profile=AVATAR_POSE_ONLY254;
static U avatar25_read(File*f){
 if(!f)return AVATAR_POSE_ONLY254;
 char value[6]={0},trailing[2]={0};
 if(fscanf(f,"%5s %1s",value,trailing)!=1)return AVATAR_POSE_ONLY254;
 const B*s=(const B*)value;
 if(s[0]==0xef&&s[1]==0xbb&&s[2]==0xbf)s+=3;
 return s[0]=='2'&&(s[1]=='4'||s[1]=='5')&&!s[2]?(U)(20+s[1]-'0'):AVATAR_POSE_ONLY254;
}
static inline void avatar25_startup(void){
 File*f=fopen("ViceLAN-avatar-experimental.txt","r");
 avatar25_profile=avatar25_read(f);
 if(f)fclose(f);
 if(journal)fprintf(journal,"{\"event\":\"avatar25\",\"time\":%u,\"profile\":%u}\n",
                    timestamp(),avatar25_profile);
}

// v0.7 local outfit fold (A3FB3). This is a consistency check, not an
// authenticator. The caller already authenticated and validated the K5/K7.
static U outfit_fold254(const B*p,U count){
 U fold=count;
 for(U i=0;i<count;i++,p+=8){
  U high=rd(p+4);
  fold=((fold<<5)|(fold>>27))^rd(p)^((high<<13)|(high>>19));
 }
 return fold;
}
static int outfit_valid254(U actor,const B*p,U count){
 // No guessed one-item repairs. Both validated Jason variants occur
 // on the two consoles in the 18 December trace. Exclude the transient
 // 41-item set seen for four seconds during a character update.
 if(actor==(U)JASON251&&count==41){
  U fold=outfit_fold254(p,count);
  if(fold!=0x4c371a7cU&&fold!=0xed84566fU)return 0;
 }else if(actor==(U)LUCIA251&&count==40){
  if(outfit_fold254(p,count)!=0x4fe10673U)return 0;
 }else return 0;
 // A plain list or the menu's terminal RVO1 directory. Preserve all bytes
 // of the directory, including resource types and the alignment word.
 for(U i=0;i<count;i++){
  const B*r=p+8*i;
  if(rd(r)==0x52564f31U){
   U keys=rd(r+4);
   if(!i||!keys||keys>6||count-i!=2+(3*keys+1)/2||rd(r+12))return 0;
   if((keys&1)&&rd(p+8*count-4))return 0;
   break;
  }
  if(!rd(r)&&!rd(r+4))return 0;
 }
 return 1;
}
static int outfit_source254(const LocalOutfit254*l,const Client*ps){
 return l->count&&ps&&!ps->pc&&ps->joined&&l->console==ps->cid&&
        l->membership==ps->membership&&l->rid==ps->rid&&l->model==ps->wear_model&&
        now>=l->at&&now-l->at<30000;
}
static void outfit_drop254(Outbound24*t){
 if(!t->local254.count)return;
 zero(&t->local254,sizeof(t->local254));t->mirror_version++;t->renew_base=0;
}
static void outfit_store254(Outbound24*t,Client*ps,const B*d,int n){
 if(avatar25_profile!=AVATAR_POSE_ONLY254||!ps||ps->pc||!ps->joined||
    !ps->rid||ps!=member(0)||n<2||(d[1]&&d[1]!=ps->rid))return;
 LocalOutfit254*l=&t->local254;
 if(n<3||n!=3+8*d[2]||!outfit_valid254(ps->wear_model,d+3,d[2])){
  t->mirror_rejected++;outfit_drop254(t);return;
 }
 if(outfit_source254(l,ps)&&l->count==d[2]&&eq(l->items,d+3,8*d[2])){
  l->at=now;return;
 }
 outfit_drop254(t);
 l->console=ps->cid;l->membership=ps->membership;l->rid=ps->rid;
 l->model=ps->wear_model;l->at=now;l->count=d[2];
 copy(l->items,d+3,8*l->count);
 t->mirror_version++;t->renew_base=0;
}
static int outfit_match254(const Outbound24*t,const Client*ps,const Client*pc){
 const LocalOutfit254*l=&t->local254;
 return avatar25_profile==AVATAR_POSE_ONLY254&&outfit_source254(l,ps)&&
        ps==member(0)&&pc&&pc==member(1)&&pc->joined&&pc->pc&&pc->rid&&
        pc->rid!=ps->rid&&pc->rid==t->rid&&pc->cid==t->sender&&
        pc->membership==t->membership&&
        (pc->actor251==JASON251||pc->actor251==LUCIA251)&&
        (U)pc->actor251==l->model;
}

// 0.7 captures pairs followed by an optional resource array (menu A3EFA).
// The receiver (A3FDF) recognizes the trailer only when it ends exactly at
// count * 8. The last 12-byte key has its own request/apply path (9BDA7,
// 9D2F7). Preserve both the recorded repair pair and the typed request.
// One request uses 4 words of header, 3 of key, and one alignment word.
// This is an inferred base outfit, not a reconstruction of current clothing.
static int avatar25_record(B*o,H id,B rid){
 const U64 base=0x8792206E645FA35EULL;
 const int tagged=avatar25_profile==25;
 ph(o,id);ph(o+2,tagged?43:11);o[4]=10;o[5]=rid;o[6]=tagged?5:1;
 copy(o+7,&base,8);
 if(!tagged)return 15;
 B*r=o+15;
 put(r,0x52564F31U);put(r+4,1);put(r+8,0);put(r+12,0);
 copy(r+16,&base,8);put(r+24,0xFF0F0401U);put(r+28,0);
 return 47;
}

static int outbound25_model(U64 model){
 if(!model)return 0;
 int found=0,exact=0;
 for(U i=0;i<sizeof(models)/sizeof(*models);i++){
  if((U)model==(U)models[i])found++;
  if(model==models[i])exact=1;
 }
 return found==1&&exact;
}
static int outbound24_paint_allowed(U64 model,U part){
 return look_rgb(part)&&outbound25_model(model);
}
// Only trust the joined PC to report its own current vehicle. The server
// cannot look up game slots. Require an exact framed, sorted snapshot from
// the receiver, with the primary present, no duplicates or tag words.
static int layout25_valid(const B*p,int n,U64 model){
 if(n<142+8*4||n>142+192*4||!outbound25_model(model))return 0;
 U primary=rd(p+134),count=rd(p+138),last=0,seen=0;
 if(!primary||count<8||count>192||142+4*count!=(U)n)return 0;
 for(U i=0;i<count;i++){
  U v=rd(p+142+i*4);
  if(!v||v<=last||v==0xffffffffU||(v>>16)==0xfeed)return 0;
  if(look_rgb(v)&&v!=primary)return 0;
  seen+=v==primary;last=v;
 }
 return seen==1;
}
static void layout25_state(Outbound24*t,Client*pc,Client*ps,const B*p,U driver,U instance){
 t->layout_count25=0;t->paint=0;
 if(!p||!instance||!pc->ride25||!driver||t->model!=driver||t->rid!=pc->rid||
    t->sender!=pc->cid||t->membership!=pc->membership||now!=t->sample||
    look_slot(ps)->model==driver||ps->seatmodel==driver)return;
 if(t->instance25!=instance)t->sent_paint=0;
 t->instance25=instance;
 t->layout_count25=rd(p+138);
 for(U i=0;i<t->layout_count25;i++)t->layout25[i]=rd(p+142+i*4);
 t->paint=rd(p+134);
}
static void outbound24_ack(Outbound24*t){
 t->base_acks+=t->base_inflight;t->paint_acks+=t->paint_inflight;
 t->mirror_acks+=t->mirror_inflight;t->mirror_inflight=0;
 t->base_inflight=t->paint_inflight=0;
}
// Maximum extension: 25 clock/weather + 47 base + 21 header + 192 IDs.
_Static_assert(WORLD_PENDING_MAX>=861,"world event buffer too small for appearance");
// Append only when there is *no* previous batch awaiting acknowledgement.
static int outbound24_append(Outbound24*t,Client*ps,Client*pc,B*b,int n,H*next){
 if(!pc||!pc->joined||!pc->pc||!pc->rid||pc->rid!=t->rid||
    t->sender!=pc->cid||t->membership!=pc->membership||
    now<t->sample||now-t->sample>=250)return n;
 if(now>=t->renew_base&&outfit_match254(t,ps,pc)){
  LocalOutfit254*l=&t->local254;
  int bytes=8*l->count;
  if(n<1||n+7+bytes>WORLD_PENDING_MAX)return n;
  ph(b+n,(*next)++);ph(b+n+2,3+bytes);
  b[n+4]=10;b[n+5]=t->rid;b[n+6]=l->count;copy(b+n+7,l->items,bytes);
  b[0]++;t->renew_base=now+10000;t->mirror_batches++;t->mirror_inflight=1;
  t->mirror_pending=t->mirror_version;
  // Keep the 192-item car layout for its own acknowledged batch.
  return n+7+bytes;
 }
 if(pc->actor251==JASON251&&(avatar25_profile==24||avatar25_profile==25)&&now>=t->renew_base){
  n+=avatar25_record(b+n,(*next)++,t->rid);b[0]++;
  t->renew_base=now+10000;t->base_batches++;t->base_inflight=1;
 }
 if(t->paint&&pc->ride25&&t->layout_count25>=8&&t->layout_count25<=192&&now>=t->paint_after&&(now>=t->renew_paint||
    t->model!=t->sent_model||t->paint!=t->sent_paint)){
  U count=t->layout_count25;
  if(n<1||n+21+4*count>WORLD_PENDING_MAX)return n;
  ph(b+n,(*next)++);ph(b+n+2,17+4*count);b[n+4]=19;b[n+5]=t->rid;
  ph(b+n+6,0);b[n+8]=count+3;
  for(U i=0;i<count;i++)put(b+n+9+4*i,t->layout25[i]);
  for(U i=0;i<3;i++)
   put(b+n+9+4*count+4*i,0xfeed5000U+(i<<12)+((t->model>>(12*i))&4095U));
  n+=21+4*count;b[0]++;t->paint_batches++;t->paint_inflight=1;
  t->sent_model=t->model;t->sent_paint=t->paint;
  t->renew_paint=now+20000;t->paint_after=now+500;
 }
 return n;
}
#endif

#ifndef VICELAN_LOOK23_H
#define VICELAN_LOOK23_H
/*
 * STATEFIX 0x13 vehicle look. Called only AFTER channel authentication and
 * K5/K7 body validation. Observe the local driver's vehicle only. Never
 * send plates, dirt or presets. The sender supplies untrusted candidate item IDs
 * to the PC only for a recent, unambiguous driver snapshot. The PC must
 * resolve their slots using the local game. No list is applied on the PC.
 * The sixteen paint1 item/RGB pairs are observed in the older menu diagnostics.
 * They are a cross-version lookup, not a general key-to-colour algorithm.
 */
// Only complete vehicle lists can cross from another lane. The encoder
// rebuilds the model tags from the confirmed driver. Original selectors,
// plate words and dirt values are never stored. Each console acknowledges
// its own stream using the RV ID assigned specifically for that console.
#define VICELAN_GROUP_LOOK255
typedef struct {
 U64 serial,at;
 U model,instance,membership,count,solo;
 B parts[192*4];
} DriverLook255;
typedef struct {
 U64 serial,at;
 U rid,slot;
} LookReceipt255;
static U64 next_look255;
typedef struct {
 DriverLook255 driver;
 LookReceipt255 flight,delivered[16];
 U64 poll_after;
 U cursor,queued,confirmed,cancelled,ignored;
 U cid,session,membership,rid,model,rgb;
 U candidates[192],count25;
 U seen,known,unknown,invalid,unmatched,retry;
 U64 sampled,painted,report_at;
 H last;
 B have;
} Look23;
static Look23 looks23[32];
static void look_reset(Client*c){
 zero(&looks23[c-clients],sizeof(Look23));
}
static Look23*look_slot(Client*c){
 Look23*w=&looks23[c-clients];
 if(w->session!=epoch||w->cid!=c->cid||w->rid!=(U)c->rid||w->membership!=c->membership){
  look_reset(c);w->session=epoch;w->cid=c->cid;w->rid=c->rid;w->membership=c->membership;
 }
 return w;
}
static U look_rgb(U item){
 static const U pairs[][2]={
  {0xb92d25d9U,0x858585},{0xe99c8fa2U,0xc8c8c8},{0x40e49872U,0x34383b},
  {0x8816e209U,0x272b30},{0xd839d454U,0x781616},{0x3faff71eU,0x9e0000},
  {0x8072baceU,0x293851},{0xd25216a1U,0xb4b4b4},{0x07446f7bU,0xd7d7d7},
  {0x7edeed60U,0x1f1f1f},{0xe3c925cdU,0xe05707},{0xcd483452U,0x0d0d0d},
  {0x789c12e4U,0x6d7b8f},{0x28fca27bU,0xbf0606},{0x187d35d3U,0x0f357d},
  {0xde15d170U,0x001329}
 };
 for(U i=0;i<sizeof(pairs)/sizeof(*pairs);i++)
  if(item==pairs[i][0])return pairs[i][1];
 return 0;
}
// A PS5 sends another full list roughly every 20 seconds. A new
// controller, a non-driving state or stale movement retires it earlier.
static void look_store255(Look23*w,U model,U instance,const B*parts,U count){
 DriverLook255*l=&w->driver;
 if(!party254||count<8||count>192){l->serial=0;return;}
 if(l->serial&&l->model==model&&l->instance==instance&&l->count==count&&
    now>=l->at&&now-l->at<25000&&eq(l->parts,parts,count*4)){
  l->at=now;return;
 }
 l->model=model;l->instance=instance;l->count=count;l->at=now;
 copy(l->parts,parts,count*4);
 if(!++next_look255)++next_look255;
 l->serial=next_look255;
}
static void look_console255(Look23*w,U model,const B*d,U matches,U count){
 if(!party254)return;
 B parts[192*4];U n=0;
 if(matches>1||count<8||count>192)goto bad;
 for(U i=0;i<d[4];i++){
  U v=rd(d+5+4*i);
  if((v>>16)==0xfeed)continue;
  if(!v||v==0xffffffffU||n>=count)goto bad;
  // Do not change the order of game-provided look slots.
  for(U j=0;j<n;j++)if(v==rd(parts+j*4))goto bad;
  put(parts+n*4,v);n++;
 }
 if(n!=count)goto bad;
 look_store255(w,model,0,parts,n);
 return;
bad:
 w->driver.serial=0;w->ignored++;
}
// Called only after motion251 has accepted the complete current SXB1
// frame and validated its layout with layout25_valid, for either K43 or
// K50. Never infer parts from an RGB approximation.
static inline void look_pc255(Client*c,const B*p,U driver,U instance){
 if(!party254||!c||!c->pc||!c->joined||!c->rid)return;
 Look23*w=look_slot(c);
 U solo=!!solo251(c);
 if(!driver||!p||!instance||!c->ride25||!c->ped2||!!c->rvhello==solo||!fresh251(c)||
    c->radar_size251!=129||rd(c->radar251+53)!=driver||c->radar251[58]||
    rd(p+62)!=driver||rd(p+106)!=instance||p[9]!=4||p[90]!=255){
  w->driver.serial=0;return;
 }
 if(w->driver.membership!=c->membership||w->driver.solo!=solo)w->driver.serial=0;
 look_store255(w,driver,instance,p+142,rd(p+138));
 w->driver.membership=c->membership;w->driver.solo=solo;
}
static DriverLook255*look_source255(Client*dst,U slot,U rid){
 if(!party254||slot>=16||!dst||!dst->joined||dst->pc||!dst->rid||rid<1||rid>8||
    dst->rid==rid||dst->pair_hint255==rid||slot/2==dst->lane251||
    other_rid251(dst,slot)!=(int)rid)return 0;
 for(U i=0;i<16;i++)if(i!=slot&&dst->extra254[i]==rid)return 0;
 Client*src=slot251(slot);
 if(!fresh251(src)||src->radar_size251<129||src->radar251[58]!=0||
    !(rh(src->radar251)&1)||(rh(src->radar251)&16))return 0;
 DriverLook255*l=&look_slot(src)->driver;
 if(src->pc&&(l->solo!=!!solo251(src)||!!src->rvhello==l->solo||
             !!slot251(slot+1)==l->solo))return 0;
 if(!l->serial||!l->model||now<l->at||now-l->at>=25000||
    l->membership!=src->membership||l->count<8||l->count>192||
    l->model!=rd(src->radar251+53)||(!src->pc&&src->seatmodel!=l->model))return 0;
 if(!src->pc&&(rh(src->radar251)&4096)){
  int offset=129+4*!!(rh(src->radar251)&256);
  if(src->radar_size251<offset+2||(rh(src->radar251+offset)&256))return 0;
 }
 // Never overwrite the receiving console's own driver/passenger vehicle.
 if(dst->seatmodel==l->model||(fresh251(dst)&&dst->radar_size251>=129&&
    (rh(dst->radar251)&1)&&rd(dst->radar251+53)==l->model))return 0;
 return l;
}
static inline int look_stale255(Client*dst){
 LookReceipt255*pending=&look_slot(dst)->flight;
 if(!pending->serial)return 0;
 DriverLook255*l=look_source255(dst,pending->slot,pending->rid);
 return !l||l->serial!=pending->serial;
}
static inline void look_cancel255(Client*dst){
 Look23*w=look_slot(dst);
 if(w->flight.serial){w->cancelled++;w->flight.serial=0;}
}
static inline void look_ack255(Client*dst){
 Look23*w=look_slot(dst);
 if(!w->flight.serial)return;
 if(look_stale255(dst)){look_cancel255(dst);return;}
 w->flight.at=now;w->delivered[w->flight.slot]=w->flight;
 w->confirmed++;w->flight.serial=0;
}
// Exactly one look per otherwise empty reliable batch. Even with 192
// parts the complete frame is <= 790 bytes plus the ordinary pose.
static inline int look_append255(Client*dst,B*b,int n,H*next){
 if(!party254||!dst||!dst->joined||dst->pc||!dst->rid||!dst->fresh||
    now<dst->fresh||now-dst->fresh>=500||!b||!next||n!=1||b[0])return n;
 Look23*w=look_slot(dst);
 if(w->flight.serial||now<w->poll_after)return n;
 w->poll_after=now+50;
 for(U j=0;j<16;j++){
  U slot=(w->cursor+j)%16;
  U rid=other_rid251(dst,slot);
  DriverLook255*l=look_source255(dst,slot,rid);
  if(!l)continue;
  LookReceipt255*previous=w->delivered+slot;
  if(previous->serial==l->serial&&previous->rid==rid&&
     now>=previous->at&&now-previous->at<20000)continue;
  U count=l->count;
  if(n+21+4*count>WORLD_PENDING_MAX)return n;
  ph(b+n,(*next)++);ph(b+n+2,17+4*count);
  b[n+4]=19;b[n+5]=rid;ph(b+n+6,0);b[n+8]=count+3;
  copy(b+n+9,l->parts,4*count);
  for(U i=0;i<3;i++)
   put(b+n+9+4*(count+i),0xfeed5000U+(i<<12)+((l->model>>(i*12))&4095U));
  b[0]=1;w->cursor=(slot+1)%16;
  w->flight=(LookReceipt255){l->serial,now,rid,slot};
  w->queued++;return n+21+4*count;
 }
 return n;
}
static void look_event(Look23*w,H id,const B*d,int size){
 w->seen++;
 if(size<5||d[4]>200||size!=5+4*d[4]){w->invalid++;return;}
 // The native client leaves source blank. Never accept another peer's ID.
 // Nonzero selectors identify ambient vehicles, not this driver's car.
 if((d[1]&&d[1]!=w->rid)||rh(d+2)){w->unmatched++;return;}
 if(w->have&&(id==w->last||(H)(id-w->last)>=0x8000)){
  w->retry++;return;
 }
 U model=0,mask=0,rgb=0,matches=0,items=0;
 for(U i=0;i<d[4];i++){
  U v=rd(d+5+4*i);
  if((v>>16)!=0xfeed){
   if(!v||++items>192){w->invalid++;return;}
   U colour=look_rgb(v);
   if(colour){matches++;rgb=colour;}
   continue;
  }
  U tag=(v>>12)&15,value=v&4095;
  if(tag>7||(mask&(1U<<tag))||(tag==7&&value>255)||
     (tag==4&&value>15)||(tag<4&&((value&63)>36||(value>>6)>36))){
   w->invalid++;return;
  }
  mask|=1U<<tag;
  if(tag>=5)model|=value<<(12*(tag-5));
 }
 // Own-vehicle look: three model words, optionally four plate words + dirt.
 if((mask!=0xe0&&mask!=0xff)||!items||!model){w->invalid++;return;}
 w->last=id;w->have=1;
 if(model!=w->model||now-w->sampled>=500){w->unmatched++;return;}
 U found=0;
 for(U i=0;i<sizeof(models)/sizeof(*models);i++)
  if((U)models[i]==model)found++;
 if(found!=1){w->unmatched++;return;}
 // A new unknown or ambiguous paint invalidates the previous result.
 w->rgb=0;w->count25=0;w->painted=now;
 look_console255(w,model,d,matches,items);
 if(!matches){
  // Only actual item IDs, never the 0xFEED metadata or plate fields.
  for(U i=0;i<d[4];i++){
   U v=rd(d+5+4*i);
   if((v>>16)!=0xfeed)w->candidates[w->count25++]=v;
  }
 }
 if(matches!=1){w->unknown++;return;}
 w->rgb=rgb;w->painted=now;w->known++;
}
static void look_receive(Client*c,const B*p,int extlen,U model32){
 if(!c||!p||c->pc||!c->joined||!c->rid||!eq(p,(const B*)"RVV0",4)||
    rh(p+4)||rd(p+8)!=epoch||(p[6]!=5&&p[6]!=7)||
    extlen<0||extlen>1156||p[7]>1||!!extlen!=p[7])return;
 int count=extlen?p[20]:0;
 if(extlen){
  if(count<1||count>8)return;
  const B*next=p+21;
  int left=extlen-1;
  for(int i=0;i<count;i++){
   if(left<4)return;
   int size=rh(next+2);
   if(!size||size>left-4)return;
   left-=size+4;next+=size+4;
  }
  if(left)return;
 }
 Look23*w=look_slot(c);
 if(p[6]==5){
  if(model32!=w->model||now<w->sampled||now-w->sampled>=500){w->rgb=0;w->count25=0;w->driver.serial=0;}
  w->model=model32;w->sampled=now;
 }
 const B*next=p+20;
 if(count)next++;
 for(int i=0;i<count;i++){
  int size=rh(next+2);
  if(next[4]==0x13)look_event(w,rh(next),next+4,size);
  next+=size+4;
 }
 if(party254&&w->driver.serial)w->driver.membership=c->membership;
 if(journal&&now>=w->report_at&&(w->seen||w->queued||w->ignored)){
  fprintf(journal,"{\"event\":\"look23\",\"time\":%u,\"looks\":%u,\"paint_known\":%u,\"paint_unknown\":%u,\"invalid\":%u,\"unmatched\":%u,\"retry\":%u}\n",
    timestamp(),w->seen,w->known,w->unknown,w->invalid,w->unmatched,w->retry);
  if(party254)fprintf(journal,"{\"event\":\"paint255\",\"time\":%u,\"console_slot\":%u,\"batches\":%u,\"acks\":%u,\"retired\":%u,\"incomplete\":%u}\n",
    timestamp(),(U)c->lane251,w->queued,w->confirmed,w->cancelled,w->ignored);
  w->report_at=now+5000;
 }
}
static U look_candidates25(Client*ps,Client*pc,U model,B*out){
 if(!ps||!pc||!pc->ride25||!pc->joined||!pc->pc||pc->rid==ps->rid||
    !ps->joined||ps->pc||!ps->rid||!model||ps->seatmodel!=model)return 0;
 Look23*w=look_slot(ps);
 if(w->model!=model||!w->count25||w->count25>192||
    now-w->sampled>=500||now-w->painted>=10000)return 0;
 for(U i=0;i<w->count25;i++)put(out+i*4,w->candidates[i]);
 return w->count25;
}
static int look_info(Client*c,U model32,U*rgb){
 if(!rgb)return 0;
 *rgb=0;
 if(!c||c->pc||!c->joined||!c->rid||!model32)return 0;
 Look23*w=look_slot(c);
 if(!w->rgb||model32!=w->model||now-w->sampled>=500||now-w->painted>=10000)return 0;
 *rgb=w->rgb;
 return 1;
}
#endif

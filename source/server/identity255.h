#ifndef VICELAN_IDENTITY255_H
#define VICELAN_IDENTITY255_H
/*
 * Active LAN membership only. A model key selects the body, while the
 * v0.7 menu also expects an outfit for that recipient-local RV actor.
 * Carry only a complete recognized stock set, never live PC component
 * values, opaque custom lists, an entity handle, or a stale slot.
 * Queued look events use the same receive-stream IDs as time/weather.
 */
static int stock_source255(Client*c,U model){
 if(!c||!c->joined||c->pc||!c->rid||!c->fresh||now<c->fresh||now-c->fresh>=500)return 0;
 const LocalOutfit254*l=&world_slot(c)->outbound.local254;
 return l->model==model&&outfit_source254(l,c);
}
static Client*stock_for255(Client*dst,Client*actor,U model){
 // A console speaks for its own appearance. Never substitute someone
 // else's list for a malformed report from that console.
 if(!actor->pc)return stock_source255(actor,model)?actor:0;
 // PC components have a different format. Prefer a known complete set
 // already on the receiving console, then the PC's mate, then a live
 // console in the same LAN session with precisely this protagonist.
 if(stock_source255(dst,model))return dst;
 Client*mate=slot251(actor->lane251*2+1);
 if(stock_source255(mate,model))return mate;
 EACH(other)if(stock_source255(other,model))return other;
 return 0;
}
static Client*identity_select255(Client*dst,int slot,IdentityKey255*key){
 if(!party254||avatar25_profile!=AVATAR_POSE_ONLY254||slot<0||slot>=group251||
    !dst->joined||dst->pc||!dst->rid||dst->lane251!=active251)return 0;
 Client*actor=slot251(slot);
 if(!actor||!actor->rid||actor==dst)return 0;
 int primary=actor->lane251==dst->lane251;
 int rid=primary?actor->rid:other_rid251(dst,slot);
 if(rid<1||rid>8||rid==dst->rid)return 0;
 U model;
 if(primary){
  // The paired renderer already handles two equal models locally.
  // Leave mismatched models to this stock-set path.
  Outbound24*t=&world_slot(dst)->outbound;
  if(!actor->pc||actor!=member(1)||!actor->rvhello||t->sender!=actor->cid||
     t->membership!=actor->membership||t->rid!=actor->rid||now<t->sample||
     now-t->sample>=250||outfit_match254(t,dst,actor))return 0;
  model=(U)actor->actor251;
 }else{
  if(!fresh251(actor)||actor->radar_size251<53)return 0;
  model=rd(actor->radar251+43);
  if(model!=(actor->pc?(U)actor->actor251:actor->wear_model))return 0;
 }
 if(model!=(U)JASON251&&model!=(U)LUCIA251)return 0;
 Client*origin=stock_for255(dst,actor,model);
 if(!origin)return 0;
 const Outbound24*o=&world_slot(origin)->outbound;
 *key=(IdentityKey255){.slot=(U)slot,.cid=actor->cid,.member=actor->membership,
                    .rid=(U)rid,.model=model,.origin=origin->cid,
                    .source=origin->membership,.version=o->mirror_version};
 return origin;
}
static int same_identity255(const IdentityKey255*a,const IdentityKey255*b){
 return a->slot==b->slot&&a->cid==b->cid&&a->member==b->member&&
        a->rid==b->rid&&a->model==b->model&&a->origin==b->origin&&
        a->source==b->source&&a->version==b->version;
}
static int identity_stale255(Client*dst,World23*w){
 IdentityKey255 check;
 return !identity_select255(dst,w->sending255.slot,&check)||!same_identity255(&check,&w->sending255);
}
static int identity_append255(Client*dst,World23*w){
 for(int i=0;i<group251;i++){
  int slot=(i+w->next_actor255)%group251;
  IdentityKey255 key;
  Client*origin=identity_select255(dst,slot,&key);
  if(!origin)continue;
  if(now<w->refresh255[slot]&&same_identity255(&key,&w->delivered255[slot]))continue;
  const LocalOutfit254*l=&world_slot(origin)->outbound.local254;
  int bytes=8*l->count;
  B*b=w->pending;
  b[0]=1;ph(b+1,w->next_id++);ph(b+3,3+bytes);
  b[5]=10;b[6]=(B)key.rid;b[7]=l->count;copy(b+8,l->items,bytes);
  w->next_actor255=(slot+1)%group251;
  w->sending255=key;
  w->sent_actor255++;
  return 8+bytes;
 }
 return 1;
}
static void identity_ack255(World23*w){
 U slot=w->sending255.slot;
 w->delivered255[slot]=w->sending255;
 w->refresh255[slot]=now+10000;
 w->ack_actor255++;
}
static void identity_report255(Client*c,World23*w){
 if(!journal||now<w->report_actor255)return;
 fprintf(journal,"{\"event\":\"identity255\",\"time\":%u,\"lane\":%u,\"model\":%u,"
         "\"items\":%u,\"rejected\":%u,\"group_sent\":%u,\"group_ack\":%u,\"retired\":%u}\n",
         timestamp(),(U)c->lane251,c->wear_model,
         (U)(outfit_source254(&w->outbound.local254,c)?w->outbound.local254.count:0),
         w->outbound.mirror_rejected,w->sent_actor255,w->ack_actor255,w->retired255);
 w->report_actor255=now+5000;
}
#endif

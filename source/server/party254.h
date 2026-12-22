#ifndef VICELAN_PARTY254
#define VICELAN_PARTY254
/*
 * No address file in automatic mode. A source must already have passed
 * allowed(), endpoint, MAC and replay checks before it can request a cell.
 * A HELLO, preflight or malformed K28 never reserves a seat. One endpoint
 * per LAN IP, including a client on the PC hosting the server.
 */
static int party_lane254(Client*c,U ip,int role){
 int count=0,candidate=-1,empty=-1;
 U oldest=~0U;
 EACH(other)if(other->joined){
  count++;
  if(addrip(&other->addr)==ip){
   if(other->pc!=role||other->cid>c->cid)return 13;
   // Same-IP rejoin is a replacement, including when all seats are full.
   active251=other->lane251;
   c->lane251=active251;
   return 0;
  }
 }
 if(count>=capacity251)return 14;
 for(int lane=0;lane<8;lane++){
  Client*existing=slot251(2*lane+!role);
  if(existing)continue;
  Client*mate=slot251(2*lane+role);
  if(!mate){
   if(empty<0)empty=lane;
  }else if(mate->cid<oldest){
   candidate=lane;oldest=mate->cid;
  }
 }
 if(candidate<0)candidate=empty;
 if(candidate<0)return 14;
 active251=candidate;
 c->lane251=candidate;
 return 0;
}
static void release254(const Client*c){
 if(!party254||!c->joined)return;
 // Hold only a presentation ID for a returning device. The cryptographic
 // credentials, movement stream, seat claims and slot are all replaced.
 EACH(v)if(v->joined&&!v->pc&&v!=c)for(int r=1;r<=8;r++)
  if(v->remote_ip255[r]==addrip(&c->addr)&&v->remote_pc255[r]==c->pc)
   v->hold_until255[r]=now+30000;
 U*pin=c->pc?&pcip:&psip;
 if(*pin==addrip(&c->addr))*pin=0;
}
static void solo_id254(Client*c){
 c->rid=1;c->rvlen=4;copy(c->rvname,"PC-",3);c->rvname[3]='1'+c->lane251;
}
// A console can keep a local body alive across several welcome packets.
// Slot numbers are not stable identities: in particular an extra PC can
// leave, change lanes and rejoin as this same console's primary partner.
// First protect every live mapping. Then honour short rejoin reservations.
// Authoritative ownership, DH keys, vehicle state and CIDs never use this cache.
static void remember255(Client*v,int rid,Client*x){
 v->remote_ip255[rid]=addrip(&x->addr);
 v->remote_pc255[rid]=(B)x->pc;
 v->hold_until255[rid]=0;
}
static void remap254(void){
 EACH(v)if(v->joined&&!v->pc){
  int base=2*v->lane251;
  Client*pc=slot251(base);
  U taken=1U<<(v->rid?v->rid:1);
  zero(v->extra254,sizeof(v->extra254));
  v->pair_hint255=0;
  if(pc&&pc->rid){
   taken|=1U<<pc->rid;
   v->pair_hint255=pc->rid;
   remember255(v,pc->rid,pc);
  }else if(pc&&!v->rid){
   // Whichever side completes RV enrollment first takes ID 1.
   taken|=6;
  }
  for(int r=1;r<=8;r++){
   if(!v->remote_ip255[r])continue;
   if(v->hold_until255[r]&&now>=v->hold_until255[r]){
    v->remote_ip255[r]=0;v->hold_until255[r]=0;continue;
   }
   if(taken&(1U<<r))continue;
   EACH(x)if(x->joined&&x!=v&&x->pc==v->remote_pc255[r]&&addrip(&x->addr)==v->remote_ip255[r]){
    int slot=2*x->lane251+!x->pc;
    if(slot==base){
     if(!v->rid||v->pair_hint255)break;
     v->pair_hint255=(B)r;
    }else{
     if(v->extra254[slot])break;
     v->extra254[slot]=(B)r;
    }
    taken|=1U<<r;
    remember255(v,r,x);
    break;
   }
  }
  for(int i=-1;i<16;i++){
   int slot=i<0?base:i;
   if(i<0){if(!v->rid||!pc||v->pair_hint255)continue;}
   else if(i/2==v->lane251||v->extra254[i])continue;
   Client*x=slot251(slot);if(!x)continue;
   int found=0;
   // Prefer unused IDs. When all seven places are occupied, live members
   // take precedence over the temporary reservations of departed players.
   for(int pass=0;pass<2&&!found;pass++)for(int j=0;j<8;j++){
    int r=i<0?j+1:1+(j+2)%8;
    if((taken&(1U<<r))||(!pass&&v->hold_until255[r]))continue;
    found=r;break;
   }
   if(!found)continue;
   if(i<0)v->pair_hint255=(B)found;
   else v->extra254[i]=(B)found;
   remember255(v,found,x);taken|=1U<<found;
  }
 }
}
/* A lane transition changes mode between K50 and paired RV/K43. No
 * movement sequence, snapshot clock or authority from the last partner
 * is allowed to make a new pair look stale. Peers on other lanes stay put. */
static void transition254(void){
 if(!party254)return;
 Client*pc=member(1);
 if(pc){
  pc->lasttx=pc->snapshot=0;pc->hasseq=pc->announced=0;
  pc->rvhello=0;pc->modeq254=pc->high;
  if(solo251(pc))solo_id254(pc);
 }
 remap254();
}
#endif

#ifndef VICELAN_EVENTS23
#define VICELAN_EVENTS23
// Statistics come only from the authenticated joined PS5. Log sizes per
// event, never packet contents. Unknown types have no gameplay authority.
typedef struct {
 U total,reported,small,large;
} Ev23;
static Ev23 lane23[256];
static void event_stats(void){
 if(!journal)return;
 for(U i=0;i<256;i++){
  Ev23*t=lane23+i;
  if(t->total==t->reported)continue;
  fprintf(journal,"{\"event\":\"rv_event23\",\"time\":%u,\"kind\":%u,\"count\":%u,\"min_bytes\":%u,\"max_bytes\":%u}\n",
    timestamp(),i,t->total,t->small,t->large);
  t->reported=t->total;
 }
}
// Re-use the validated prefix. A clothing list is recognized only for
// the authenticated source. Do not copy lists into the PC game.
static void capture23(Client*c,const B*p,int length){
 if(c->pc||!c->joined||!c->rid||rd(p+8)!=epoch||(p[6]!=5&&p[6]!=7))return;
 Outbound24*tx=&world_slot(c)->outbound;
 if(!outfit_source254(&tx->local254,c))outfit_drop254(tx);
 if(length<1||length>1156||p[7]!=1)return;
 int remaining=length-1;const B*d=p+21;
 for(int i=0;i<p[20]&&i<8;i++){
  if(remaining<4)return;
  int n=rh(d+2);H id=rh(d);
  if(n<1||n>remaining-4)return;
  d+=4;remaining-=4+n;
  Ev23*t=lane23+d[0];
  if(!t->total||t->small>(U)n)t->small=n;
  if(t->large<(U)n)t->large=n;
  t->total++;
  // K5 carries the source model itself. Only use K7 for a current K5.
  if(d[0]==10&&(!c->wear_at||(id!=c->wear_id&&(H)(id-c->wear_id)<0x8000))&&
     (p[6]==5||(c->fresh&&now>=c->fresh&&now-c->fresh<500)))
   outfit_store254(tx,c,d,n);
  if(d[0]==10&&n>=11&&(!d[1]||d[1]==c->rid)&&d[2]&&d[2]<=64&&n==3+8*d[2]&&
     (!c->wear_at||(id!=c->wear_id&&(H)(id-c->wear_id)<0x8000))){
   c->wear_id=id;c->wear_count=d[2];c->wear_at=now;
  }
  d+=n;
 }
}
static void appearance23(Client*ps,Client*pc,U model){
 if(!pc||!pc->delivery.enabled||!pc->rid||pc->nextlook>now)return;
 U rgb=0;
 int known=look_info(ps,model,&rgb);
 B b[20+192*4]={0};
 U count=known?0:look_candidates25(ps,pc,model,b+20);
 copy(b,count?"AV25":"AV23",4);put(b+4,epoch);b[8]=ps->rid;b[11]=count;
 b[9]=known;b[10]=ps->wear_at&&now-ps->wear_at<30000?ps->wear_count:0;
 put(b+12,model);put(b+16,rgb);
 if(sendmsg19(pc,46,b,20+4*count))pc->nextlook=now+500;
}
#endif

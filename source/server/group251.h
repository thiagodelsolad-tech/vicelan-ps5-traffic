#ifndef VICELAN_GROUP251
#define VICELAN_GROUP251
/*
 * The server uses automatic admission on the selected private LAN.
 * Earlier loopback tests can opt into a fixed list. Keep the address-pinned
 * roster, seat authority and world controls inside each PC/console pair.
 * A second, authenticated roster has IDs only. The PC may display recent
 * read-only radar positions from other pairs, never seat or actor actions.
 * All network dispatch is single-threaded. active251 identifies the currently
 * dispatched pair. Only group-wide routines cross pairs.
 *
 * 4 PC1 PS5-A PC2 PS5-B       (four configured devices)
 * 8 PC1 PS5-A ... PC8 PS5-H   (2..8 devices, '-' in unused cells)
 * Either device can have a row of its own. A lone PC uses k50.
 */
static U group_revision251=1;
static U64 next_radar251;
static U radar_sent251,chat_sent251,extra_sent251;
static U generation251;

static int config251(File*f){
 if(!f)return 1;
 char text[16]={0},num[4]={0};
 int n=fscanf(f,"%3s",num);
 if(n!=1||(num[0]!='4'&&num[0]!='8')||num[1])return 0;
 int cells=num[0]=='4'?4:16,count=0;
 U addr[16]={0};
 for(int i=0;i<cells;i++){
  // Read at most 15 characters, then verify the whole field was consumed.
  char token[17]={0};
  if(fscanf(f,"%16s",token)!=1||token[15])return 0;
  if(cells==16&&token[0]=='-'&&!token[1])continue;
  addr[i]=parse(token,testing);
  if(!addr[i]||!allowed(addr[i]))return 0;
  for(int j=0;j<i;j++)if(addr[j]==addr[i])return 0;
  count++;
 }
 if(count<2||count>8||fscanf(f,"%1s",text)==1)return 0;
 for(int i=0;i<cells/2;i++){
  paired251[i].gaming=addr[2*i];
  paired251[i].console=addr[2*i+1];
  paired251[i].revision=1;
 }
 group251=cells;capacity251=count;
 return 1;
}
static int startup251(void){
 if(party254){
  group251=16;capacity251=8;
  for(int i=0;i<8;i++)paired251[i].revision=1;
  return 1;
 }
 File*f=fopen("ViceLAN-group.txt","r");
 int ok=config251(f);
 if(f)fclose(f);
 if(!ok){
  printf("Invalid ViceLAN-group.txt. Check device addresses and pair assignments.\n");
  return 0;
 }
 return 1;
}
static int select251(U ip){
 active251=0;
 if(party254||!group251)return 1;
 for(int i=0;i<group251/2;i++)if(ip&&(ip==paired251[i].gaming||ip==paired251[i].console)){
  active251=i;return 1;
 }
 return 0;
}
static int solo251(const Client*c){
 return group251&&c->pc&&c->lane251<8&&!paired251[c->lane251].console;
}
static Client*slot251(int id){
 EACH(c)if(c->joined&&2*c->lane251+!c->pc==id)return c;
 return 0;
}
#include "party254.h"
static void roster251(Client*c){
 if(!group251||!c->joined||!c->pc||!c->ped2)return;
 B b[40]={0};put(b,SID);ph(b+4,group_revision251);ph(b+6,c->cid);
 for(int i=0;i<group251;i++){
  Client*x=slot251(i);if(x)ph(b+8+2*i,x->cid);
 }
 sendmsg19(c,48,b,8+2*group251);
}
static void change251(void){
 if(!group251)return;
 group_revision251=group_revision251%65535+1;
 EACH(c)if(c->joined){
  if(!party254||c->lane251==active251)c->radar_size251=0;
  zero(c->sent251,sizeof(c->sent251));
  zero(c->last_radar255,sizeof(c->last_radar255));
  zero(c->next_radar255,sizeof(c->next_radar255));
  roster251(c);
 }
}
static int valid_group251(const B*data,int n);
static void save251(Client*c,const B*data,int n){
 if(!group251||!c->rid||!c->joined)return;
 c->radar_size251=0;
 if(n<53||n>139||!valid_group251(data,n))return;
 copy(c->radar251,data,n);
 c->radar_size251=n;c->radar_at251=now;
 generation251=generation251%0xffffffffU+1;
 c->sample251=generation251;
}
static int fresh251(Client*c){
 return c&&c->joined&&c->rid&&c->radar_size251&&now>=c->radar_at251&&now-c->radar_at251<500;
}
static void radar251(void){
 if(!group251||now<next_radar251)return;
 next_radar251=now+(party254?20:200);
 EACH(c)if(c->joined&&c->pc&&c->ped2){
  B b[10+139]={0};put(b,SID);ph(b+4,group_revision251);ph(b+6,c->cid);
  EACH(other)if(other->lane251!=c->lane251&&fresh251(other)){
   int slot=2*other->lane251+!other->pc;
   if(party254&&(now<c->next_radar255[slot]||other->sample251==c->last_radar255[slot]))continue;
   ph(b+8,other->cid);
   copy(b+10,other->radar251,other->radar_size251);
   if(sendmsg19(c,49,b,10+other->radar_size251)){
    radar_sent251++;
    c->last_radar255[slot]=other->sample251;
    c->next_radar255[slot]=now+((other->radar251[0]&1)?40:60);
   }
  }
 }
}
static int chat251(Client*sender,const B*payload){
 int sent_count=0;
 EACH(d)if(d->joined&&sender!=d)
  sent_count+=sendmsg19(d,0x27,payload,196);
 chat_sent251+=sent_count;
 // Partial UDP delivery must not cause duplicates on retry.
 return sent_count>0;
}
// Remote RV identifiers are recipient-local, stable even when a member
// leaves. A paired receiver reserves RIDs 1 and 2. A console with no PC
// reserves just its own RID 1. Count configured occupants, not online ones.
static int other_rid251(Client*c,int id){
 if(id<0||id>=16||id/2==c->lane251)return 0;
 if(party254)return c->extra254[id];
 int rid=paired251[c->lane251].gaming?3:2;
 for(int i=0;i<id;i++)if(i/2!=c->lane251)
  rid+=!!((i&1)?paired251[i/2].console:paired251[i/2].gaming);
 return rid<=8?rid:0;
}
static int names251(Client*c,B*b,int n){
 if(!group251||c->pc)return n;
 for(int i=0;i<group251;i++){
  int rid=other_rid251(c,i);
  if(!rid)continue;
  Client*other=slot251(i);
  if(!other||!other->rid||b[10]>=7)continue;
  int len=other->pc?4:other->rvlen;
  if(len<1||len>24)continue;
  b[10]++;b[n++]=rid;b[n++]=len;
  if(other->pc){copy(b+n,"PC-",3);b[n+3]='1'+other->lane251;}
  else copy(b+n,other->rvname,len);
  n+=len;
 }
 return n;
}
// Add complete visual rows only. Never truncate the reliable prefix, a
// paired movement or a vehicle. Overflow is handled by a separate K6.
static int append251(Client*c,B*b,int n,int cap,U*bits){
 if(!group251||c->pc||!c->rid||n<9||cap<n||now<c->next_extra251)return n;
 for(int k=0;k<group251;k++){
  int i=(c->cursor251+k)%group251;
  int rid=other_rid251(c,i);
  if(!rid)continue;
  Client*other=slot251(i);
  if(!fresh251(other)||c->sent251[i]==other->sample251)continue;
  if(n+3+other->radar_size251>cap||b[8]>=7)continue;
  b[8]++;b[n++]=rid;ph(b+n,0);n+=2;
  copy(b+n,other->radar251,other->radar_size251);n+=other->radar_size251;
  *bits|=1U<<i;
 }
 return n;
}
static void sent251(Client*c,U bits){
 if(!bits)return;
 for(int i=0;i<group251;i++)if(bits&(1U<<i)){
  Client*other=slot251(i);
  if(other)c->sent251[i]=other->sample251;
  extra_sent251++;
 }
 c->cursor251=(c->cursor251+1)%group251;
 c->next_extra251=now+50;
}
#endif

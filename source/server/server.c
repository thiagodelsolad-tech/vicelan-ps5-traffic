#include "channel.h"
#include "models.h"
#include "air253.h"
#include "outbound_road257.h"
#ifdef WIN
typedef U64 Socket;
typedef void File;
typedef struct {H sin_family,sin_port;U sin_addr;B zero[8];} Addr;
#define IMPORT(t,f,...) extern __attribute__((visibility("hidden"))) t (*f)(__VA_ARGS__)
IMPORT(int,printf,const char*,...);
IMPORT(int,scanf,const char*,...);
IMPORT(int,sprintf,char*,const char*,...);
IMPORT(File*,fopen,const char*,const char*);
IMPORT(int,fprintf,File*,const char*,...);
IMPORT(int,fscanf,File*,const char*,...);
IMPORT(int,fclose,File*);
IMPORT(int,fflush,File*);
IMPORT(double,sin,double);
IMPORT(double,cos,double);
IMPORT(U64,GetTickCount64,void);
IMPORT(void,ExitProcess,U);
IMPORT(void,Sleep,U);
IMPORT(int,WSAStartup,H,void*);
IMPORT(int,WSAGetLastError,void);
IMPORT(U,GetFileAttributesA,const char*);
IMPORT(Socket,socket,int,int,int);
IMPORT(int,bind,Socket,const Addr*,int);
IMPORT(int,setsockopt,Socket,int,int,void*,int);
IMPORT(int,sendto,Socket,const B*,int,int,const Addr*,int);
IMPORT(int,recvfrom,Socket,B*,int,int,Addr*,int*);
IMPORT(int,BCryptGenRandom,void*,B*,U,U);
IMPORT(U64,_time64,void*);
static U64 ms(void){return GetTickCount64();}
static U timestamp(void){return (U)_time64(0);}
#else
#include <stdio.h>
#include <math.h>
#include <time.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/random.h>
#include <sys/stat.h>
typedef int Socket;
typedef FILE File;
typedef struct sockaddr_in Addr;
static U64 ms(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return 1000ULL*t.tv_sec+t.tv_nsec/1000000;}
static U timestamp(void){return time(0);}
#endif
static U addrip(const Addr*a){U ip;copy(&ip,&a->sin_addr,4);return ip;}
#include "adapters.h"
static U parse(const char*s,int loop){
 U a=0;
 for(int i=0;i<4;i++){
  int d=0,n=0;
  while(*s>='0'&&*s<='9'){d=10*d+*s++-'0';if(++n>3)return 0;}
  if(!n||d>255||(i<3?*s++!='.':*s!=0))return 0;
  a|=(U)d<<(8*i);
 }
 U x=a&255,y=(a>>8)&255;
 return (loop?x==127:(x==10||(x==172&&y>=16&&y<=31)||(x==192&&y==168)))?a:0;
}
#ifndef WIN
static U ask(const char*label){char buf[64];printf("%s IPv4: ",label);fflush(0);return scanf("%63s",buf)==1?parse(buf,0):0;}
#endif
// Per PC membership only. The diagnostic lane is negotiated by a joined PC.
// It counts the server UDP send result, never a PS5 rendering acknowledgement.
typedef struct {
 U input,forwarded,drivers,shortcar,fullcar,offset,driver_skipped,over_range,stale,fail;
 U entries,pongs;
 int enabled;
} Delivery;
typedef struct {
 Delivery delivery;
 Addr addr; B pub[32],keys[64],peer[32],name[24],rvname[24];
 U cid,tx,high,lastseq,membership,stateq,rvhello,modeq254;U64 nextworld,mask,seen,fresh,pump,lasttx,tick;
 int joined,pc,rid,rvlen,rvseq,hasseq,announced,retries;
 U64 nextwelcome,snapshot,tick_at;
 H stateack;
 B profile[5];
 U profileq,seatmodel,wear_model;
 B driverpose[129],wear_count,ride25,clock25,ped2;
 U64 actor251,resume258;B kind258;
 B extra254[16],lane251,radar_size251,radar251[139];
 // Recipient-local visual identity. No credentials or state survive Leave.
 U remote_ip255[9];B remote_pc255[9],pair_hint255;
 U64 hold_until255[9];U last_radar255[16];U64 next_radar255[16];
 U64 radar_at251,next_extra251;
 U sent251[16],sample251,cursor251;
 H wear_id;
 U64 wear_at,nextlook;
 double pos[3];
} Client;
static Client clients[32];
static Socket sock;
static File *journal;
static int log_requested258;
#define LOG_FLAG258 "ViceLAN-Server-Logs.on"
/* A regular flag file beside the launcher opts in for the next run. Do
 * not follow links, read its contents or create an empty log by default.
 * Only the Linux fixture binary accepts an explicit log path. */
static int want_log258(void){
#ifdef WIN
 U attr=GetFileAttributesA(LOG_FLAG258);
 return attr!=0xffffffffU&&!(attr&(0x10U|0x400U));
#else
 struct stat info;
 return lstat(LOG_FLAG258,&info)==0&&S_ISREG(info.st_mode);
#endif
}
static void open_log258(const char*path,int explicit_log){
 log_requested258=explicit_log||want_log258();
 journal=log_requested258&&path&&*path?fopen(path,"a"):0;
}
static const char* log_label258(void){
 return journal?"Local log ON":log_requested258?"Local log OFF (could not open file)":"Local log OFF";
}
static U epoch,serial,received,sent,cars;
static int active251,group251,capacity251,party254;
typedef struct {U revision,gaming,console,owner,generation;} Pair251;
static Pair251 paired251[8]={{.revision=1}};
#define rev (paired251[active251].revision)
#define pcip (paired251[active251].gaming)
#define psip (paired251[active251].console)
#define host_id (paired251[active251].owner)
#define host_generation (paired251[active251].generation)
static U64 now,stats;
static U late,pc_input,unsupported,sendfail;
static U fast_sent,fast_passengers,fast_lag,fast_refused;
static U held_driver25,held_passenger25,history25,lag_denied25,pause_renewals25;
static B used[4096][32];
static int mode=2;
#define SID 0x4c414e01U
#define EACH(c) for(Client*c=clients;c<clients+32;c++)
static Client* member(int pc){EACH(x)if(x->joined&&x->lane251==active251&&x->pc==pc)return x;return 0;}
// Fixed-size summaries only. Never record addresses, names or payloads.
typedef struct {U total,reported,min,max,role,kind;} Summary;
static Summary outer[2][2],unknown[8],observed23[2][256];
static U overflow,reported_overflow,tick_clamped;
static U rx_short,rx_full,tx_short,tx_full,driver_skipped,driver_projected,driver_centre;
static U probe_first,probe_second,probe_other;
static void observe_kind(int pc,int outer_kind,U kind,U size){
 Summary *row=0;
 if(outer_kind)row=&outer[pc][kind==40];
 else for(U i=0;i<sizeof(unknown)/sizeof(*unknown);i++){
  Summary*t=&unknown[i];
  if(!t->total||(t->role==(U)pc&&t->kind==kind)){row=t;break;}
 }
 if(!row){overflow++;return;}
 if(!row->total||size<row->min)row->min=size;
 if(size>row->max)row->max=size;
 row->total++;row->kind=kind;row->role=pc;
}
static void report_kind(Summary*t,const char*lane){
 if(!journal||t->total==t->reported)return;
 fprintf(journal,"{\"event\":\"protocol_summary\",\"time\":%u,\"lane\":\"%s\",\"pc\":%u,\"kind\":%u,\"count\":%u,\"min_bytes\":%u,\"max_bytes\":%u}\n",timestamp(),lane,t->role,t->kind,t->total,t->min,t->max);
 t->reported=t->total;
}
// Incoming header and shape counters only, never raw extensions or identities.
// The console's nonzero fields do not establish that it displayed anything.
static U ps5_rv_frames,ps5_rv_reported,ps5_ack_nonzero,ps5_word16_nonzero,ps5_ping8;
static U ps5_ext_packets,ps5_ext_total,ps5_ext_min,ps5_ext_max;
static void observe_ps5(const B*p,U count,U lo,U hi){
 ps5_rv_frames++;
 if(rh(p+14))ps5_ack_nonzero++;
 if(rd(p+16))ps5_word16_nonzero++;
 if(p[6]==7)ps5_ping8++;
 if(!count)return;
 if(!ps5_ext_total||lo<ps5_ext_min)ps5_ext_min=lo;
 if(hi>ps5_ext_max)ps5_ext_max=hi;
 ps5_ext_packets++;ps5_ext_total+=count;
}
static void report_protocol(void){
 if(!journal)return;
 if(ps5_rv_frames!=ps5_rv_reported){
  fprintf(journal,"{\"event\":\"rv_ps5_header\",\"time\":%u,\"frames\":%u,\"ack_nonzero\":%u,\"word16_nonzero\":%u,\"ping8\":%u,\"ext_packets\":%u,\"ext_count\":%u,\"ext_min_bytes\":%u,\"ext_max_bytes\":%u}\n",timestamp(),ps5_rv_frames,ps5_ack_nonzero,ps5_word16_nonzero,ps5_ping8,ps5_ext_packets,ps5_ext_total,ps5_ext_min,ps5_ext_max);
  ps5_rv_reported=ps5_rv_frames;
 }
 for(int i=0;i<2;i++)for(int j=0;j<256;j++)report_kind(&observed23[i][j],"authenticated");
 for(int i=0;i<2;i++)for(int j=0;j<2;j++)report_kind(&outer[i][j],"outer");
 for(U i=0;i<sizeof(unknown)/sizeof(*unknown);i++)report_kind(&unknown[i],"unknown_rv");
 if(overflow!=reported_overflow){
  fprintf(journal,"{\"event\":\"unknown_rv_overflow\",\"time\":%u,\"count\":%u}\n",timestamp(),overflow);
  reported_overflow=overflow;
 }
}
static U chat_forwarded[2],chat_rejected[2],chat_duplicates[2],clock_pongs,entries,profiles,passengers;
static void event_stats(void);
static void logline(const char*event,U cid,U size){
 int n=0;EACH(x)if(x->joined)n++;
 if(journal){
  if(event[0]=='t'||event[0]=='l'||event[0]=='e')report_protocol();
  if(event[0]=='t'||event[0]=='l'||event[0]=='e'){
   event_stats();
   fprintf(journal,"{\"event\":\"ride25\",\"time\":%u,\"held_driver\":%u,\"held_passenger\":%u,\"turn_matches\":%u,\"lag_denied\":%u,\"pause_renewals\":%u}\n",timestamp(),held_driver25,held_passenger25,history25,lag_denied25,pause_renewals25);
   fprintf(journal,"{\"event\":\"ride24\",\"time\":%u,\"fast_drivers\":%u,\"fast_passengers\":%u,\"lag_matches\":%u,\"speed_rejected\":%u}\n",timestamp(),fast_sent,fast_passengers,fast_lag,fast_refused);
   fprintf(journal,"{\"event\":\"native23\",\"time\":%u,\"pongs\":%u,\"entering\":%u,\"profiles\":%u,\"passengers\":%u,\"chat_pc_ps5\":%u,\"chat_ps5_pc\":%u,\"chat_rejected\":%u,\"chat_duplicate\":%u}\n",timestamp(),clock_pongs,entries,profiles,passengers,chat_forwarded[1],chat_forwarded[0],chat_rejected[0]+chat_rejected[1],chat_duplicates[0]+chat_duplicates[1]);
   fprintf(journal,"{\"event\":\"vehicle_lanes\",\"time\":%u,\"ps5_129\":%u,\"ps5_133\":%u,\"to_ps5_129\":%u,\"to_ps5_133\":%u,\"driver_skipped\":%u,\"seat_offset\":%u,\"centre\":%u,\"probe_sid_first\":%u,\"probe_sid_second\":%u,\"probe_other\":%u}\n",timestamp(),rx_short,rx_full,tx_short,tx_full,driver_skipped,driver_projected,driver_centre,probe_first,probe_second,probe_other);
  }
  fprintf(journal,"{\"event\":\"%s\",\"time\":%u,\"cid\":%u,\"bytes\":%u,\"members\":%d,\"ps5_rx\":%u,\"pc_forwarded\":%u,\"drivers\":%u}\n",event,timestamp(),cid,size,n,received,sent,cars);
  if(event[0]=='t')fprintf(journal,"{\"event\":\"diagnostics\",\"time\":%u,\"late\":%u,\"pc_input\":%u,\"pc_not_forwarded\":%u,\"send_fail\":%u,\"unsupported\":%u,\"pc_joined\":%d,\"ps5_joined\":%d,\"tick_clamped\":%u}\n",timestamp(),late,pc_input,pc_input-sent,sendfail,unsupported,!!member(1),!!member(0),tick_clamped);
  if(event[0]!='h')fflush(journal);
 }
}
#ifdef WIN
static void net_error258(U);
#endif
static int sendmsg19(Client*c,int kind,const B*body,int len){
 B p[1200];if(len<0||len>1176||c->tx>=0xfffffeff)return 0;
 p[0]=kind;p[1]=2;ph(p+2,c->cid);put(p+4,++c->tx);copy(p+8,body,len);
 if(!packet(p,len,c->keys+32,1))return 0;
 int ok=sendto(sock,(void*)p,len+24,0,(void*)&c->addr,16)==len+24;
 if(!ok){
#ifdef WIN
  net_error258((U)WSAGetLastError());
#endif
  sendfail++;
 }
 return ok;
}
#include "record_traffic.h"
#include "group251.h"
static void event256(const Client*,const char*,const B*);
static void world_action258(Client*,int);
static void target258(Client*,Client*,U,U);
#include "chat23.h"
// The console can send a fixed-width field or an RV name with its NUL
// included. An invalid UTF-8 sequence must not invalidate an entire PC
// welcome. Use the same printable fallback for lobby, chat and RV.
static int display254(B*dst,const B*src,int len,int lane){
 B field[25]={0};copy(field,src,len);
 if(chat_clean(dst,field,sizeof(field),1)){
  int named=0,n=0;
  while(n<24&&dst[n]){
   B ch=dst[n++];
   if(ch==0xef&&n+1<24&&dst[n]==0xbf&&dst[n+1]==0xbd){named=0;break;}
   if(ch!='.'&&ch!='?'&&ch!=' ')named=1;
  }
  if(named)return n;
 }
 zero(dst,25);copy(dst,"PS5-",4);dst[4]='A'+lane;return 5;
}
#include "world23.h"
#include "console256.h"
#include "health258.h"
#include "look23.h"
#include "events23.h"
static void receipt(Client*c){
 Delivery*t=&c->delivery;
 if(!c->pc||!t->enabled||!c->joined)return;
 B b[52]={0};copy(b,"VL23",4);
 put(b+4,t->input);put(b+8,t->forwarded);put(b+12,t->drivers);
 put(b+16,t->shortcar);put(b+20,t->fullcar);put(b+24,t->offset);
 put(b+28,t->driver_skipped);put(b+32,t->over_range);put(b+36,t->stale);
 put(b+40,t->fail);put(b+44,t->entries);put(b+48,t->pongs);
 sendmsg19(c,45,b,sizeof(b));
}
static int rvsend(Client*c,int k,H ack,const B*b,int n){
 B a[1176]={0};if(n<0||n>1156)return 0;
 copy(a,"RVV0",4);a[6]=k;put(a+8,epoch);ph(a+12,++c->rvseq);ph(a+14,ack);
 int extra=(!c->pc&&k==6)?world_prefix(c,a+20,(H)c->rvseq):0;
 if(extra<0||extra>WORLD_PENDING_MAX||extra+n>1156)return 0;
 a[7]=!!extra;
 copy(a+20+extra,b,n);
 U added=0;
 if(group251&&!c->pc&&k==6)n=append251(c,a+20+extra,n,1152-extra,&added);
 int result=sendmsg19(c,42,a,n+20+extra);
 if(result)sent251(c,added);
 if(result&&!c->pc&&k==6){World23*w=world_slot(c);w->sent6=now;w->acked6=ack;}
 return result;
}
// Enforce increasing timestamps for every kind-6 snapshot, including idle ones.
// The clock belongs to the PS5 and is measured in microseconds.
static int snapshot(Client*c,B*b,int n,U64 candidate){
 if(candidate<=c->snapshot){
  if(c->snapshot==~(U64)0)return 0;
  candidate=c->snapshot+1;tick_clamped++;
 }
 copy(b,&candidate,8);
 // Acknowledge only a validated console state, including the 65535 -> 0 wrap.
 if(!rvsend(c,6,(!c->pc&&c->stateq)?c->stateack:0,b,n))return 0;
 c->snapshot=candidate;return 1;
}
static U64 estimate(Client*c){
 if(!c->stateq)return 0;
 U64 delta=(now-c->tick_at)*1000;
 return c->tick+delta;
}
// A standalone PS5 needs live visual rows even without a paired PC.
// Also drains extras if a large appearance batch fills a regular frame.
static void group_pump251(Client*c){
 if(!group251||c->pc||!c->rid||!c->fresh||now<c->next_extra251||now<c->fresh||now-c->fresh>=500)return;
 B b[20+9+7*142]={0};U added=0;
 int n=append251(c,b+20,9,sizeof(b)-20,&added);
 if(!added)return;
 U64 tick=estimate(c);
 if(tick<=c->snapshot){if(c->snapshot==~(U64)0)return;tick=c->snapshot+1;}
 copy(b,"RVV0",4);b[6]=6;put(b+8,epoch);
 ph(b+12,++c->rvseq);ph(b+14,c->stateack);copy(b+20,&tick,8);
 if(sendmsg19(c,42,b,n+20)){c->snapshot=tick;sent251(c,added);}
}
static void welcome(Client*c,H ack,const char*reason){
 // A PC already publishing K50 has a provisional RID. Do not send K3
 // until it has initiated the paired handshake itself. A speculative
 // welcome can otherwise defer the PC's first real Hello by ten seconds.
 if(party254&&c->pc&&!c->rvhello)return;
 B b[11+7*26]={0};b[0]=c->rid;int n=11;
 Client*m=member(!c->pc);
 if(m&&m->rid){b[10]=1;b[11]=m->rid;b[12]=m->rvlen;copy(b+13,m->rvname,m->rvlen);n+=2+m->rvlen;}
 n=names251(c,b,n);
 int ok=rvsend(c,3,ack,b,n);
 ambient_forget(c);
 c->announced=b[10];
 if(journal&&reason){
  fprintf(journal,"{\"event\":\"rv_welcome\",\"time\":%u,\"reason\":\"%s\",\"pc\":%d,\"rv_id\":%d,\"peers\":%u,\"sent\":%d}\n",timestamp(),reason,c->pc,c->rid,(U)b[10],ok);
  fflush(journal);
 }

}
static void group_welcome251(void){
 if(!group251)return;
 int old=active251;
 EACH(x)if(x->joined&&!x->pc&&x->rid&&x->lane251!=old){
  active251=x->lane251;
  welcome(x,0,"group_update");
  x->retries=2;x->nextwelcome=now+350;
 }
 active251=old;
}
// Consoles share a normal LAN membership list, including direct peer
// addresses and keys. Include only the PC that can complete a direct
// challenge with this particular console. Additional PCs are RV-only.
// A PC still gets a two-member roster plus the separate ID-only party.
static U console_host254,console_generation254;
static int visible254(const Client*c,const Client*m){
 return m->joined&&(m->lane251==c->lane251||(party254&&!c->pc&&!m->pc));
}
static H roster_revision254(const Client*c){
 return party254&&c->joined&&!c->pc?group_revision251:rev;
}
static void roster(Client*c){
 if(!c->joined)return;
 int consoles=party254&&!c->pc;
 B b[16+8*76]={0};put(b,SID);ph(b+4,roster_revision254(c));
 ph(b+6,consoles?console_host254:host_id);
 ph(b+8,consoles?console_generation254:host_generation);
 b[11]=1;b[12]=(group251&&!c->pc)?capacity251:2;
 if(!c->pc)b[13]=4;
 Client*order[8];int count=0;
 EACH(m)if(visible254(c,m)){
  if(count>=8)return;
  int i=count++;
  while(i>0&&order[i-1]->cid>m->cid){order[i]=order[i-1];i--;}
  order[i]=m;
 }
 for(int i=0;i<count;i++){
  Client*m=order[i];B*p=b+16+76*i;b[10]++;ph(p,m->cid);
  H port=m->addr.sin_port;ph(p+6,(port>>8)|(port<<8));
  put(p+8,addrip(&m->addr));copy(p+20,m->name,24);copy(p+44,m->peer,32);
 }
 if(count)sendmsg19(c,25,b,16+76*count);
}
static void publish_consoles254(void){
 if(!party254)return;
 U owner=0;
 EACH(m)if(m->joined&&!m->pc){
  if(m->cid==console_host254){owner=m->cid;break;}
  if(!owner||m->cid<owner)owner=m->cid;
 }
 if(owner!=console_host254){
  console_host254=owner;
  if(owner)console_generation254=console_generation254%65535+1;
 }
 EACH(m)if(m->joined&&!m->pc)roster(m);
}
static void profile(Client*c,const B*b,U q){
 if(q<=c->profileq||b[0]>6||b[1]||b[5]||b[6]||b[7])return;
 c->profileq=q;copy(c->profile,b,5);
 B data[8+20*8]={0};put(data,SID);
 EACH(peer)if(visible254(c,peer)&&data[4]<8){
  B*row=data+8+20*data[4]++;ph(row,peer->cid);
  if(peer->profileq){row[2]=peer->profile[0];copy(row+4,peer->profile+2,3);}
  else{row[4]=32;row[5]=153;row[6]=205;}
 }
 if(sendmsg19(c,41,data,8+20*data[4]))profiles++;
}
static void reset_ride25(void);
static void change(void){
 reset_ride25();
 transition254();
 // The PS5 supplies the default weather. A PC can register first so its RV
 // identity appears in the console's first welcome. Keep roster order
 // independent from the world host and increment only on host changes.
 Client*owner=member(0);if(!owner)owner=member(1);
 U next_host=owner?owner->cid:0;
 if(host_id!=next_host){host_id=next_host;if(host_id)host_generation=host_generation%65535+1;}
 rev=rev%65535+1;
 EACH(c)if(c->joined&&c->lane251==active251){
  c->fresh=0;c->retries=0;if(!party254||c->pc)roster(c);
  // A new lobby member has no RV identity until its first Hello. Announcing
  // an empty RV roster at this point would spuriously clear the existing peer.
  if(c->rid&&c->announced){
   welcome(c,0,"peer_left");
   if(group251&&!c->pc){c->retries=2;c->nextwelcome=now+350;}
  }
 }
 change251();publish_consoles254();group_welcome251();
}
static float fl(const B*p){float x;copy(&x,p,4);return x;}
static double dbl(const B*p){double x;copy(&x,p,8);return x;}
static void pf(B*p,float x){copy(p,&x,4);}
static int bound(double x,double lim){return x>=-lim&&x<=lim;}
#include "road25.h"
static int valid(const B*b,int n){
 if(n<53)return 0;
 U f=rh(b);if((f&0x1100)&&!(f&1))return 0;
 if(n!=53+76*(f&1)+4*!!(f&256)+2*!!(f&4096)+4*!!(f&2048))return 0;
 for(int i=0;i<3;i++)if(!bound(dbl(b+2+i*8),10000))return 0;
 for(int i=0;i<4;i++)if(!bound(fl(b+26+i*4),10000))return 0;
 return 1;
}
// Only relay actor IDs seen on this bridge and sane vehicle geometry to
// additional devices. Reject unknown flags or optional malformed fields.
static int valid_group251(const B*d,int n){
 if(!valid(d,n))return 0;
 if((rh(d)&~0x1f23)&&!(n==129&&rh(d)==0x11&&rd(d+53)==0x0B1440A1&&d[57]==1&&!d[58]))return 0;
 U actor=rd(d+43);
 if(actor!=(U)LUCIA251&&actor!=(U)JASON251)return 0;
 if(!bound(fl(d+26),3.16))return 0;
 if(!(rh(d)&1))return 1;
 if(d[58]>4||!rd(d+53))return 0;
 double norm=0,distance=0;
 for(int i=0;i<4;i++){double x=fl(d+83+i*4);norm+=x*x;}
 for(int i=0;i<3;i++){
  double pos=dbl(d+59+8*i),v=fl(d+99+4*i);
  if(!bound(pos,10000)||!bound(v,10000))return 0;
  double delta=pos-dbl(d+2+8*i);distance+=delta*delta;
 }
 return norm>=.99&&norm<=1.011&&distance<=64;
}
static void rv(Client*c,B*p,int n,U q){
 if(n<20||!eq(p,(const B*)"RVV0",4)||rh(p+4))return;
 int k=p[6],flags=p[7];H seq=rh(p+12);U e=rd(p+8);B*b=p+20;n-=20;
 U extcount=0,lo=0,hi=0;
 if(flags){
  if(flags!=1||n<1||!*b||*b>8)return;
  extcount=*b++;n--;
  for(U i=0;i<extcount;i++){
   if(n<4)return;
   U bytes=rh(b+2);int skip=4+bytes;if(!bytes||skip>n)return;
   if(!i||bytes<lo)lo=bytes;
   if(bytes>hi)hi=bytes;
   b+=skip;n-=skip;
  }
 }
 Client*m=member(!c->pc);
 if(k==1){
  if(n<72||*b<1||*b>24||n!=71+*b||c->pc!=(*b==7&&eq(b+1,(const B*)"PC-Test",7)))return;
  if(q<=c->rvhello){late++;return;}c->rvhello=q;
  if(!c->pc)observe_ps5(p,extcount,lo,hi);
  int first=!c->rid;
  if(first){
   c->rid=(party254&&c->pc&&m&&m->rid&&m->pair_hint255)?m->pair_hint255:(m&&m->rid==1?2:1);
   if(party254)remap254();
  }
  if(party254&&!c->pc){
   B safe[25]={0};c->rvlen=display254(safe,b+1,*b,c->lane251);
   copy(c->rvname,safe,24);
  }else{c->rvlen=*b;copy(c->rvname,b+1,*b);}
  c->retries=0;
  welcome(c,seq,first?"hello":0);
  if(first){
   group_welcome251();
   if(m&&m->rid){
    welcome(m,0,"peer_joined");
    // A console already in the lobby may never send another Hello.
    // Retry the roster update twice without replaying the old packet.
    if(!m->pc){m->retries=2;m->nextwelcome=now+350;}
   }
  }
  return;
 }
 if(!c->rid||e!=epoch)return;
 if(k==7){
  if(n==8){
   if(!c->pc)observe_ps5(p,extcount,lo,hi);
   if(c->pc)rvsend(c,7,seq,b,8);
   else{
    world_receive(c,p,(int)(b-(p+20)));
    look_receive(c,p,(int)(b-(p+20)),0);
    capture23(c,p,(int)(b-(p+20)));
    B pong[16];copy(pong,b,8);U64 clock=estimate(c);
    if(!clock||!c->fresh||now-c->tick_at>1000)copy(&clock,b,8);
    copy(pong+8,&clock,8);
    if(rvsend(c,10,seq,pong,16)){clock_pongs++;if(m)m->delivery.pongs++;}
   }
  }
  return;
 }
 if(k!=5){observe_kind(c->pc,0,k,n);return;}
 if(c->pc||n<8||!valid(b+8,n-8))return;
 if(q<=c->stateq){late++;return;}
 observe_ps5(p,extcount,lo,hi);
 world_receive(c,p,(int)(b-(p+20)));
 U current=(rh(b+8)&1)?rd(b+8+53):0;
 if(c->wear_model && c->wear_model!=rd(b+8+43))c->wear_at=0;
 c->wear_model=rd(b+8+43);
 
 capture23(c,p,(int)(b-(p+20)));
 c->seatmodel=0;
 int entering=!!((rh(b+8)&4096)&&(rh(b+8+129+4*!!(rh(b+8)&256))&256));
 if(current&&b[8+58]==0&&!(rh(b+8)&16)&&!entering){
  c->seatmodel=current;copy(c->driverpose,b+8,129);
 }
 look_receive(c,p,(int)(b-(p+20)),c->seatmodel);
 if(!c->stateq||(H)(seq-c->stateack)<0x8000)c->stateack=seq;
 c->stateq=q;
 c->tick_at=c->fresh=now;copy(&c->tick,b,8);copy(c->pos,b+10,24);received++;
 road25_sample(c);
 save251(c,b+8,n-8);
 if(n==137&&rh(b+8)==1)rx_short++;
 if(n==141&&(rh(b+8)==257||rh(b+8)==259))rx_full++;
 if(m&&m->rid&&(!party254||m->rvhello)){B out[200];copy(out,b,8);out[8]=1;out[9]=c->rid;ph(out+10,seq);copy(out+12,b+8,n-8);snapshot(m,out,n+4,c->tick);appearance23(c,m,c->seatmodel);}
}
// Both routes validate the same SXB1 core. A PC without a paired
// console may publish only a foot or driver pose, never an action,
// a passenger seat, a paint change or a world command.
static void motion251(Client*c,B*p,int n,int standalone){
 Client*m=member(0);
 Delivery*t=&c->delivery;
 if(!mode||!c->pc||!c->rid||(!standalone&&(!m||!m->rid)))return;
 if(now-c->lasttx<25)return;
 // The older optional 4-byte paint suffix is separate from the SXB1 seat parent.
 // The current format authenticates the same seat proof plus a complete vehicle layout.
 int painted=n==138,layout25=n>=174&&n<=910&&c->ride25;
 if((!painted&&!layout25&&n!=106&&n!=134&&n!=150)||(!standalone&&(rd(p)!=epoch||p[4]!=m->rid))||
    !eq(p+5,(const B*)"SXB1",4)||p[9]!=(layout25?4:painted?3:2))return;
 B*a=p+10;int entry=n==150,car=n!=106;double cap=car&&!entry?10000:55;U seq=rd(a);U64 model,ped;
 copy(&model,a+52,8);copy(&ped,a+60,8);
 if(c->hasseq&&(!(seq-c->lastseq)||(seq-c->lastseq)>=0x80000000U))return;
 if(!known_actor251(c,ped)||rd(a+40)||rd(a+44)||rd(a+48))return;
 for(int i=81;i<96;i++)if(a[i])return;
 int passenger=car&&!entry&&a[80]<=3;
 if(rd(a+68)||(standalone&&(passenger||entry||painted||(layout25&&!party254))))return;
 U paint24=painted?rd(p+134):0;
 if(painted&&(!car||entry||passenger||!outbound24_paint_allowed(model,paint24)))return;
 if(layout25&&(!car||entry||passenger||!layout25_valid(p,n,model)))return;
 int ok=0;
 if(car){
  for(U i=0;i<sizeof(models)/8;i++)if(model==models[i])ok=1;
  if(mode<2||!ok||(!passenger&&a[80]!=(entry?254:255))||!rd(a+96))return;
 }else if(model||a[80]!=128||rd(a+72)||rd(a+76))return;
 if(!standalone&&(!m->fresh||now-m->fresh>=500)){
  // Even if the console is paused, an authenticated seat change must
  // cancel its previous hold. Do not start a new ride on a stale peer.
  Seat25*h=&road25.seat;
  if(!car||entry||h->ref!=rd(a+96)||rd(h->pose+53)!=(U)model||
     h->local255!=a[80])zero(h,sizeof(*h));
  t->stale++;return;
 }
 B out[145]={0},*d=out+12;U64 tick=standalone?0:estimate(m);
 // The console subtracts this field (milliseconds) from its snapshot
 // clock. The PC sequence remains local to the replay guard above.
 copy(out,&tick,8);out[8]=1;out[9]=c->rid;ph(out+10,0);
 // @129 with flag 0x100 is a customization, never the PC tracking key.
 // An actual entry uses flag 0x1000 and the menu's 16-bit control block.
 ph(d,entry?0x1001:car?1:0);double distance=0,distcar=0,speed=0,xy=0;
 for(int i=0;i<3;i++){
  double pos=fl(a+8+4*i),vel=fl(a+28+4*i),delta=standalone?0:pos-m->pos[i];
  if(!bound(pos,10000)){t->over_range++;return;}
  if(!bound(vel,cap)){fast_refused++;return;}
  distance+=delta*delta;speed+=vel*vel;if(i<2)xy+=vel*vel;
  copy(d+2+8*i,&pos,8);
  if(car){double v=dbl(a+100+i*8);if(!bound(v,10000))return;distcar+=(pos-v)*(pos-v);}
 }
 double h=fl(a+20),pitch=fl(a+72),roll=fl(a+76),s=fl(a+24);
 // Visibility belongs to the local game. World-bounded state keeps moving
 // even when a peer is beyond streaming range. Entry remains a close action.
 if(entry&&distance>6561){t->over_range++;return;}
 // The sender verifies seating on the PC. Here only an authenticated
 // PED2 driver and a full model match can use the larger cab envelope.
 // Preserve the actual sampled offset. No new seat or variant is implied.
 int wide_driver=c->ride25&&c->ped2&&car&&!entry&&!passenger;
 int craft=wide_driver?craft_kind253(model):0;
 double max_offset2=entry?16:craft?64:(wide_driver&&large_road257(model))?36:2.25;
 if(!(distcar<=max_offset2&&h>=0&&h<=360))return;
 // SXB1 stores both scalar speed and vector components as float32. At
 // high speed a fixed tolerance on their squared values loses precision.
 if(!(s>=0&&bound(s*s-speed,.01+speed*5e-7))){fast_refused++;return;}
 if(craft==3){
  // Airframes may bank through a full half-turn in either direction.
  if(!(pitch>-3.141594&&pitch<3.141594&&roll>-3.141594&&roll<3.141594))return;
 }else if(!bound(pitch,1)||!bound(roll,1))return;
 if(!car&&(xy>144||!bound(fl(a+36),12)))return;
 double yaw=(h>180?h-360:h)*0.017453292519943295;
 pf(d+26,yaw);copy(d+30,a+28,12);d[42]=(xy>.09)+(xy>6.25)+(xy>30.25);
 put(d+43,(U)ped);d[47]=50;put(d+49,car?0x5595784FU:pc_weapon258());
 if(car){
  put(d+53,(U)model);copy(d+59,a+100,24);copy(d+99,a+28,12);
  if(entry){
   double car_speed=0;
   for(int i=0;i<3;i++){double v=fl(a+124+4*i);car_speed+=v*v;}
   double facing=fl(a+136);
   if(!(car_speed<=2.25&&speed<=25&&distcar>=.2025&&bound(facing,3.141593)))return;
   pf(d+26,facing);copy(d+99,a+124,12);ph(d+129,0x100);
  }
  double x=sin(pitch/2),y=sin(roll/2),z=sin(yaw/2),X=cos(pitch/2),Y=cos(roll/2),Z=cos(yaw/2);
  pf(d+83,x*Y*Z-X*y*z);pf(d+87,X*y*Z+x*Y*z);pf(d+91,X*Y*z+x*y*Z);pf(d+95,X*Y*Z-x*y*z);
 }
 if(party254&&car&&!entry&&!passenger)d[57]=pcvariant255(d,model);
 if(passenger){
  // The PC must already have a confirmed passenger binding. Independently
  // require a current console driver and matched geometry. Only copy the
  // console's car pose so the passenger cannot become a second driver.
  if(m->seatmodel!=(U)model||!driver25(m))return;
  B*src=m->driverpose;
  double gap=0,along=0,vsq=0,dvsq=0,dot=0;
  for(int i=0;i<3;i++){
   double delta=dbl(src+59+i*8)-dbl(d+59+i*8);
   double v=fl(src+99+i*4),u=fl(a+28+i*4),dv=v-u;
   vsq+=v*v;dvsq+=dv*dv;along+=delta*v;dot+=v*u;gap+=delta*delta;
  }
  // Match a time horizon rather than a fixed distance for a lagging seat.
  // A turn/brake may no longer fit a straight line. Check the actual track.
  if(gap>64||(vsq>=625&&speed>=625&&dot<0)){
   int straight=vsq>=625&&dvsq<=.1225*vsq&&along>=.07*vsq&&
                along<=.32*vsq&&gap-along*along/vsq<=5.0625;
   if(!straight){
    if(!road25_match(d,(U)model)){lag_denied25++;return;}
    history25++;
   }
   fast_lag++;
  }
  d[58]=party254?pcseat255(d,model,a[80]):1+a[80];
  if(!seat25_follow(d,src))return;
 }
 // Pin only after validating the complete pose, including any vehicle or seat.
 // Rejoining is required to change actor. Never transfer an existing pause
 // lease or resend a Jason resource for a second model.
 if(!c->actor251){
  c->actor251=ped;
  if(journal)fprintf(journal,"{\"event\":\"actor251\",\"time\":%u,\"ped2\":%u,\"pc_lucia\":%u}\n",
                     timestamp(),(U)c->ped2,(U)(ped==LUCIA251));
 }
 if(standalone){
  save251(c,d,car?129:53);
  look_pc255(c,layout25?p:0,car?(U)model:0,layout25?rd(a+96):0);
  c->lastseq=seq;c->hasseq=1;c->lasttx=now;
  return;
 }
 // A validated dismount cancels the bridge even on a transient send failure.
 if(!car||entry)seat25_accept(c,m,d,0,0);
 // Older packets may still move. Never replay a one-item car look.
 outbound24_state(c,m,ped,(car&&!entry&&!passenger)?model:0,0);
 layout25_state(&world_slot(m)->outbound,c,m,layout25?p:0,(U)model,layout25?rd(a+96):0);
 if(snapshot(m,out,entry?143:car?141:65,tick)){
  save251(c,d,entry?131:car?129:53);
  look_pc255(c,layout25?p:0,(car&&!entry&&!passenger)?(U)model:0,layout25?rd(a+96):0);
  if(car&&!entry)seat25_accept(c,m,d,rd(a+96),a[80]);
  t->forwarded++;
  if(entry){t->entries++;entries++;}
  else if(passenger){passengers++;if(speed>3025)fast_passengers++;}
  else if(car){t->drivers++;t->shortcar++;if(distcar>.0025)t->offset++;}
  m->pump=now+1000;c->lastseq=seq;c->hasseq=1;c->lasttx=now;sent++;cars+=car&&!entry&&!passenger;
  if(car&&!entry&&!passenger){
   if(speed>3025)fast_sent++;
   tx_short++;
   if(distcar>.0025)driver_projected++;else driver_centre++;
  }
 }else t->fail++;
}
static void reverse(Client*c,B*p,int n){motion251(c,p,n,0);}
static void free_motion251(Client*c,B*b,int n){
 if(!solo251(c)||!c->joined||!c->ped2||!c->ride25||
    (n!=107&&n!=135&&!(party254&&n>=175&&n<=911))||
    rd(b)!=SID||rh(b+4)!=group_revision251)return;
 // The extra byte in the group prefix is skipped. motion251 reads
 // the shared SXB1 fields at the same offsets as in the paired packet.
 motion251(c,b+1,n-1,1);
}
static int same(Addr*a,Addr*b){return addrip(a)==addrip(b)&&a->sin_port==b->sin_port;}
static void handle(B*p,int len,Addr*addr){
 U ip=addrip(addr);
 if(!select251(ip))return;
 if((!allowed(ip)||(!party254&&pcip&&psip&&ip!=pcip&&ip!=psip))||len<8||len>1200||p[1]!=2)return;
 int k=p[0],id=rh(p+2);U q=rd(p+4);B*b=p+8,reply[24]={0};Client*c=0;
 if(k==1&&!id&&len==96&&q){
  Client*free_slot=0;
  EACH(x){
   if(!x->cid)free_slot=x;
   else if(same(&x->addr,addr)&&eq(b,x->pub,32))c=x;
  }
  if(!c){
   if(!free_slot){
    EACH(x)if(!x->joined&&(!free_slot||x->seen<free_slot->seen))free_slot=x;
   }
   if(!free_slot||serial>=4096)return;
   for(U j=0;j<serial;j++)if(eq(b,used[j],32))return;
   B keys[64];if(!derive(keys,b))return;
   c=free_slot;zero(c,sizeof(*c));copy(c->keys,keys,64);
   copy(used[serial],b,32);copy(c->pub,b,32);c->cid=++serial;c->addr=*addr;c->pc=!party254&&ip==pcip;c->lane251=active251;c->seen=now;
  }
  put(reply,q);put(reply+4,ip);H port=addr->sin_port;ph(reply+8,(port>>8)|(port<<8));sendmsg19(c,4,reply,16);return;
 }
 if(!id||len<24)return;
 EACH(x)if(x->cid==(U)id)c=x;
 int n=len-24;
 if(party254&&c&&c->lane251<8)active251=c->lane251;
 if(!c||c->lane251!=active251||!same(&c->addr,addr)||!packet(p,n,c->keys,0))return;
 if(q>c->high){U gap=q-c->high;c->mask=gap>=64?1:(c->mask<<gap)|1;c->high=q;}
 else{U gap=c->high-q;if(gap>=64||(c->mask&(1ULL<<gap)))return;c->mask|=1ULL<<gap;}
 if(q<=c->membership&&(k==23||k==28||k==37||k==40||k==42||k==43||k==47||k==50)){late++;return;}
 c->seen=now;c->kind258=(B)k;c->resume258=0;
 if(c->joined){
  Summary*summary=&observed23[!!c->pc][k];
  summary->kind=k;summary->role=!!c->pc;
  if(!summary->total||summary->min>(U)n)summary->min=n;
  if(summary->max<(U)n)summary->max=n;
  summary->total++;
  record_packet(c,k,b,n);
  traffic_seen(c,k,b,n);
 }
 if(k==16&&n>=16&&n==16+4*b[6]){
  copy(reply,b,4);ph(reply+4,roster_revision254(c));reply[6]=c->joined;reply[7]=c->joined&&c->pc?(mode?0x53:0x52):0;
  if(!c->joined&&n==16&&eq(b,(const B*)"VL20",4))reply[7]=0x54;
  if(!c->joined&&n==16&&eq(b,(const B*)"VL21",4))reply[7]=0x55;
  if(!c->joined&&n==16&&eq(b,(const B*)"VL23",4))reply[7]=0x57;
  if(!c->joined&&n==16&&eq(b,(const B*)"VL24",4))reply[7]=0x58;
  if(!c->joined&&n==16&&eq(b,(const B*)"VL25",4)){
   c->ride25=1;c->clock25=eq(b+8,(const B*)"CLK1",4);
   c->ped2=eq(b+12,(const B*)"PED2",4);
   reply[7]=c->ped2?(party254?0x5d:solo251(c)?0x5b:0x5a):0x59;
  }
  if(c->joined&&c->pc&&n==16&&eq(b,(const B*)"VL23",4)&&b[7]<=1&&!c->delivery.enabled){
   c->delivery.enabled=1;
  }
  sendmsg19(c,17,reply,8);logline("heartbeat_ack",id,n);
  receipt(c);
  if(c->joined&&rh(b+4)!=roster_revision254(c))roster(c);
  if(group251)roster251(c);
 }else if(k==28&&n==72){
  B blank[32]={0},pcname[24]="PC-Test";copy(reply,b,2);
  int role=eq(b+8,pcname,24);
  int denied=((group251&&role&&!c->ped2)||(party254&&!role&&c->ped2)||eq(b+40,blank,32))?13:0;
  if(!denied&&party254)denied=party_lane254(c,ip,role);
  if(denied){
   reply[2]=denied;sendmsg19(c,31,reply,4);
   if(party254)logline(denied==14?"party_full":"party_invalid",id,n);
   return;
  }
  U *pin=role?&pcip:&psip;
  Client*old=member(role);
  if((*pin&&*pin!=ip)||(role?psip:pcip)==ip||(old&&old->cid>c->cid)){
   reply[2]=13;sendmsg19(c,31,reply,4);return;
  }
  if(!*pin)*pin=ip;
  c->pc=role;
  int reconnect256=old&&old!=c;
  if(reconnect256){disconnect258(old,REPLACED258);zero(old,sizeof(*old));}
  B safe[25]={0};const B*display=b+8;
  if(party254&&!role){display254(safe,b+8,24,c->lane251);display=safe;}
  int changed=!c->joined||!eq(display,c->name,24)||!eq(b+40,c->peer,32);
  c->membership=q;
  if(changed){
   zero(c->extra254,sizeof(c->extra254));
   zero(c->remote_ip255,sizeof(c->remote_ip255));zero(c->hold_until255,sizeof(c->hold_until255));
   c->pair_hint255=0;c->actor251=0;zero(&c->delivery,sizeof(c->delivery));c->rid=c->rvseq=c->hasseq=0;c->stateq=c->rvhello=0;c->lasttx=c->snapshot=c->pump=0;c->announced=c->retries=0;
   c->stateack=0;c->profileq=0;chat_reset(c);world_reset(c);look_reset(c);c->seatmodel=c->wear_at=c->nextlook=0;
  }
  if(solo251(c))solo_id254(c);
  c->joined=1;copy(c->name,display,24);copy(c->peer,b+40,32);
  reply[3]=1;put(reply+4,SID);ph(reply+8,id);sendmsg19(c,22,reply,12);
  if(changed)event256(c,reconnect256?"reconnected | previous connection replaced":"joined",0);
  logline("join",id,n);if(changed)change();else{roster(c);roster251(c);}
 }else if(k==23&&n==4){
  receipt(c);
  release254(c);
  c->membership=q;int was=c->joined;c->joined=c->rid=0;copy(reply,b,2);sendmsg19(c,24,reply,4);
  if(was){disconnect258(c,LEAVE258);change();}
  logline("leave",id,n);
 }else if(c->joined){
  if(party254&&c->pc){
   if((k==42||k==43||k==47||k==50)&&q<=c->modeq254)return;
   if((k==43||k==47)&&(!c->rvhello||q<=c->rvhello))return;
  }
  if(k==37||k==40)observe_kind(c->pc,1,k,n);
  if(k==40&&n==8&&!c->pc){
   if(rd(b)==SID)probe_first++;
   else if(rd(b+4)==SID)probe_second++;
   else probe_other++;
  }
  if(k==37)chat_handle(c,k,b,n);
  else if(k==40&&n==8&&rd(b)!=SID)profile(c,b,q);
  else if(k==40&&n==8&&rd(b)==SID){put(reply,SID);sendmsg19(c,41,reply,8);}
  else if(k==50)free_motion251(c,b,n);
  else if(k==42&&!solo251(c))rv(c,b,n,q);
  else if(k==47&&c->pc&&!solo251(c))world_clock_sample(c,b,n,q);
  else if(k==43&&c->pc&&!solo251(c)&&n==13)seat25_renew(c,b,q);
  else if(k==43&&c->pc&&!solo251(c)){
   U before=cars;pc_input++;c->delivery.input++;
   reverse(c,b,n);
   if((n==134||n==138||(n>=174&&n<=910))&&b[90]==255&&before==cars){driver_skipped++;c->delivery.driver_skipped++;}
  }
  else if(k==40)unsupported++;
 }
}
static void maintain_pair251(void){
 Client*pc=member(1);
 if(!party254||!pc||pc->rvhello)syncworld();
 EACH(c)if(c->cid&&c->lane251==active251){
  if(expired258(c)){
   int was=c->joined;U cid=c->cid;
   if(was)disconnect258(c,TIMEOUT258);
   release254(c);zero(c,sizeof(*c));
   if(was){change();logline("expired",cid,0);}
  }
  else if(c->joined&&!c->pc&&c->rid){
   if(c->retries&&now>=c->nextwelcome){
    c->retries--;c->nextwelcome=now+1000;
    welcome(c,0,"peer_retry");
   }
   seat25_pump(c);
   group_pump251(c);
   World23*w=world_slot(c);
   if(c->stateq&&c->cid==ambient_cid&&c->stateack!=w->acked6&&now-w->sent6>=50&&
      c->fresh&&now>=c->fresh&&now-c->fresh<500){
    B b[9]={0};snapshot(c,b,9,estimate(c));
   }
   if(now>=c->pump){
    B b[9]={0};snapshot(c,b,9,estimate(c));
    c->pump=now+((party254&&!pc&&c->fresh&&now>=c->fresh&&now-c->fresh<500&&c->announced)?200:1000);
   }
  }
 }
}
#include "ps5cars.h"
static void maintain(void){
 if(party254){
  EACH(c)if(c->cid&&!c->joined&&now-c->seen>30000)zero(c,sizeof(*c));
 }
 for(active251=0;active251<(group251?group251/2:1);active251++)if(!group251||psip||pcip)maintain_pair251();
 active251=0;
 radar251();
 cars_tick();
 {Client*x=ambient_host();record_tick(x&&x->fresh&&now>=x->fresh&&now-x->fresh<1000);}
 refresh256();
 if(now>=stats){
  if(group251){
   int joined=0,live=0,pcs=0,pairs=0;
   EACH(c)if(c->joined){
    joined++;pcs+=!!c->pc;pairs+=c->pc&&!solo251(c);
    if(fresh251(c))live++;
   }
   if(journal&&party254)fprintf(journal,"{\"event\":\"party254\",\"time\":%u,\"pc\":%d,\"ps5\":%d,\"pairs\":%d}\n",timestamp(),pcs,joined-pcs,pairs);
   if(journal)fprintf(journal,"{\"event\":\"group251\",\"time\":%u,\"revision\":%u,\"joined\":%d,\"active\":%d,\"radar\":%u,\"extra_ps5\":%u,\"chat\":%u}\n",timestamp(),group_revision251,joined,live,radar_sent251,extra_sent251,chat_sent251);
   logline("traffic",0,0);stats=now+5000;return;
  }
  logline("traffic",0,0);stats=now+5000;
 }
}
static B input[2048];
static int run(U host,const char*path,int explicit_log){
 localIP=host;
 if(!host||(!testing&&!allowed(host))){printf("No private LAN found. Check your network connection.\n");return 1;}
 if(!startup251())return 6;
 Addr local={0};local.sin_family=2;local.sin_port=(H)((30227>>8)|(30227<<8));copy(&local.sin_addr,&host,4);
#ifdef WIN
 B wsa[512];if(WSAStartup(514,wsa)||BCryptGenRandom(0,(B*)&epoch,4,2))return 2;
 sock=socket(2,2,17);int timeout=100;
 if(sock==(Socket)-1||setsockopt(sock,65535,0x1006,&timeout,4))return 3;
#else
 getrandom(&epoch,4,0);sock=socket(AF_INET,SOCK_DGRAM,0);
 struct timeval timeout={0,100000};setsockopt(sock,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof(timeout));
#endif
 if(!epoch)return 4;
 if(bind(sock,(void*)&local,16)){printf("Cannot bind UDP 30227. Check IP and stop old backend.\n");return 5;}
 open_log258(path,explicit_log);
 avatar25_startup();
 record_open();
 start256(host);
 logline("v0.4.0_ready",0,0);
 for(;;){
  Addr src;
#ifdef WIN
  int size=16;
#else
  socklen_t size=16;
#endif
  int n=recvfrom(sock,(void*)input,sizeof(input),0,(void*)&src,&size);
#ifdef WIN
  U error=n<0?(U)WSAGetLastError():0;
#endif
  now=ms();check_loop258();
#ifdef WIN
  if(error){
   net_error258(error);
   if(error==10050||error==10051)Sleep(30);
  }
#endif
  maintain();if(n>0&&size==16)handle(input,n,&src);
 }
}
#ifdef WIN
void start(void){
 party254=1;
 char path[80];sprintf(path,"rv-v0.4.0-%u.jsonl",timestamp());
 U host=choose();
 int result=run(host,path,0);printf("Backend stopped, code %d\n",result);Sleep(7000);ExitProcess(result);
}
#else
#include <string.h>
int main(int argc,char**argv){
 int test=0,explicit_log=0;const char*path="rv-v0.4.0.jsonl";
 for(int i=1;i<argc;i++){
  if(!strcmp(argv[i],"-test-loopback"))test=1;
  if(!strcmp(argv[i],"-auto-party"))party254=1;
  if(!strncmp(argv[i],"-log=",5)){path=argv[i]+5;explicit_log=1;}
  if(!strcmp(argv[i],"--mode")&&i+1<argc){i++;mode=!strcmp(argv[i],"rx")?0:!strcmp(argv[i],"foot")?1:2;}
 }
 U host=test?parse("127.0.0.1",1):ask("Server");
 if(!test)party254=1;
 testing=test;localMask=0x00ffffff;
 return run(host,path,explicit_log);
}
#endif

#ifdef TESTRUN
void test_start(void){testing=1;party254=1;localMask=0x00ffffff;ExitProcess(run(parse("127.0.0.1",1),"test.jsonl",1));}
#endif

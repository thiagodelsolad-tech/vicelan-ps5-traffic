#ifndef VICELAN_RECORD_TRAFFIC
#define VICELAN_RECORD_TRAFFIC
/* Local research recording of authenticated PS5 gameplay packets (hex text).
 * Chat (37) and join (28) packets are never written. */
#define RECORD_LIMIT 400000000ULL
static File*record_file;
static U64 record_bytes,record_flush;
static U record_ambient_host,record_ambient_acks;
static int record_dirty;
static U64 traffic_first,traffic_last,traffic_warn;
static U traffic_packets;
static void notice258(const char*tag,const char*text);
static void traffic_store(const Client*c,U64 clock,const B*row);
static void look_events258(const Client*c,const B*b,int n);
static U pc_weapon258(void);
static void record_open(void){
 U attr=GetFileAttributesA("RECORD.on");
 if(attr==0xffffffffU||(attr&0x410U)){printf("Recording is off.\n");return;}
 char path[80];sprintf(path,"ps5-traffic-%u.txt",timestamp());
 record_file=fopen(path,"a");
 if(record_file){
  fprintf(record_file,"# vicelan-traffic 2 ms cid outer hex\n");fflush(record_file);
  printf("RECORDING PS5 traffic to %s\n",path);
 }else printf("ERROR: cannot create %s. Nothing will be recorded.\n",path);
}
static void record_packet(Client*c,int k,const B*b,int n){
 static char hex[2408];
 const char*digits="0123456789abcdef";
 if(!record_file||c->pc||k==37||k==28||n<0||n>1200)return;
 if(record_bytes>RECORD_LIMIT){
  fprintf(record_file,"# %llu limit_reached\n",now);fclose(record_file);record_file=0;return;
 }
 for(int i=0;i<n;i++){hex[2*i]=digits[b[i]>>4];hex[2*i+1]=digits[b[i]&15];}
 hex[2*n]=0;
 fprintf(record_file,"%llu %u %d %s\n",now,c->cid,k,hex);
 record_bytes+=2*n+20;
 record_dirty=1;
}
/* RV kind 11 is the periodic list of cars and pedestrians: an optional event
 * block, clock u64, count u8, then 60 bytes each: id u16, type u8, model u32,
 * position 3 doubles, rotation 4 floats, velocity 3 floats, state u8. */
static U64 traffic_clock,traffic_report;
static U traffic_now[3],traffic_shown[3],traffic_bad;
static void traffic_seen(const Client*c,int k,const B*b,int n){
 if(!c->pc&&k==42&&n>=20)look_events258(c,b,n);
 if(!c->pc&&k==42&&n>=20&&b[6]==5&&b[7]<=1){
  int o=20,fine=1;
  if(b[7]){
   if(n<21)fine=0;
   else{int items=b[20];o=21;for(int i=0;fine&&i<items;i++){if(o+4>n){fine=0;break;}o+=4+rh(b+o+2);if(o>n)fine=0;}}
  }
  static U weapon=0x5595784FU;
  if(fine&&o+8+53<=n){
   U held=rd(b+o+8+49);
   if(held&&held!=weapon){
    char text[80];weapon=held;
    sprintf(text,held==0x5595784FU?"The PS5 player put the weapon away.":"The PS5 player holds weapon %08X",held);notice258("WEAPON",text);
    File*f=fopen("ps5-weapons.txt","a");if(f){fprintf(f,"%llu %08X\n",now,held);fclose(f);}
   }
  }
 }
 if(c->pc||k!=42||n<20||b[6]!=11)return;
 int at=20,ok=b[7]<=1;
 if(ok&&b[7]){
  if(n<21)ok=0;
  else{
   int items=b[20];at=21;
   for(int i=0;ok&&i<items;i++){
    if(at+4>n){ok=0;break;}
    at+=4+rh(b+at+2);if(at>n)ok=0;
   }
  }
 }
 if(!ok||at+9>n||n-at!=9+60*b[at+8]){
  if(!traffic_bad++)notice258("WARNING","Traffic arrives in an unexpected format. It is recorded anyway.");
  return;
 }
 U64 clock;copy(&clock,b+at,8);
 if(clock!=traffic_clock){
  for(int i=0;i<3;i++){traffic_shown[i]=traffic_now[i];traffic_now[i]=0;}
  traffic_clock=clock;
 }
 for(int i=0;i<b[at+8];i++){int t=b[at+9+60*i+2];traffic_now[t<2?t:2]++;traffic_store(c,clock,b+at+9+60*i);}
 if(!traffic_first){
  traffic_first=now;traffic_report=now+3000;
  notice258("TRAFFIC","The PS5 is sharing cars and pedestrians. All good.");
 }else if(now>=traffic_report){
  char text[120];traffic_report=now+15000;
  sprintf(text,"%u entities near the PS5 (cars: %u, people: %u, other: %u)",
    traffic_shown[0]+traffic_shown[1]+traffic_shown[2],traffic_shown[0],traffic_shown[1],traffic_shown[2]);
  notice258("TRAFFIC",text);
 }
 traffic_last=now;traffic_packets++;
}
/* Write out the tail even when packets stop, and say if nothing arrives. */
static void record_tick(int host_active){
 if(record_file&&record_dirty&&now>=record_flush){fflush(record_file);record_flush=now+1000;record_dirty=0;}
 if(!host_active){traffic_warn=0;return;}
 if(!traffic_warn||(traffic_last&&now-traffic_last<30000&&traffic_warn<traffic_last+30000))traffic_warn=(traffic_last>traffic_warn?traffic_last:now)+30000;
 if(now>=traffic_warn){
  notice258("WARNING","No traffic from the PS5. Set Ghost town OFF, Shared traffic ON and rejoin.");
  traffic_warn=now+60000;
 }
}
static void record_note(const char*what,U cid,U rid){
 if(!record_file)return;
 fprintf(record_file,"# %llu %s cid=%u rid=%u\n",now,what,cid,rid);fflush(record_file);
}
#endif

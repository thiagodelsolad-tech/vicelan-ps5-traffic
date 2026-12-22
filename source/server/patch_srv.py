"""Traffic research build: names one PS5 as ambient host and records what it sends.
Usage: python patch_srv.py <ViceLAN-v0.4.0 Client/native> <output folder>, then in the output folder:
  zig cc -target x86_64-windows-gnu -O2 -fno-sanitize=all -DWIN -ffreestanding -fno-builtin -fno-stack-protector -include imports.h -c server.c -o server.o
  zig cc -target x86_64-windows-gnu -O2 -fno-sanitize=all -s shim.c server.o -lws2_32 -liphlpapi -lbcrypt -o ViceLAN-PS5-Traffic-Server.exe
"""
import re, sys
from pathlib import Path
src, dst = Path(sys.argv[1]), Path(sys.argv[2])
dst.mkdir(parents=True, exist_ok=True)
for f in src.iterdir():
    if f.suffix in ('.c', '.h'):
        (dst / f.name).write_bytes(f.read_bytes())

def sub(name, old, new):
    p = dst / name
    s = p.read_text('utf-8').replace('\r\n', '\n')
    assert s.count(old) == 1, (name, old[:50], s.count(old))
    p.write_text(s.replace(old, new), 'utf-8', newline='\n')

# --- recorder ---------------------------------------------------------------
(dst / 'record_traffic.h').write_text('''#ifndef VICELAN_RECORD_TRAFFIC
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
static void record_open(void){
 char path[80];sprintf(path,"ps5-traffic-%u.txt",timestamp());
 record_file=fopen(path,"a");
 if(record_file){
  fprintf(record_file,"# vicelan-traffic 2 ms cid outer hex\\n");fflush(record_file);
  printf("RECORDING PS5 traffic to %s\\n",path);
 }else printf("ERROR: cannot create %s. Nothing will be recorded.\\n",path);
}
static void record_packet(Client*c,int k,const B*b,int n){
 static char hex[2408];
 const char*digits="0123456789abcdef";
 if(!record_file||c->pc||k==37||k==28||n<0||n>1200)return;
 if(record_bytes>RECORD_LIMIT){
  fprintf(record_file,"# %llu limit_reached\\n",now);fclose(record_file);record_file=0;return;
 }
 for(int i=0;i<n;i++){hex[2*i]=digits[b[i]>>4];hex[2*i+1]=digits[b[i]&15];}
 hex[2*n]=0;
 fprintf(record_file,"%llu %u %d %s\\n",now,c->cid,k,hex);
 record_bytes+=2*n+20;
 record_dirty=1;
}
/* RV kind 11 is the periodic list of cars and pedestrians: an optional event
 * block, clock u64, count u8, then 60 bytes each: id u16, type u8, model u32,
 * position 3 doubles, rotation 4 floats, velocity 3 floats, state u8. */
static U64 traffic_clock,traffic_report;
static U traffic_now[3],traffic_shown[3],traffic_bad;
static void traffic_seen(const Client*c,int k,const B*b,int n){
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
 for(int i=0;i<b[at+8];i++){int t=b[at+9+60*i+2];traffic_now[t<2?t:2]++;}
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
 fprintf(record_file,"# %llu %s cid=%u rid=%u\\n",now,what,cid,rid);fflush(record_file);
}
#endif
''', 'utf-8', newline='\n')
sub('server.c', '#include "group251.h"\n', '#include "record_traffic.h"\n#include "group251.h"\n')
sub('server.c', '  summary->total++;\n }\n if(k==16', '  summary->total++;\n  record_packet(c,k,b,n);\n  traffic_seen(c,k,b,n);\n }\n if(k==16')
# --- session rules -------------------------------------------------------------
# Roster byte 13 holds the rules of the session. Bit 2 is "Shared traffic and
# people". Upstream leaves it 0, which tells every console sharing is off.
sub('server.c', ' b[11]=1;b[12]=(group251&&!c->pc)?capacity251:2;\n', ' b[11]=1;b[12]=(group251&&!c->pc)?capacity251:2;\n if(!c->pc)b[13]=4;\n')
sub('server.c', ' radar251();\n refresh256();\n', ' radar251();\n {Client*x=ambient_host();record_tick(x&&x->fresh&&now>=x->fresh&&now-x->fresh<1000);}\n refresh256();\n')
sub('server.c', ' start256(host);\n', ' record_open();\n start256(host);\n')

# --- ambient host event -----------------------------------------------------
sub('world23.h', 'EXTRA_WORLD255=3 };', 'EXTRA_WORLD255=3, EXTRA_HOST=4 };')
sub('world23.h', ' H next_id,source_id,minute,packets[32],size;\n', ' U64 next_host,sent6;\n H acked6;B host_value,host_told;\n H next_id,source_id,minute,packets[32],size;\n')
sub('world23.h', '''   if(w->extra_kind255==EXTRA_IDENTITY255){
    if(!w->reclaimed255)identity_ack255(w);''', '''   if(w->extra_kind255==EXTRA_HOST){
    // A reclaimed event ID may have been discarded. Send it again.
    if(w->reclaimed255)w->next_host=0;
    else{record_ambient_acks++;record_note("host_ack",c->cid,c->rid);}
   }else if(w->extra_kind255==EXTRA_IDENTITY255){
    if(!w->reclaimed255)identity_ack255(w);''')
sub('world23.h', 'static int world_prefix(Client*c,B*out,H packet_seq){\n', '''// Reliable RV event 12 carries one byte: the recipient-local RV ID of the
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
''')
sub('world23.h', ' if(feed.host&&!w->size){\n', ''' if(!w->size&&now>=w->next_host){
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
''')

sub('server.c', ' int ok=rvsend(c,3,ack,b,n);\n', ' int ok=rvsend(c,3,ack,b,n);\n ambient_forget(c);\n')

# --- prompt acknowledgements --------------------------------------------------
# A host announces every car and pedestrian with reliable events. Upstream only
# acknowledges when the PC moves, or 1-5 times a second. Cap the wait at 50 ms.
sub('server.c', ' if(result)sent251(c,added);\n return result;\n', ''' if(result)sent251(c,added);
 if(result&&!c->pc&&k==6){World23*w=world_slot(c);w->sent6=now;w->acked6=ack;}
 return result;
''')
sub('server.c', '   group_pump251(c);\n   if(now>=c->pump){', '''   group_pump251(c);
   World23*w=world_slot(c);
   if(c->stateq&&c->cid==ambient_cid&&c->stateack!=w->acked6&&now-w->sent6>=50&&
      c->fresh&&now>=c->fresh&&now-c->fresh<500){
    B b[9]={0};snapshot(c,b,9,estimate(c));
   }
   if(now>=c->pump){''')

# --- the weapon of the PC player, shown on the PS5 ----------------------------
sub('record_traffic.h', 'static void notice258(const char*tag,const char*text);\n', 'static void notice258(const char*tag,const char*text);\nstatic U pc_weapon258(void);\n')
sub('server.c', 'd[47]=50;put(d+49,0x5595784FU); // neutral unarmed presentation', 'd[47]=50;put(d+49,car?0x5595784FU:pc_weapon258());')
# --- PS5 traffic shown on the PC ------------------------------------------------
here = Path(__file__).resolve().parent
for name in ('ps5cars.h', 'ps5cars_models.h'):
    (dst / name).write_bytes((here / name).read_bytes())
sub('record_traffic.h', 'static void notice258(const char*tag,const char*text);\n', 'static void notice258(const char*tag,const char*text);\nstatic void traffic_store(const Client*c,U64 clock,const B*row);\nstatic void look_events258(const Client*c,const B*b,int n);\n')
sub('record_traffic.h', 'traffic_now[t<2?t:2]++;}', 'traffic_now[t<2?t:2]++;traffic_store(c,clock,b+at+9+60*i);}')
# The console state carries the weapon in hand. Note each change once.
sub('record_traffic.h', ' if(c->pc||k!=42||n<20||b[6]!=11)return;\n', ''' if(!c->pc&&k==42&&n>=20)look_events258(c,b,n);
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
    File*f=fopen("ps5-weapons.txt","a");if(f){fprintf(f,"%llu %08X\\n",now,held);fclose(f);}
   }
  }
 }
 if(c->pc||k!=42||n<20||b[6]!=11)return;
''')
# Recording is now optional: create an empty file named RECORD.on to enable it.
sub('record_traffic.h', ' char path[80];sprintf(path', ' U attr=GetFileAttributesA("RECORD.on");\n if(attr==0xffffffffU||(attr&0x410U)){printf("Recording is off.\\n");return;}\n char path[80];sprintf(path')
sub('server.c', 'static void maintain(void){\n', '#include "ps5cars.h"\nstatic void maintain(void){\n')
sub('server.c', ' radar251();\n {Client*x=ambient_host()', ' radar251();\n cars_tick();\n {Client*x=ambient_host()')
# --- normal PE imports instead of the upstream hand-built import table --------
names = sorted(set(re.findall(r'^IMPORT\([^,]+,(\w+)', '\n'.join(p.read_text('utf-8') for p in dst.glob('*.[ch]')), re.M)))
(dst / 'imports.h').write_text(''.join('#define %s vl_%s\n' % (n, n) for n in names), 'utf-8')
(dst / 'shim.c').write_text('#define WIN32_LEAN_AND_MEAN\n#include <winsock2.h>\n#include <windows.h>\n#include <iphlpapi.h>\n#include <bcrypt.h>\n#include <stdio.h>\n#include <math.h>\n#include <time.h>\n'
    + ''.join('__typeof__(&%s) vl_%s=&%s;\n' % (n, n, n) for n in names if n != 'printf')
    + '__typeof__(&printf) vl_printf=&printf;\nunsigned long long vl_micros(void){\n static LARGE_INTEGER f;LARGE_INTEGER t;\n if(!f.QuadPart)QueryPerformanceFrequency(&f);\n QueryPerformanceCounter(&t);\n return (unsigned long long)(t.QuadPart/f.QuadPart*1000000+t.QuadPart%f.QuadPart*1000000/f.QuadPart);\n}\n#ifdef TESTRUN\n#define PAGE258 "Local\\\\ViceLAN258_test_v1"\n#else\n#define PAGE258 "Local\\\\ViceLAN258_traffic_v4"\n#endif\nvoid*vl_back(unsigned size){\n HANDLE h=CreateFileMappingA(INVALID_HANDLE_VALUE,0,PAGE_READWRITE,0,size,PAGE258 "_back");\n return h?MapViewOfFile(h,FILE_MAP_ALL_ACCESS,0,0,size):0;\n}\nvoid*vl_shared(unsigned size){\n HANDLE h=CreateFileMappingA(INVALID_HANDLE_VALUE,0,PAGE_READWRITE,0,size,PAGE258);\n return h?MapViewOfFile(h,FILE_MAP_ALL_ACCESS,0,0,size):0;\n}\nvoid start(void);\n#ifdef TESTRUN\nvoid test_start(void);\nint main(void){test_start();return 0;}\n#else\nint main(void){\n HANDLE in=GetStdHandle(STD_INPUT_HANDLE);DWORD m;\n /* A click must not freeze the server window. */\n if(GetConsoleMode(in,&m))SetConsoleMode(in,(m|ENABLE_EXTENDED_FLAGS)&~ENABLE_QUICK_EDIT_MODE);\n start();return 0;\n}\n#endif\n', 'utf-8')
s = (dst / 'server.c').read_text('utf-8')
s += '''
#ifdef TESTRUN
void test_start(void){testing=1;party254=1;localMask=0x00ffffff;ExitProcess(run(parse("127.0.0.1",1),"test.jsonl",1));}
#endif
'''
(dst / 'server.c').write_text(s, 'utf-8', newline='\n')
print('patched', names)

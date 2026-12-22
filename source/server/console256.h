#ifndef VICELAN_CONSOLE256
#define VICELAN_CONSOLE256
/* Public LAN feed. Text from chat never reaches redirected output or JSONL.
 * Console I/O can block for seconds in a highlighted Windows console. Only
 * the display thread touches the terminal while a Windows match is running. */
#ifdef WIN
typedef struct {H year,month,dow,day,hour,min,sec,millis;} Wall256;
typedef struct {short w,h,x,y;H attr;short left,top,right,bottom,maxw,maxh;} Screen256;
IMPORT(void,GetLocalTime,Wall256*);
IMPORT(U64,GetStdHandle,U);
IMPORT(int,GetConsoleMode,U64,U*);
IMPORT(int,GetConsoleScreenBufferInfo,U64,Screen256*);
IMPORT(int,SetConsoleTitleA,const char*);
IMPORT(int,MultiByteToWideChar,U,U,const char*,int,H*,int);
IMPORT(int,WriteConsoleW,U64,const H*,U,U*,void*);
IMPORT(U64,CreateThread,void*,U64,U(*)(void*),void*,U,U*);
IMPORT(int,CloseHandle,U64);
#else
#include <unistd.h>
#include <sys/ioctl.h>
#endif
static struct {
 U64 out,start,next;
 int enabled,tty,last;
} ui256;
static void hour256(char*t){
#ifdef WIN
 Wall256 wall;
 GetLocalTime(&wall);
 sprintf(t,"%02u:%02u:%02u",(U)wall.hour,(U)wall.min,(U)wall.sec);
#else
 time_t wall=time(0);struct tm tinfo;
 localtime_r(&wall,&tinfo);strftime(t,12,"%H:%M:%S",&tinfo);
#endif
}
static void terminal258(const char*line){
#ifdef WIN
 if(ui256.tty){
  H chars[640];U written=0;
  int n=MultiByteToWideChar(65001,8,line,-1,chars,640);
  if(n>1)WriteConsoleW(ui256.out,chars,(U)n-1,&written,0);
  return;
 }
#endif
 printf("%s",line);fflush(0);
}
static int terminal_width258(void){
#ifdef WIN
 Screen256 info;
 if(GetConsoleScreenBufferInfo(ui256.out,&info))return info.right-info.left+1;
#else
 struct winsize sz;
 if(!ioctl(1,TIOCGWINSZ,&sz))return sz.ws_col;
#endif
 return 0;
}
/* Single-producer, single-consumer. Keep room for events during a pause.
 * Dropping display lines cannot block a packet or invalidate a seat. */
typedef struct {U head,tail;char rows[64][640];} Queue258;
#if defined(WIN) || defined(TEST_CONSOLE258)
static int push258(Queue258*q,const char*line){
 U pos=__atomic_load_n(&q->head,__ATOMIC_RELAXED);
 U used=pos-__atomic_load_n(&q->tail,__ATOMIC_ACQUIRE);
 if(used>=64||(used>=32&&line[0]=='\r'&&line[1]!='\n'))return 0;
 char*d=q->rows[pos%64];
 int i=0;
 do{if(i>=640)return 0;d[i]=line[i];}while(line[i++]);
 __atomic_store_n(&q->head,pos+1,__ATOMIC_RELEASE);return 1;
}
static int pop258(Queue258*q,char*dst){
 U pos=__atomic_load_n(&q->tail,__ATOMIC_RELAXED);
 if(pos==__atomic_load_n(&q->head,__ATOMIC_ACQUIRE))return 0;
 char*s=q->rows[pos%64];
 int i=0;
 do{dst[i]=s[i];s[i]=0;}while(dst[i++]);
 __atomic_store_n(&q->tail,pos+1,__ATOMIC_RELEASE);return 1;
}
#endif
#ifdef WIN
static Queue258 output258;
static int columns258,async258;
static U writer258(void*arg){
 char buf[640];U64 deadline=0;
 for(;;){
  if(ms()>=deadline){
   __atomic_store_n(&columns258,terminal_width258(),__ATOMIC_RELAXED);
   deadline=ms()+1000;
  }
  if(pop258(&output258,buf))terminal258(buf);
  else Sleep(40);
 }
 return 0;
}
#endif
static void write256(const char*line){
#ifdef WIN
 if(async258){push258(&output258,line);return;}
#endif
 terminal258(line);
}
static int width256(void){
#ifdef WIN
 if(async258)return __atomic_load_n(&columns258,__ATOMIC_RELAXED);
#endif
 return terminal_width258();
}
static void erase256(void){
 if(ui256.last){
  char buf[192];
  int n=ui256.last;buf[0]='\r';
  for(int i=1;i<=n;i++)buf[i]=' ';
  buf[n+1]='\r';buf[n+2]=0;
  write256(buf);ui256.last=0;
 }
}
static void start256(U host){
 ui256.enabled=1;ui256.start=ms();
#ifdef WIN
 U mode=0;
 ui256.out=GetStdHandle((U)-11);
 ui256.tty=GetConsoleMode(ui256.out,&mode);
 if(ui256.tty){
  SetConsoleTitleA("ViceLAN Crossplay  |  PC + PS5  |  Offline LAN  |  delfaras185");
  columns258=terminal_width258();
  U64 h=CreateThread(0,0,writer258,0,0,0);
  if(h){async258=1;CloseHandle(h);}
 }
#else
 ui256.tty=isatty(1);
#endif
 char banner[640];
 sprintf(banner,
   "\r\n  ViceLAN Crossplay   |   PC + PS5   |   v0.4.0\r\n"
   "  Made by delfaras185\r\n"
   "  Thanks to the modding and homebrew scene.\r\n"
   "  Subscribe on YouTube  https://www.youtube.com/@Delfaras185\r\n"
   "  Discord for updates   https://discord.gg/JtN4AxAFx\r\n\r\n"
   "  SERVER    %u.%u.%u.%u   /   UDP 30227   /   LAN only   /   %s\r\n"
   "  Same offline LAN required. Use this IP on all devices. Ctrl+C to stop.\r\n"
   "  SYNC      Players, vehicles, appearance, chat, time and weather.\r\n"
   "  Network activity only. No log uploads.\r\n"
   "  Bugs will be present! Read README for the best experience and wait for fixes :)\r\n\r\n",
   host&255,(host>>8)&255,(host>>16)&255,host>>24,log_label258());
 write256(banner);
}
static void notice258(const char*tag,const char*text){
 if(!ui256.enabled)return;
 char t[12],line[320];hour256(t);
 sprintf(line,"  %s   %-6s  %s\r\n",t,tag,text);
 erase256();write256(line);ui256.next=0;
}
static void event256(const Client*c,const char*verb,const B*chat){
 if(!ui256.enabled||(chat&&(!ui256.tty||!chat[0]||chat[0]=='/')))return;
 char who[16];
 if(c->pc)sprintf(who,"PC-%u",(U)c->lane251+1);
 else sprintf(who,"PS5-%c",'A'+c->lane251);
 notice258(who,chat?(const char*)chat:verb);
}
/* Record accepted commands as bounded labels. Never echo the user's text. */
static void world_action258(Client*c,int kind){
 if(!ui256.enabled)return;
 char text[120];
 if(kind==1){
  if(!live25.clock)sprintf(text,"Time changed to automatic");
  else if(live25.handoff)sprintf(text,"Time changed to %02u:%02u | natural",live25.seconds/3600,live25.seconds/60%60);
  else sprintf(text,"Time changed to %02u:%02u | x%u",live25.seconds/3600,live25.seconds/60%60,live25.rate);
 }else if(kind==2)sprintf(text,"Weather changed to %s",live25.weather?sky258(live25.weather):"automatic");
 else sprintf(text,"World controls %s",live25.locked?"locked to PS5":"shared");
 event256(c,text,0);
}
typedef struct {
 U pc,ps,revision,clock,sky,mode,rate,manual_rev;
 U64 at,next_sky;
 U announced_sky;
} Target258;
static Target258 view258[8];
/* Observe successful K44 sends only. The target is not a render ACK. */
static void target258(Client*pc,Client*ps,U clock,U sky){
 if(!ui256.enabled||active251<0||active251>=8||now<pc->seen||now-pc->seen>=3000)return;
 Target258*t=&view258[active251];
 U mode=setting23.manual?1:live25.clock?2:world_natural()?3:4;
 int first=t->pc!=pc->cid||t->ps!=ps->cid||t->revision!=rev;
 int server=(!first&&(t->mode==1||mode==1)&&(t->mode!=mode||t->manual_rev!=setting23.revision));
 int acquired=clock<86400&&t->clock>=86400;
 int changed=sky&&t->announced_sky!=sky&&now>=t->next_sky;
 int command=live25.weather&&sky==live25.weather;
 t->pc=pc->cid;t->ps=ps->cid;t->revision=rev;t->clock=clock;t->sky=sky;
 t->at=now;t->mode=mode;t->rate=world_rate();t->manual_rev=setting23.revision;
 if(first||server||acquired||(changed&&!command)){
  char label[32],stamp[16],report[144],origin[24];
  if(clock>=86400)sprintf(stamp,"pending");
  else sprintf(stamp,"%02u:%02u",clock/3600,clock/60%60);
  if(mode==3)sprintf(origin,"PC");
  else sprintf(origin,"%s x%u",mode==1?"file":mode==2?"command":"auto",t->rate);
  sprintf(label,"Pair %c",'A'+active251);
  if(first)sprintf(report,"PC-%d + PS5-%c | Time %s (%s) | Weather %s",active251+1,'A'+active251,stamp,origin,sky258(sky));
  else if(server)sprintf(report,"Time changed to %s (%s) | Weather %s",stamp,origin,sky258(sky));
  else if(acquired)sprintf(report,"Time %s (%s) | Weather %s",stamp,origin,sky258(sky));
  else sprintf(report,"Weather changed to %s | PS5",sky258(sky));
  notice258(label,report);
  t->next_sky=now+3000;t->announced_sky=sky;
 }else if(command)t->announced_sky=sky;
}
static int status_line256(char*buf,int width,U seconds,int pcs,int consoles,int live){
 U h=seconds/3600,m=seconds/60%60,s=seconds%60;
 if(width>=76)return sprintf(buf,"  LIVE   %02u:%02u:%02u   |   %d/8 players   |   %d PC   %d PS5   |   %d active",h,m,s,pcs+consoles,pcs,consoles,live);
 if(width>=48)return sprintf(buf,"  %02u:%02u:%02u   |   %d/8   |   %d PC   %d PS5",h,m,s,pcs+consoles,pcs,consoles);
 if(width>=24)return sprintf(buf,"  %02u:%02u:%02u   %d/8",h,m,s,pcs+consoles);
 return 0;
}
static int status258(char*buf,int width,U elapsed){
 int pcs=0,consoles=0,live=0,riding=0,lanes[8],count=0;
 EACH(c)if(c->joined){
  if(c->pc)pcs++;else consoles++;
  if(c->radar_size251&&now>=c->radar_at251&&now-c->radar_at251<1500){
   live++;riding+=!!(rh(c->radar251)&1);
  }
 }
 for(int lane=0;lane<8;lane++){
  Target258*t=&view258[lane];
  if(!t->at||now<t->at||now-t->at>1500||paired251[lane].revision!=t->revision)continue;
  Client*pc=slot251(2*lane),*ps=slot251(2*lane+1);
  if(pc&&ps&&pc->cid==t->pc&&ps->cid==t->ps)lanes[count++]=lane;
 }
 U h=elapsed/3600,m=elapsed/60%60,s=elapsed%60;
 if(width>=64){
  char item[60]="World waiting";
  if(count){
   int lane=lanes[(elapsed/5)%count];
   Target258*t=&view258[lane];
   char stamp[16];
   if(t->clock>=86400)sprintf(stamp,"--:--");
   else sprintf(stamp,"%02u:%02u",t->clock/3600,t->clock/60%60);
   if(width>=96)sprintf(item,"Pair %c | Time %s | Weather %s",'A'+lane,stamp,sky258(t->sky));
   else sprintf(item,"%c %s %s",'A'+lane,stamp,sky258(t->sky));
  }
  int n=sprintf(buf,"  LIVE %02u:%02u:%02u | %d/8 %d PC %d PS5 | %d active %d riding | %s",h,m,s,pcs+consoles,pcs,consoles,live,riding,item);
  if(n<width)return n;
  n=sprintf(buf,"  %02u:%02u:%02u | %d/8 | %d active | %s",h,m,s,pcs+consoles,live,item);
  if(n<width)return n;
 }
 return status_line256(buf,width,elapsed,pcs,consoles,live);
}
static void refresh256(void){
 if(!ui256.enabled||!ui256.tty||now<ui256.next)return;
 ui256.next=now+1000;
 int width=width256();char text[192];
 int n=status258(text+1,width,(U)((now-ui256.start)/1000));
 if(!n||n>=width){erase256();return;}
 if(n<ui256.last)erase256();
 text[0]='\r';write256(text);ui256.last=n;
}
#endif

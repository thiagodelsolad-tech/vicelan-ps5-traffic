#ifndef VICELAN_CHAT23_H
#define VICELAN_CHAT23_H
// Include after sendmsg19(). One joined sender per role, single-threaded.
// Store only IDs and outcomes. Never store messages, names or colours here.
typedef struct {
 U cid;
 U64 next;
 H id[16];
 B status[16],cursor;
} ChatWindow;
static ChatWindow windows251[8][2];
#define chat_window (windows251[active251])
static U chat_forwarded[2],chat_rejected[2],chat_duplicates[2];

static void chat_reset(Client*c){
 ChatWindow*w=&chat_window[c->pc];
 zero(w,sizeof(*w));
 w->cid=c->cid;
}

// Validate complete UTF-8 scalars before copying. The native fields are
// NUL-terminated. Discard any tail after NUL and trim outer ASCII spaces.
// Refuse controls, formatting tags, bidi overrides and invisible separators.
static int chat_clean(B*dst,const B*src,int cap,int name){
 int start=0,end=0,chars=0;
 while(start<cap&&src[start]==' ')start++;
 for(int i=start;i<cap;){
  U cp=src[i++];
  if(!cp){
   if(end<=start)return 0;
   copy(dst,src+start,end-start);
   dst[end-start]=0;
   return 1;
  }
  if(cp<0x80){
   if(cp<32||cp>125||cp=='<'||cp=='>'||cp=='&')return 0;
   if(name&&(cp=='"'||cp=='\\'))return 0;
  }else{
   if(cp<0xc2||cp>0xf4)return 0;
   int extra=cp<0xe0?1:cp<0xf0?2:3;
   if(i+extra>=cap)return 0; // keep room for NUL
   cp&=0x7fU>>(extra+1);
   for(int j=0;j<extra;j++){
    U v=src[i++];
    if((v&0xc0)!=0x80)return 0;
    cp=(cp<<6)|(v&63);
   }
   if((extra==2&&cp<0x800)||(extra==3&&cp<0x10000)||
      (cp>=0xd800&&cp<=0xdfff)||cp>0x10ffff||cp<=0xa0||
      cp==0xad||cp==0x61c||cp==0x1680||cp==0x180e||
      (cp>=0x2000&&cp<=0x200f)||(cp>=0x2028&&cp<=0x202f)||
      (cp>=0x205f&&cp<=0x206f)||cp==0x3000||cp==0xfeff||
      (cp>=0xfdd0&&cp<=0xfdef)||(cp&65535)>=65534||
      (cp>=0xe0000&&cp<=0xe007f))return 0;
  }
  if(++chars>100)return 0;
  if(cp!=' ')end=i;
 }
 return 0;
}

static void chat_ack(Client*c,H id,B status){
 B ack[4]={0,0,status,0};
 ph(ack,id);
 sendmsg19(c,0x26,ack,sizeof(ack));
}

// Defined in world23.h. Only authenticated request IDs reach this handler.
static int world_command25(Client*c,Client*peer,const B*clean);
static void chat_handle(Client*c,int kind,const B*b,int n){
 if(kind!=0x25||!c->joined||member(c->pc)!=c)return;
 int role=c->pc;
 if(n!=168||rh(b)<0xc000){chat_rejected[role]++;return;}
 H id=rh(b);
 ChatWindow*w=&chat_window[role];
 if(w->cid!=c->cid)chat_reset(c);
 for(int i=0;i<16;i++){
  if(w->id[i]!=id)continue;
  // A retry increments the authenticated transport sequence yet keeps
  // the original chat ID. Repeat even a negative ACK, never the message.
  chat_duplicates[role]++;
  chat_ack(c,id,w->status[i]);
  return;
 }
 B status=1; // generic "message not sent", including no other member
 Client*peer=member(!role);
 B out[196]={0};
 if(now<w->next)status=16;
 else if((peer||group251)&&!rh(b+2)&&!b[7]&&chat_clean(out+36,b+8,160,0)){
  int command=world_command25(c,peer,out+36);
  if(command){
   status=command<0?1:0;
   w->next=now+2000;
  }else{
   put(out,SID);ph(out+4,c->cid);
   copy(out+8,b+4,3);
   if(group251&&role){copy(out+12,"PC-",3);out[15]='1'+c->lane251;}
   else if(!chat_clean(out+12,c->name,24,1))
    copy(out+12,role?"PC-Test":"PS5",role?7:3);
   if(group251?chat251(c,out):sendmsg19(peer,0x27,out,sizeof(out))){
    status=0;
    w->next=now+2000;
    chat_forwarded[role]++;
    event256(c,0,out+36);
   }
  }
 }
 if(status)chat_rejected[role]++;
 int slot=w->cursor++&15;
 w->id[slot]=id;
 w->status[slot]=status;
 chat_ack(c,id,status);
}
#endif

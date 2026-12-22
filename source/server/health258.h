#ifndef VICELAN_HEALTH258
#define VICELAN_HEALTH258
/* A timeout proves silence at this socket, not why a device went quiet. */
static struct {
 U64 last_loop,last_gap,last_error;
 U gap,error;
 int silent;
} health258;
static U elapsed258(U64 stamp){
 if(!stamp||stamp>now)return 0;
 U64 age=now-stamp;
 return age>0xffffffffULL?0xffffffffU:(U)age;
}
static int expired258(Client*c){
 return now>=c->seen&&now-c->seen>30000&&now>=c->resume258;
}
static void check_loop258(void){
 U gap=elapsed258(health258.last_loop);
 health258.last_loop=now;
 if(gap>=2000){
  health258.gap=gap;health258.last_gap=now;
  int grace=0;
  EACH(c)if(c->joined&&!c->resume258&&now>=c->seen&&now-c->seen>28000&&now-c->seen<=30000ULL+gap){
   /* Allow queued datagrams to pass normal authentication after a measured
    * gap in server execution. Never use a peer packet to extend this window.
    * A second stall cannot renew a silent member's grace period. */
   c->resume258=now+2000;grace++;
  }
  char line[116];
  sprintf(line,"Server loop gap %u ms | %d timeout checks deferred for 2 s",gap,grace);
  notice258("Server",line);
  if(journal)fprintf(journal,"{\"event\":\"loop_gap258\",\"time\":%u,\"gap_ms\":%u,\"grace_count\":%d}\n",timestamp(),gap,grace);
 }
 health258.silent=0;
 EACH(c)if(c->joined&&now>=c->seen&&now-c->seen>=28000)health258.silent++;
}
#if defined(WIN) || defined(TEST_CONSOLE258)
static void net_error258(U error){
 if(error!=10050&&error!=10051&&error!=10065)return;
 if(error==health258.error&&elapsed258(health258.last_error)<5000)return;
 health258.error=error;health258.last_error=now;
 char text[100];sprintf(text,"Network or host unreachable | Winsock %u | check LAN adapter",error);
 notice258("Server",text);
 if(journal)fprintf(journal,"{\"event\":\"network_error258\",\"time\":%u,\"winsock\":%u}\n",timestamp(),error);
}
#endif
enum { LEAVE258,REPLACED258,TIMEOUT258 };
static void disconnect258(Client*c,int why){
 U age=elapsed258(c->seen),stall=health258.last_gap&&elapsed258(health258.last_gap)<35000?health258.gap:0;
 U error=health258.last_error&&elapsed258(health258.last_error)<35000?health258.error:0;
 if(why==TIMEOUT258){
  char text[144],hint[64]="";
  if(error)sprintf(hint," | recent server Winsock %u",error);
  else if(stall)sprintf(hint," | recent server gap %u ms",stall);
  else if(health258.silent>1)sprintf(hint," | %d players silent, check LAN",health258.silent);
  sprintf(text,"timed out | no authenticated UDP for %u s%s",age/1000,hint);
  event256(c,text,0);
 }else if(why==LEAVE258)event256(c,"left | client sent Leave",0);
 if(journal){
  fprintf(journal,"{\"event\":\"disconnect258\",\"time\":%u,\"cid\":%u,\"pair\":%u,\"pc\":%u,\"reason\":\"%s\",\"last_auth_ms\":%u,\"last_kind\":%u,\"pose_seen\":%u,\"last_pose_ms\":%u,\"silent_28s\":%d,\"recent_loop_gap_ms\":%u,\"recent_winsock\":%u}\n",
       timestamp(),c->cid,(U)c->lane251+1,(U)!!c->pc,why==TIMEOUT258?"udp_silence":why==REPLACED258?"replaced":"client_leave",
       age,(U)c->kind258,(U)!!c->radar_at251,elapsed258(c->radar_at251),health258.silent,stall,error);
 }
}
#endif

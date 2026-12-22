"""ViceLAN receiver with solid PS5 traffic. Usage: patch_asi.py <Client/source> <out>
Only cars announced by the PS5 traffic server (member IDs from 65001) become solid."""
import sys
from pathlib import Path
src,dst=Path(sys.argv[1]),Path(sys.argv[2]); dst.mkdir(parents=True,exist_ok=True)
for f in src.iterdir():
    if f.suffix in('.c','.h'): (dst/f.name).write_bytes(f.read_bytes())
def sub(name,a,b):
    p=dst/name; t=p.read_text('utf-8').replace('\r\n','\n'); assert t.count(a)==1,(t.count(a),a[:70]); p.write_text(t.replace(a,b),'utf-8',newline='\n')
G='group255_cars.h'
sub(G,'#define GROUP_POOL255 16','#define GROUP_POOL255 32')
sub(G,'static int group_driving256(u32 i){','''/* PS5 traffic is solid while shown. Never leave a hidden car solid. */
static int group_traffic258(const GroupCar255*g){
    return g->owner&&g->owner<=ACT_N251&&av251[g->owner-1].pose.cid>=65001;
}
static void group_solid258(GroupCar255*g){
    if(!group_traffic258(g))return;
    init(COLLISION);ent(g->e);push(1);push(0);push(0);call();
}
static int group_driving256(u32 i){''')
sub(G,'group_park256(g);flag(VIS,g->e,0);g->pending=0;','group_park256(g);act_nocollision251(g->e);flag(VIS,g->e,0);g->pending=0;')
sub(G,'{group_park256(g);flag(VIS,g->e,0);}','{group_park256(g);act_nocollision251(g->e);flag(VIS,g->e,0);}')
sub(G,'''        g->pending=0;g->visible=1;
''','''        g->pending=0;g->visible=1;
        group_solid258(g);
''')
sub(G,'(((kind||road)&&d2(from,p)<minimum)||','(((kind||road)&&d2(from,p)<minimum)||(group_traffic258(g)&&d2(from,p)<36.f)||')
sub(G,'''        setpos(g->e,p);init(SETROT);ent(g->e);vec(rot);push(2);push(1);call();
''','''        /* Never place a solid car on top of the local player. */
        if(g->visible&&group_traffic258(g)&&d2(from,p)<12.25f){v->state=8;return;}
        setpos(g->e,p);init(SETROT);ent(g->e);vec(rot);push(2);push(1);call();
''')
# A freestanding build still needs these two for structure copies.
sub('tick_bridge_08a.c','int _fltused=0;\ntypedef unsigned long long u64;\n','''int _fltused=0;
typedef unsigned long long u64;
#ifndef HARNESS
void *memcpy(void*a,const void*b,u64 n){unsigned char*x=a;const unsigned char*y=b;while(n--)*x++=*y++;return a;}
void *memset(void*a,int v,u64 n){unsigned char*x=a;while(n--)*x++=(unsigned char)v;return a;}
#endif
''')
P='group251_peds.h'
# The PC client rewrites one sample with a stamp a few ms older (two clocks of
# different resolution). Upstream took that as a new actor and hid the copy.
sub(P,'r->observed+5<v->pose.observed||','r->observed+100<v->pose.observed||')
sub(P,'r->observed>v->pose.observed+750||','r->observed>v->pose.observed+(r->cid>=65001?2500:750)||')
sub(P,'''        v->pose=*r;
    }
}''','''        if(r->observed>=v->pose.observed)v->pose=*r;
    }
}''')
# Traffic rests on the ground: gravity and suspension own height and tilt.
sub(G,'''       d2(r->vel,(Vec){0})<(g->driving256?.0225f:.09f))return 0;''','''       (!group_traffic258(g)&&d2(r->vel,(Vec){0})<(g->driving256?.0225f:.09f)))return 0;''')
sub(G,'if(now-g->blocked256>=300)','if(now-g->blocked256>=(group_traffic258(g)?4000u:300u))')
sub(G,'''        velocity.z=g->velocity256.z+clamp(4.f*(p.z-old.z),-3.f,3.f);
''','''        velocity.z=g->velocity256.z+clamp(4.f*(p.z-old.z),-3.f,3.f);
        /* Far from the player the road may have no collision loaded. */
        if(group_traffic258(g)&&ab(p.z-old.z)<1.3f&&d2(coords(me()),old)<4900.f)
            velocity.z=minf258(measured.z,1.f);
''')
sub(G,'static int group_drive256(','static float minf258(float a,float b){return a<b?a:b;}\nstatic int group_drive256(')
sub(G,'''        init(SETSPIN);ent(g->e);vec(spin);call();g->spinning256=1;
''','''        if(group_traffic258(g)){
            spin.x=spin.y=0;
            if(ab(spin.z)<.12f&&ab(wrapped(rot.z-attitude.z))<.03f)return 1;
        }
        init(SETSPIN);ent(g->e);vec(spin);call();g->spinning256=1;
''')
sub(G,'if(dt>.12f)dt=.12f;','if(dt>(group_traffic258(g)?.35f:.12f))dt=group_traffic258(g)?.35f:.12f;')
sub(G,'if(now-r->observed>240){group_park256(g);v->state=6;return;}','''if(now-r->observed>240){
            /* Let a solid car roll on through a short gap instead of freezing. */
            if(!group_traffic258(g)||now-r->observed>800)group_park256(g);
            v->state=6;return;
        }''')

# --- direct PS5 traffic -------------------------------------------------------
(dst/'traffic258.h').write_bytes((Path(__file__).resolve().parent/'traffic258.h').read_bytes())
B='tick_bridge_08a.c'
sub(B,'IMP u64 __stdcall GetTickCount64(void);','IMP u64 __stdcall GetTickCount64(void);\nIMP int __stdcall QueryPerformanceCounter(long long*);\nIMP int __stdcall QueryPerformanceFrequency(long long*);')
sub(B,'#include "group251_peds.h"\n','#include "group251_peds.h"\n#include "traffic258.h"\n')
sub(B,'act_init251(h,module);','act_init251(h,module);\n        {void (*extra)(HANDLE,void(*)(void))=(void*)GetProcAddress(h,"scriptRegisterAdditionalThread");give_weapon258=(void*)GetProcAddress(h,"giveWeapon");if(extra){extra(module,t258_script);extra(module,t258_loader);}}')
sub(B,'if(unreg)unreg(module);','if(unreg)unreg(module);t258_close();')
sub(P,'on_exit(module,act_unload251);','on_exit(module,t258_unload);')
sub(P,'#define ACT_N251 7\n','#define ACT_N251 7\nstatic int t258_ours(Ent);\nstatic void t258_unload(void);\n')
sub(G,'    if(!nz(e))return 0;\n    for(u32 j=0;j<GROUP_POOL255;j++)\n','    if(!nz(e))return 0;\n    if(t258_ours(e))return 1;\n    for(u32 j=0;j<GROUP_POOL255;j++)\n')
# A player hidden for a position jump stayed invisible while the link was on
# hold, for example in the pause menu. Show the body at its last known place.
sub(B,'last_seq=v.seq;now=GetTickCount64();car_diag_valid=0;','last_seq=v.seq;now=GetTickCount64();car_diag_valid=0;\n        if(v.mode==2&&sane(v.p)){foot258=v.p;hold258=1;}else if(v.mode!=4)hold258=0;')
sub(B,'static void script(void){\n','static Vec foot258;static int hold258;\nstatic void script(void){\n')
sub(B,'            if(active&&!holding&&!car_cruise&&!limp()){clear();','''            if(v.mode==4&&hold258&&!active&&!car_cruise&&!car_visible&&now>=reveal_after&&!limp()&&foot_near(coords(me()),foot258,0)){
                Ent inside;
                if(read_vehicle253(ped,VEHICLE_IN,&inside)&&!nz(inside)){
                    clear();flag(FREEZE,ped,1);setpos(ped,foot258);
                    if(d2(coords(ped),foot258)<=1.f){flag(VIS,ped,1);active=1;task_on=0;moving_state=0;last_remote=foot258;}
                }
            }
            if(active&&!holding&&!car_cruise&&!limp()){clear();''')

# --- the console player as a passenger ---------------------------------------
sub(B,'        car_poll_at=now;\n        if(!fresh){\n','        car_poll_at=now;\n        int riding258=t258_ride(now);\n        if(!fresh){\n')
sub(B,'        if(v.mode==3){if(car_cruise)','        if(v.mode==3&&ride258==1){t258_leave(now,1);u64 end=now+1500;while(sitting_in(ped,ride_car258)&&GetTickCount64()<end)waitms(0);t258_ride_end();}\n        if(v.mode==3){if(car_cruise)')
sub(B,'        if(v.mode==5&&armed){int ok=arm_car(v);','        if(riding258&&armed&&v.mode!=1){\n            /* The regular route waits while the body sits in the local car. */\n            int bind=v.mode==5||v.mode==8||(v.mode>=10&&v.mode<=12)||v.mode==14||v.mode==15||v.mode==17;\n            if(v.mode==13)car_reason=1;else if(v.mode==9)car_reason=0;\n            last_input=now;holding=1;actual=coords(ped);publish(bind?1:4,v.seq,bind?24:v.mode==13?21:0);waitms(0);continue;\n        }\n        if(v.mode==5&&armed){int ok=arm_car(v);')

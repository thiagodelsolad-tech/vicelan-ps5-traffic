#ifndef VL_TIMING251_H
#define VL_TIMING251_H
/* A local, read-only consumer can inspect the most recent script ticks.
 * Only elapsed times and a mask of the six overlay operations. Nothing on disk.
 * Single writer. Never read a pointer, length or index from a mapping.
 * No acquisition, blocking, copies or logging in the per-tick path. */
#define CAP251 8192u
typedef struct { uint32_t seq,delta_us,work_us; } Times251;
typedef struct { uint32_t magic,last,cap,version; Times251 row[CAP251]; } Buffer251;
_Static_assert(sizeof(Buffer251)==16+CAP251*12,"time ABI");
static volatile Buffer251 *times251;
static HANDLE time_handle251;
static int (*time_query251)(uint64_t*);
static uint64_t time_freq251,time_prev251,time_now251;
static uint32_t time_id251,time_hud252;
/* 60,000,000 us fits in 26 bits. The top six bits denote work performed
   on this same tick. The reporter joins these to the NEXT tick interval. */
#define VL_HUD_SAMPLE252(flags) do{time_hud252=(flags)&63u;}while(0)
static uint32_t interval251(uint64_t a,uint64_t b){
    if(!a||b<a||!time_freq251)return 0;
    uint64_t dt=b-a;
    if(dt>=time_freq251*60)return 60000000u;
    return (uint32_t)(dt*1000000ULL/time_freq251);
}
static void timing_stop251(void){
    if(times251){times251->magic=0;UnmapViewOfFile((const void*)times251);}
    if(time_handle251)CloseHandle(time_handle251);
    times251=0;time_handle251=0;time_query251=0;time_id251=0;
    time_prev251=time_freq251=time_now251=0;
}
static void timing_init251(void){
#if defined(WIN) || defined(TIMING251_MOCK)
    if(times251)return;
    HANDLE h=GetModuleHandleA("KERNEL32.dll");
    if(!h)return;
    int (*freq)(uint64_t*)=GetProcAddress(h,"QueryPerformanceFrequency");
    time_query251=GetProcAddress(h,"QueryPerformanceCounter");
    HANDLE (*create)(HANDLE,void*,uint32_t,uint32_t,uint32_t,const char*)=GetProcAddress(h,"CreateFileMappingA");
    if(!create||!time_query251||!freq||!freq(&time_freq251)||!time_freq251||time_freq251>10000000000ULL)return;
    time_handle251=create((HANDLE)(intptr_t)-1,0,4,0,sizeof(Buffer251),"Local\\ViceLAN_Tick_252");
    if(!time_handle251)return;
    times251=(volatile Buffer251*)MapViewOfFile(time_handle251,2,0,0,sizeof(Buffer251));
    if(!times251){timing_stop251();return;}
    time_id251=0;time_prev251=0;
    times251->last=0;times251->cap=CAP251;times251->version=2;
    __atomic_store_n(&times251->magic,0x56323531u,__ATOMIC_RELEASE);
#endif
}
static void timing_start251(void){
    time_hud252=0;
    if(times251&&!time_query251(&time_now251))time_now251=0;
}
static void timing_end251(void){
    if(!times251||!time_now251)return;
    uint64_t end;
    if(!time_query251(&end))return;
    uint32_t id=++time_id251;
    volatile Times251 *s=&times251->row[(id-1)&(CAP251-1)];
    s->seq=0;s->delta_us=interval251(time_prev251,time_now251);
    s->work_us=interval251(time_now251,end)|(time_hud252<<26);
    time_prev251=time_now251;
    __atomic_store_n(&s->seq,id,__ATOMIC_RELEASE);
    __atomic_store_n(&times251->last,id,__ATOMIC_RELEASE);
}
#endif

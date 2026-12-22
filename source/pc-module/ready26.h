#ifndef VICELAN_READY26_H
#define VICELAN_READY26_H
/* A local auto-reset notification is only a wake-up hint. The normal
   mailbox, freshness, sequence and entity checks still authorize each action.
   This header is shared by the two ASIs and instantiated once in each DLL. */
typedef HANDLE (*CreateReady26)(void*,int,int,const char*);
typedef u32 (*WaitReady26)(HANDLE,u32);
static CreateReady26 ready_create26;
static WaitReady26 ready_wait26;
static HANDLE ready_event26;
static u32 ready_retries26;
static void ready_init26(void){
    HANDLE kernel=GetModuleHandleA("KERNEL32.dll");
    if(!kernel)return;
    ready_create26=(CreateReady26)GetProcAddress(kernel,"CreateEventA");
    ready_wait26=(WaitReady26)GetProcAddress(kernel,"WaitForSingleObject");
}
static void ready_close26(void){
    if(ready_event26)CloseHandle(ready_event26);
    ready_event26=0;
    ready_retries26=0;
}
static int ready_probe26(void){
    if(!ready_create26||!ready_wait26)return 1;
    if(!ready_event26){
        /* Register before the first probe to cover both late load and a
           signal sent during the previous session's detach cooldown. */
        ready_event26=ready_create26(0,0,0,READY_NAME26);
        if(!ready_event26)ready_create26=0;
        return 1;
    }
    u32 result=ready_wait26(ready_event26,0); /* never block a game frame */
    if(result==0){ready_retries26=3;return 1;}
    if(result!=258){ /* WAIT_FAILED or unexpected OS return: legacy fallback */
        ready_close26();
        ready_wait26=0;
        return 1;
    }
    if(!ready_retries26)return 0;
    ready_retries26--;
    return 1;
}
#endif

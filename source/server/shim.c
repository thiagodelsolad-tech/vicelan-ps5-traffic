#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <windows.h>
#include <iphlpapi.h>
#include <bcrypt.h>
#include <stdio.h>
#include <math.h>
#include <time.h>
__typeof__(&BCryptGenRandom) vl_BCryptGenRandom=&BCryptGenRandom;
__typeof__(&CloseHandle) vl_CloseHandle=&CloseHandle;
__typeof__(&CreateThread) vl_CreateThread=&CreateThread;
__typeof__(&ExitProcess) vl_ExitProcess=&ExitProcess;
__typeof__(&GetConsoleMode) vl_GetConsoleMode=&GetConsoleMode;
__typeof__(&GetConsoleScreenBufferInfo) vl_GetConsoleScreenBufferInfo=&GetConsoleScreenBufferInfo;
__typeof__(&GetFileAttributesA) vl_GetFileAttributesA=&GetFileAttributesA;
__typeof__(&GetIpAddrTable) vl_GetIpAddrTable=&GetIpAddrTable;
__typeof__(&GetLocalTime) vl_GetLocalTime=&GetLocalTime;
__typeof__(&GetStdHandle) vl_GetStdHandle=&GetStdHandle;
__typeof__(&GetTickCount64) vl_GetTickCount64=&GetTickCount64;
__typeof__(&MultiByteToWideChar) vl_MultiByteToWideChar=&MultiByteToWideChar;
__typeof__(&SetConsoleTitleA) vl_SetConsoleTitleA=&SetConsoleTitleA;
__typeof__(&Sleep) vl_Sleep=&Sleep;
__typeof__(&WSAGetLastError) vl_WSAGetLastError=&WSAGetLastError;
__typeof__(&WSAStartup) vl_WSAStartup=&WSAStartup;
__typeof__(&WriteConsoleW) vl_WriteConsoleW=&WriteConsoleW;
__typeof__(&_time64) vl__time64=&_time64;
__typeof__(&bind) vl_bind=&bind;
__typeof__(&cos) vl_cos=&cos;
__typeof__(&fclose) vl_fclose=&fclose;
__typeof__(&fflush) vl_fflush=&fflush;
__typeof__(&fopen) vl_fopen=&fopen;
__typeof__(&fprintf) vl_fprintf=&fprintf;
__typeof__(&fscanf) vl_fscanf=&fscanf;
__typeof__(&recvfrom) vl_recvfrom=&recvfrom;
__typeof__(&scanf) vl_scanf=&scanf;
__typeof__(&sendto) vl_sendto=&sendto;
__typeof__(&setsockopt) vl_setsockopt=&setsockopt;
__typeof__(&sin) vl_sin=&sin;
__typeof__(&socket) vl_socket=&socket;
__typeof__(&sprintf) vl_sprintf=&sprintf;
__typeof__(&printf) vl_printf=&printf;
unsigned long long vl_micros(void){
 static LARGE_INTEGER f;LARGE_INTEGER t;
 if(!f.QuadPart)QueryPerformanceFrequency(&f);
 QueryPerformanceCounter(&t);
 return (unsigned long long)(t.QuadPart/f.QuadPart*1000000+t.QuadPart%f.QuadPart*1000000/f.QuadPart);
}
#ifdef TESTRUN
#define PAGE258 "Local\\ViceLAN258_test_v1"
#else
#define PAGE258 "Local\\ViceLAN258_traffic_v4"
#endif
void*vl_back(unsigned size){
 HANDLE h=CreateFileMappingA(INVALID_HANDLE_VALUE,0,PAGE_READWRITE,0,size,PAGE258 "_back");
 return h?MapViewOfFile(h,FILE_MAP_ALL_ACCESS,0,0,size):0;
}
void*vl_shared(unsigned size){
 HANDLE h=CreateFileMappingA(INVALID_HANDLE_VALUE,0,PAGE_READWRITE,0,size,PAGE258);
 return h?MapViewOfFile(h,FILE_MAP_ALL_ACCESS,0,0,size):0;
}
void start(void);
#ifdef TESTRUN
void test_start(void);
int main(void){test_start();return 0;}
#else
int main(void){
 HANDLE in=GetStdHandle(STD_INPUT_HANDLE);DWORD m;
 /* A click must not freeze the server window. */
 if(GetConsoleMode(in,&m))SetConsoleMode(in,(m|ENABLE_EXTENDED_FLAGS)&~ENABLE_QUICK_EDIT_MODE);
 start();return 0;
}
#endif

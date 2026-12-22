static U localIP,localMask;
static int testing;
static int privateIP(U a){
 U x=a&255,y=(a>>8)&255;
 return x==10||(x==172&&y>=16&&y<=31)||(x==192&&y==168);
}
static int allowed(U ip){
 if(testing)return (ip&255)==127;
 return privateIP(ip)&&localMask&&((ip^localIP)&localMask)==0&&
        (ip&~localMask)!=0&&(ip&~localMask)!=~localMask;
}
static inline void show(U a){printf("%u.%u.%u.%u",a&255,(a>>8)&255,(a>>16)&255,a>>24);}
typedef struct {U ip,index,mask,broadcast,reasm;H unused,flags;} Row;
typedef struct {U count;Row row[1024];} Table;
static inline int collect(Table*t){
 if(t->count>1024)return 0;
 int n=0;
 for(U i=0;i<t->count;i++){
  Row a=t->row[i];
  U hostbits=~__builtin_bswap32(a.mask);
  if(!privateIP(a.ip)||(a.flags&0xc8)||!a.mask||hostbits<3||(hostbits&(hostbits+1)))continue;
  if(!(a.ip&~a.mask)||(a.ip&~a.mask)==~a.mask)continue;
  int j=0;while(j<n&&t->row[j].ip!=a.ip)j++;
  if(j==n)t->row[n++]=a;
 }
 return n;
}
#ifdef WIN
IMPORT(U,GetIpAddrTable,Table*,U*,int);
static Table adapters;
static U choose(void){
 U size=sizeof(adapters);
 if(GetIpAddrTable(&adapters,&size,0))return 0;
 int n=collect(&adapters);
 if(!n)return 0;
 int option=1;
 if(n>1){
  printf("Select the LAN used by your players.\n");
  for(int j=0;j<n;j++){
   printf("  %d. ",j+1);show(adapters.row[j].ip);printf("\n");
  }
  do{
   printf("Network number: ");fflush(0);
   char line[32];if(scanf("%31s",line)!=1)return 0;
   option=0;
   for(int j=0;line[j];j++){
    if(line[j]<'0'||line[j]>'9'||option>1024){option=0;break;}
    option=option*10+line[j]-'0';
   }
  }while(option<1||option>n);
 }
 localMask=adapters.row[option-1].mask;
 return adapters.row[option-1].ip;
}
#endif

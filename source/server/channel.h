// ViceLAN v2 interoperability. Fixed public LAN seed. Trusted networks only.
// X25519 (RFC 7748) and ChaCha20-Poly1305 (RFC 8439).
typedef unsigned char B;
typedef unsigned short H;
typedef unsigned int U;
typedef unsigned long long U64;
static void copy(void *dst,const void *src,int n){B *d=dst;const B*s=src;while(n-->0)*d++=*s++;}
static void zero(void *dst,int n){B*d=dst;while(n-->0)*d++=0;}
static int eq(const B*a,const B*b,int n){U r=0;while(n-->0)r|=*a++^*b++;return !r;}
static U rd(const B*b){U a;copy(&a,b,4);return a;}
static H rh(const B*b){return b[0]+256*b[1];}
static void put(B*b,U a){copy(b,&a,4);}
static void ph(B*b,H a){copy(b,&a,2);}
typedef struct{U d[17];} Field;
static Field norm(U64 *t){
 for(int i=32;i>=17;i--)t[i-17]+=19*t[i];
 for(int j=0;j<4;j++){
  for(int i=0;i<16;i++){t[i+1]+=t[i]>>15;t[i]&=32767;}
  t[0]+=19*(t[16]>>15);t[16]&=32767;
 }
 Field r;U carry=19;
 for(int i=0;i<17;i++)carry=(carry+t[i])>>15;
 carry*=19;
 for(int i=0;i<17;i++){carry+=t[i];r.d[i]=carry&32767;carry>>=15;}
 return r;
}
static Field mul(Field x,Field y){
 U64 t[33]={0};
 for(int i=0;i<17;i++)for(int j=0;j<17;j++)t[i+j]+=(U64)x.d[i]*y.d[j];
 return norm(t);
}
static Field add(Field x,Field y){U64 t[33]={0};for(int i=0;i<17;i++)t[i]=x.d[i]+y.d[i];return norm(t);}
static Field sub(Field x,Field y){U64 t[33]={0};for(int i=0;i<17;i++)t[i]=x.d[i]+(i?65534:65498)-y.d[i];return norm(t);}
static Field sq(Field x){return mul(x,x);}
static void swap(Field*x,Field*y,U bit){for(int i=0;i<17;i++){U d=(x->d[i]^y->d[i])&-bit;x->d[i]^=d;y->d[i]^=d;}}
static int shared(B*out,const B*pub){
 static const B key[32]={32,87,25,75,0,245,153,96,136,186,187,49,46,85,248,68,6,104,79,108,222,226,41,245,73,1,214,25,16,22,156,78};
 Field base={0},one={{1}},x=one,z={0},w=one,c={{121665}};U prev=0;
 for(int i=0;i<255;i++)base.d[i/15]|=((pub[i/8]>>(i%8))&1)<<(i%15);
 Field y=base;
 for(int i=254;i>=0;i--){
  U bit=(key[i/8]>>(i%8))&1;
  swap(&x,&y,prev^bit);swap(&z,&w,prev^bit);prev=bit;
  Field a=add(x,z),b=sub(x,z),aa=sq(a),bb=sq(b),e=sub(aa,bb);
  Field da=mul(sub(y,w),a),cb=mul(add(y,w),b);
  y=sq(add(da,cb));w=mul(base,sq(sub(da,cb)));
  x=mul(aa,bb);z=mul(e,add(aa,mul(c,e)));
 }
 Field inv=one;
 for(int i=254;i>=0;i--){inv=sq(inv);if(i!=2&&i!=4)inv=mul(inv,z);}
 x=mul(x,inv);zero(out,32);U any=0;
 for(int i=0;i<255;i++){B v=(x.d[i/15]>>(i%15))&1;any|=v;out[i/8]|=v<<(i%8);}
 return any;
}
static U rot(U x,int n){return (x<<n)|(x>>(32-n));}
#define QR(a,b,c,d) a+=b;d=rot(d^a,16);c+=d;b=rot(b^c,12);a+=b;d=rot(d^a,8);c+=d;b=rot(b^c,7)
static void block(B*out,const B*key,U ctr,const B*nonce){
 U orig[16]={0x61707865,0x3320646e,0x79622d32,0x6b206574},x[16];
 copy(orig+4,key,32);orig[12]=ctr;copy(orig+13,nonce,12);copy(x,orig,64);
 for(int j=0;j<10;j++){
  for(int i=0;i<4;i++){QR(x[i],x[i+4],x[i+8],x[i+12]);}
  for(int i=0;i<4;i++){QR(x[i],x[4+((i+1)&3)],x[8+((i+2)&3)],x[12+((i+3)&3)]);}
 }
 for(int i=0;i<16;i++)put(out+4*i,x[i]+orig[i]);
}
static int derive(B*keys,const B*pub){
 B sk[32];if(!shared(sk,pub))return 0;
 block(keys,sk,0,(const B*)"LO1-srv-chan");return 1;
}
static void poly(B*tag,B*key,const B*msg,int n){
 U r[10]={0},a[10]={0};
 for(int i=3;i<16;i+=4)key[i]&=15;
 for(int i=4;i<16;i+=4)key[i]&=252;
 for(int i=0;i<128;i++)r[i/13]|=((key[i/8]>>(i%8))&1)<<(i%13);
 for(;n>0;n-=16,msg+=16){
  U64 t[19]={0};
  for(int i=0;i<128;i++)a[i/13]+=((msg[i/8]>>(i%8))&1)<<(i%13);
  a[9]+=2048;
  for(int i=0;i<10;i++)for(int j=0;j<10;j++)t[i+j]+=(U64)a[i]*r[j];
  for(int i=18;i>=10;i--)t[i-10]+=5*t[i];
  for(int j=0;j<4;j++){
   for(int i=0;i<9;i++){t[i+1]+=t[i]>>13;t[i]&=8191;}
   t[0]+=5*(t[9]>>13);t[9]&=8191;
  }
  for(int i=0;i<10;i++)a[i]=t[i];
 }
 U carry=5;for(int i=0;i<10;i++)carry=(carry+a[i])>>13;
 carry*=5;for(int i=0;i<10;i++){carry+=a[i];a[i]=carry&8191;carry>>=13;}
 zero(tag,16);for(int i=0;i<128;i++)tag[i/8]|=((a[i/13]>>(i%13))&1)<<(i%8);
 carry=0;for(int i=0;i<16;i++){carry+=key[16+i]+tag[i];tag[i]=carry;carry>>=8;}
}
static int packet(B*p,int len,const B*key,int encrypt){
 if(len<0||len>1176||!rd(p+4)||rd(p+4)>=0xffffff00)return 0;
 B nonce[12]={0},ks[64],auth[64],mac[16],buf[1224]={0};
 copy(nonce+4,p+4,4);block(auth,key,0,nonce);
 int pad=(len+15)&~15;
 copy(buf,p,8);put(buf+16+pad,8);put(buf+24+pad,len);
 if(!encrypt){
  copy(buf+16,p+8,len);poly(mac,auth,buf,32+pad);
  if(!eq(mac,p+8+len,16))return 0;
 }
 for(int i=0;i<len;i++){if(!(i%64))block(ks,key,i/64+1,nonce);p[8+i]^=ks[i%64];}
 if(encrypt){copy(buf+16,p+8,len);poly(p+8+len,auth,buf,32+pad);}
 return 1;
}

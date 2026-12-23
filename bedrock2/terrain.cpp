#include <cmath>
#include <algorithm>
using namespace std;
struct C{float r,g,b;C operator+(C a){return {r+a.r,g+a.g,b+a.b};}C operator*(float a){return {r*a,g*a,b*a};}};
float sat(float x){return clamp(x,0.f,1.f);}
C mix(C a,C b,float x){x=sat(x);return a*(1-x)+b*x;}
static float grain[1024*1024];
extern "C" void seed(){unsigned v=942;for(float &x:grain){v=v*1664525+1013904223;x=(v>>8)/16777216.f-.5;}}
float n(float x,float y){
 int i=floorf(x),j=floorf(y);x-=i;y-=j;
 float *a=grain+(j&1023)*1024,*b=grain+((j+1)&1023)*1024;
 int k=(i+1)&1023;i&=1023;
 return (a[i]*(1-x)+a[k]*x)*(1-y)+(b[i]*(1-x)+b[k]*x)*y;}
extern "C" void paint(unsigned char*out,unsigned short*data,int w,int h,int mode,float t,float cx,float cy,float span,float tilt,float angle,float drop){
 float co=cosf(angle),si=sinf(angle);
 #pragma omp parallel for num_threads(2)
 for(int j=0;j<h;j++){
 float v=(j+.5f-h*.5f)/w,q=1+v*tilt;
 for(int i=0;i<w;i++){
 float u=(i+.5f)/w-.5f,X=u*span/q,Y=v*span*(1+tilt*.45f)/q,x=cx+X*co-Y*si,y=cy+X*si+Y*co;
 float a=n(x*.12,y*.12),b=n(x*.73,y*.73),f=n(x*3,y*3),s=n(x*12,y*12),g=n(x*53,y*53),noise=a*35+b*24+f*19+s*16+g*14;
 float d=0,shade=0;
 if(mode==0){
 float px=clamp((x+94)*320,.01f,6398.f),py=clamp((50+y/1.4f)*448,.01f,4478.f);
 int ix=px,iy=py;float r=px-ix,l=py-iy;auto p=data+iy*6400+ix;
 d=((p[0]*(1-r)+p[1]*r)*(1-l)+(p[6400]*(1-r)+p[6401]*r)*l)*.01f;
 shade=clamp((p[6401]-data[max(0,iy-1)*6400+max(0,ix-1)])*.05f,-42.f,44.f);
 }else if(mode==1)d=x*.58f+.45f*sinf(y*.39)+.18*b;
 else d=36.8f+y*.045f+a*.35+b*.14;
 float z=d-drop;
 C land=mix({55,84,62},{154,151,92},.47+a*.8+b*.31);
 if(mode==2)land=mix({107,105,63},{197,166,108},.55+a+b*.55);
 if(mode!=2&&d>0)land=mix({209,183,131},{147,108,75},d/38);
 land=land+C{1,.96,.84}*(noise+shade);
 float waves=n(x*18+t*.54,y*94+t*.7)+.6*n(x*47-t,y*202);
 C water=mix({62,187,177},{14,88,115},z/(mode==1?3:14));
 water=mix(water,{6,36,69},z/78)+C{1,1,1}*(waves*14+shade*.12+noise*.17);
 if(mode==1)water=water+C{1,.94,.79}*(sat((waves-.34)*6)*130*sat(1-abs(u-.24+v*.24)*5));
 C c=mix(land,water,z*6+.5);
 if(mode!=2&&d>0)c=mix(c,{240,238,195},.65f*sat(1-abs(z)*4));
 if(mode==2&&t<36){
 float light=abs(n(x*1.6+t*.32,y*1.7)+n(x*.85,y*1.2+t*.18));
 c=mix({21,87,98},{67,157,159},.5+a+b*.4)+C{1,1,.84}*(noise+35*sat(1-light*10));
 }
 if(mode==3)c=mix(land,{214,239,240},sat((a*.5+b*.12-y*.11+drop)*6)) + C{1,1,1}*noise;
 c=mix(c,mode==2&&t<36?C{10,73,87}:C{208,220,208},sat(-v*tilt*1.4-.04)*.85);
 c=c*(1.04-.56*(u*u+v*v));auto o=out+(w*j+i)*3;
 o[0]=clamp(c.r,0.f,255.f);o[1]=clamp(c.g,0.f,255.f);o[2]=clamp(c.b,0.f,255.f);
 }}}

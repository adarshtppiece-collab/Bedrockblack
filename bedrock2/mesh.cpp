#include <cmath>
#include <algorithm>
using namespace std;
extern "C" void mesh(unsigned char*im,float*z,int w,int h,float*v,int*f,int n,float*uv,unsigned char*tex,int size,float R,float G,float B){
 for(int i=0;i<n;i++,f+=3,uv+=6){
 auto a=v+3*f[0],b=v+3*f[1],c=v+3*f[2];
 float x=b[0]-a[0],y=b[1]-a[1],u=c[0]-a[0],l=c[1]-a[1],det=x*l-y*u;
 if(abs(det)<.001)continue;
 float d=b[2]-a[2],e=c[2]-a[2],nx=y*e-d*l,ny=d*u-x*e;
 float light=.54+.68*abs((-.47*nx-.76*ny+.44*det)/sqrt(nx*nx+ny*ny+det*det));
 for(int j=max(0,(int)min({a[1],b[1],c[1]}));j<=min(h-1,(int)max({a[1],b[1],c[1]}));j++)
 for(int k=max(0,(int)min({a[0],b[0],c[0]}));k<=min(w-1,(int)max({a[0],b[0],c[0]}));k++){
 float X=k-a[0],Y=j-a[1],r=(X*l-Y*u)/det,s=(Y*x-X*y)/det,t=1-r-s;
 if(min({r,s,t})<-.00001)continue;
 int p=j*w+k;float D=a[2]+r*d+s*e;if(z[p]>=D)continue;
 int U=int((uv[0]*t+uv[2]*r+uv[4]*s)*size)&(size-1),V=int((uv[1]*t+uv[3]*r+uv[5]*s)*size)&(size-1);
 auto T=tex+4*(V*size+U);if(T[3]<96)continue;
 z[p]=D;for(int q=0;q<3;q++)im[3*p+q]=clamp(8+T[q]*light*(q==0?R:q==1?G:B),0.f,255.f);
 }}}

#include <vector>
#include <cmath>
#include <algorithm>
#include <fstream>
#include <cstdint>
#include <cstring>
using namespace std;

struct V{float x,y,z; V operator+(V a)const{return {x+a.x,y+a.y,z+a.z};} V operator-(V a)const{return {x-a.x,y-a.y,z-a.z};} V operator*(float s)const{return {x*s,y*s,z*s};}};
float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
V cross(V a,V b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
V unit(V a){return a*(1.f/sqrtf(dot(a,a)+1e-18f));}

struct P{V p;float u,v;};
struct Tex{unsigned w,h;vector<unsigned char> a;};
struct T{P p[3];float c[3];int tid;};
struct Model{vector<T> t;};

int currentScreen=-1;
vector<Tex> tex;
vector<Model> models;
vector<T> tris;

struct Cam{V pos,r,u,d;float s,cx,cy;};
int W,H;
uint32_t* buf;
vector<float> depths,shadow;
Cam cam,light;
V sun=unit({-0.52f,-0.58f,0.88f});
V fillDir=unit({0.65f,-0.35f,0.45f});
constexpr int SW=1024;
int isIndoor=0;

Cam camera(V pos,V focus,float s,float cx,float cy){
 V d=unit(focus-pos),r=unit(cross(d,{0,0,1}));
 return {pos,r,cross(r,d),d,s,cx,cy};
}
V pr(V p,Cam c){V q=p-c.pos;return {c.cx+dot(q,c.r)*c.s,c.cy-dot(q,c.u)*c.s,dot(q,c.d)};}

extern "C" int load_model(const char* file){
 ifstream f(file,ios::binary);if(!f)return -1;
 unsigned n,m;f.read((char*)&n,4);f.read((char*)&m,4);
 unsigned off=tex.size();
 for(unsigned i=0;i<m;i++){
  Tex a;f.read((char*)&a.w,4);f.read((char*)&a.h,4);
  a.a.resize(a.w*a.h*3);f.read((char*)a.a.data(),a.a.size());
  tex.push_back(move(a));
 }
 Model o;o.t.resize(n);f.read((char*)o.t.data(),n*sizeof(T));
 if(!f)return -1;
 for(auto &v:o.t)if(v.tid>=0)v.tid+=off;
 models.push_back(move(o));
 return models.size()-1;
}

extern "C" void begin(uint32_t* b,int w,int h,float px,float py,float pz,float cx,float cy,float cz,float extent,int indoor){
 buf=b;W=w;H=h;isIndoor=indoor;
 depths.assign(W*H,1e10f);tris.clear();
 cam=camera({px,py,pz},{cx,cy,cz},w/extent,w*.5f,h*.5f);
 light=camera(V{cx,cy,cz}+sun*90,{cx,cy,cz},SW/max(2.0f,extent*2.1f),SW*.5f,SW*.5f);
 for(int y=0;y<H;y++){
  float a=float(y)/H;
  int r,g,bl;
  if(indoor){
   r=int(242-14*a);g=int(235-15*a);bl=int(222-16*a);
  }else{
   r=int(48+124*a);g=int(142+82*a);bl=int(238+12*a);
  }
  uint32_t col=0xff000000|(r<<16)|(g<<8)|bl;
  uint32_t* row=buf+y*W;
  for(int x=0;x<W;x++)row[x]=col;
 }
}

void make(V a,V b,V c,unsigned color){
 T t={{{a,0,0},{b,0,0},{c,0,0}},{float((color>>16)&255)/255.f,float((color>>8)&255)/255.f,float(color&255)/255.f},-1};
 tris.push_back(t);
}
V rot(V p,float angle){float c=cosf(angle),s=sinf(angle);return {c*p.x-s*p.y,s*p.x+c*p.y,p.z};}

extern "C" void model(int id,float x,float y,float z,float s,float yaw,float zclip){
 if(id<0)return;
 float c=cosf(yaw),d=sinf(yaw);
 for(auto a:models[id].t){
  if(zclip>0&&(a.p[0].p.z>zclip||a.p[1].p.z>zclip||a.p[2].p.z>zclip))continue;
  for(P& v:a.p){V p=v.p*s;v.p={p.x*c-p.y*d+x,p.x*d+p.y*c+y,p.z+z};}
  tris.push_back(a);
 }
}

extern "C" void box(float x,float y,float z,float a,float b,float c,float yaw,float pitch,unsigned col){
 V vs[8];
 for(int i=0;i<8;i++){
  V p{((i&1)?1:-1)*a/2,((i&2)?1:-1)*b/2,((i&4)?1:-1)*c/2};
  float cs=cosf(pitch),sn=sinf(pitch);
  p={p.x,p.y*cs-p.z*sn,p.y*sn+p.z*cs};
  vs[i]=rot(p,yaw)+V{x,y,z};
 }
 int f[6][4]={{0,2,3,1},{4,5,7,6},{0,1,5,4},{2,6,7,3},{0,4,6,2},{1,3,7,5}};
 for(auto &g:f){make(vs[g[0]],vs[g[1]],vs[g[2]],col);make(vs[g[0]],vs[g[2]],vs[g[3]],col);}
}

extern "C" void cylinder(float x,float y,float z,float rx,float ry,float h,int axis,unsigned col){
 int n=14;V center{x,y,z};
 auto point=[&](int i,float q){float a=i*6.2831853f/n;V p{rx*cosf(a),ry*sinf(a),q};if(axis==1)p={p.x,p.z,p.y};return p+center;};
 V bot=center,top=center;
 if(axis==1){bot.y-=h/2;top.y+=h/2;}else{bot.z-=h/2;top.z+=h/2;}
 for(int i=0;i<n;i++){
  V a=point(i,-h/2),b=point(i+1,-h/2),c=point(i+1,h/2),d=point(i,h/2);
  make(a,b,c,col);make(a,c,d,col);make(top,d,c,col);make(bot,b,a,col);
 }
}

extern "C" void ellipsoid(float x,float y,float z,float a,float b,float c,unsigned col){
 auto p=[&](int i,int j){float ph=i*6.2831853f/12,th=j*3.14159265f/6;return V{x+a*cosf(ph)*sinf(th),y+b*sinf(ph)*sinf(th),z+c*cosf(th)};};
 for(int i=0;i<12;i++)for(int j=0;j<6;j++){V a0=p(i,j),b0=p(i+1,j),c0=p(i+1,j+1),d0=p(i,j+1);make(a0,b0,c0,col);make(a0,c0,d0,col);}
}

extern "C" void triangle(float ax,float ay,float az,float bx,float by,float bz,float cx,float cy,float cz,unsigned col){
 make({ax,ay,az},{bx,by,bz},{cx,cy,cz},col);
}

void raster(const T& t,bool sh){
 Cam C=sh?light:cam;int w=sh?SW:W,h=sh?SW:H;
 V a=pr(t.p[0].p,C),b=pr(t.p[1].p,C),c=pr(t.p[2].p,C);
 float area=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);
 if(fabsf(area)<.04f)return;
 int xl=max(0,(int)ceilf(min({a.x,b.x,c.x})-.5f)),xh=min(w-1,(int)floorf(max({a.x,b.x,c.x})-.5f));
 int yl=max(0,(int)ceilf(min({a.y,b.y,c.y})-.5f)),yh=min(h-1,(int)floorf(max({a.y,b.y,c.y})-.5f));
 if(xl>xh||yl>yh)return;
 float inv=1.f/area,dx=(c.y-a.y)*inv,dy=-(c.x-a.x)*inv,ex=-(b.y-a.y)*inv,ey=(b.x-a.x)*inv;
 V n=unit(cross(t.p[1].p-t.p[0].p,t.p[2].p-t.p[0].p));
 if(dot(n,C.d)>0)n=n*-1.f;

 float ndl=max(0.f,dot(n,sun));
 float ndf=max(0.f,dot(n,fillDir));
 float hemi=0.5f+0.5f*n.z;
 float lr=0.58f + 0.44f*ndl + 0.08f*ndf + 0.08f*hemi;
 float lg=0.59f + 0.41f*ndl + 0.09f*ndf + 0.08f*hemi;
 float lb=0.63f + 0.36f*ndl + 0.12f*ndf + 0.09f*hemi;

 V sa,sb,sc;
 if(!sh){sa=pr(t.p[0].p,light);sb=pr(t.p[1].p,light)-sa;sc=pr(t.p[2].p,light)-sa;}
 float u0=t.p[0].u,v0=t.p[0].v,du=t.p[1].u-u0,dv=t.p[1].v-v0,eu=t.p[2].u-u0,ev=t.p[2].v-v0;
 float bias=max(.010f, .0035f*W/cam.s);

 for(int y=yl;y<=yh;y++){
  float p=(xl+.5f-a.x)*dx+(y+.5f-a.y)*dy,q=(xl+.5f-a.x)*ex+(y+.5f-a.y)*ey;
  for(int x=xl;x<=xh;x++,p+=dx,q+=ex){
   if(p<-.0001f||q<-.0001f||p+q>1.0001f)continue;
   float z=a.z+(b.z-a.z)*p+(c.z-a.z)*q;int i=y*w+x;
   if(sh){if(z<shadow[i])shadow[i]=z;continue;}
   if(z>=depths[i])continue;depths[i]=z;

   float sr=lr,sg=lg,sb2=lb;
   if(t.tid==currentScreen && currentScreen>=0){
    sr=sg=sb2=1.0f;
   }else{
    V s=sa+sb*p+sc*q;int X=(int)s.x,Y=(int)s.y;
    if(X>=1&&Y>=1&&X<SW-1&&Y<SW-1){
     float count=0;
     for(int j=0;j<2;j++)for(int k=0;k<2;k++)
      if(s.z>shadow[(Y+j)*SW+X+k]+bias)count+=.25f;
     float shf=1.f-0.28f*count;
     sr*=shf; sg*=shf; sb2*=1.f-0.22f*count;
    }
   }
   float r=t.c[0],g=t.c[1],bl=t.c[2];
   if(t.tid>=0){
    auto &im=tex[t.tid];
    float u=u0+du*p+eu*q,v=v0+dv*p+ev*q;
    u-=floorf(u);v-=floorf(v);
    int ix=min(im.w-1,(unsigned)(u*im.w)),iy=min(im.h-1,(unsigned)(v*im.h));
    auto *pix=&im.a[(iy*im.w+ix)*3];
    r*=pix[0]/255.f;g*=pix[1]/255.f;bl*=pix[2]/255.f;
   }
   float fog=isIndoor ? 0.f : clamp((z-75.f)/120.f,0.f,.35f);
   int R=clamp(int(r*255.f*sr*(1-fog)+165*fog),0,255);
   int G=clamp(int(g*255.f*sg*(1-fog)+205*fog),0,255);
   int B=clamp(int(bl*255.f*sb2*(1-fog)+238*fog),0,255);
   buf[i]=0xff000000|(R<<16)|(G<<8)|B;
  }
 }
}

extern "C" void finish(){
 shadow.assign(SW*SW,1e10f);
 for(const auto &t:tris)raster(t,true);
 for(const auto &t:tris)raster(t,false);
}

extern "C" void project(float x,float y,float z,float* out){V p=pr({x,y,z},cam);out[0]=p.x;out[1]=p.y;out[2]=p.z;}

extern "C" void bevel(float x,float y,float z,float a,float b,float c,float yaw,float pitch,float radius,unsigned col){
 float h[3]={a/2,b/2,c/2};float r=min(radius,min({h[0],h[1],h[2]})*.98f);
 auto p=[&](float X,float Y,float Z){float cs=cosf(pitch),sn=sinf(pitch);return rot({X,Y*cs-Z*sn,Y*sn+Z*cs},yaw)+V{x,y,z};};
 auto point=[&](int ax,int ay,int az,float X,float Y,float Z){return p(ax*(h[0]-r)+r*X,ay*(h[1]-r)+r*Y,az*(h[2]-r)+r*Z);};
 auto quad=[&](V A,V B,V C,V D){make(A,B,C,col);make(A,C,D,col);};
 for(int s:{-1,1}){
  quad(point(s,-1,-1,s,0,0),point(s,1,-1,s,0,0),point(s,1,1,s,0,0),point(s,-1,1,s,0,0));
  quad(point(-1,s,-1,0,s,0),point(1,s,-1,0,s,0),point(1,s,1,0,s,0),point(-1,s,1,0,s,0));
  quad(point(-1,-1,s,0,0,s),point(1,-1,s,0,0,s),point(1,1,s,0,0,s),point(-1,1,s,0,0,s));
 }
 for(int a0:{-1,1})for(int b0:{-1,1}){
  quad(point(a0,b0,-1,a0,0,0),point(a0,b0,1,a0,0,0),point(a0,b0,1,0,b0,0),point(a0,b0,-1,0,b0,0));
  quad(point(a0,-1,b0,a0,0,0),point(a0,1,b0,a0,0,0),point(a0,1,b0,0,0,b0),point(a0,-1,b0,0,0,b0));
  quad(point(-1,a0,b0,0,a0,0),point(1,a0,b0,0,a0,0),point(1,a0,b0,0,0,b0),point(-1,a0,b0,0,0,b0));
  for(int c0:{-1,1})make(point(a0,b0,c0,a0,0,0),point(a0,b0,c0,0,b0,0),point(a0,b0,c0,0,0,c0),col);
 }
}

extern "C" int screen_texture(int w,int h,const uint32_t* pixels,int id){
 if(id<0){id=tex.size();tex.emplace_back();}
 currentScreen=id;auto &a=tex[id];a.w=w;a.h=h;a.a.resize(w*h*3);
 for(int i=0;i<w*h;i++){a.a[3*i]=(pixels[i]>>16)&255;a.a[3*i+1]=(pixels[i]>>8)&255;a.a[3*i+2]=pixels[i]&255;}
 return id;
}

extern "C" void screen_quad(int id,float ax,float ay,float az,float bx,float by,float bz,float cx,float cy,float cz,float dx,float dy,float dz){
 T a={{{{ax,ay,az},0,0},{{bx,by,bz},.9999f,0},{{cx,cy,cz},.9999f,.9999f}},{1,1,1},id};
 T b={{{{ax,ay,az},0,0},{{cx,cy,cz},.9999f,.9999f},{{dx,dy,dz},0,.9999f}},{1,1,1},id};
 tris.push_back(a);tris.push_back(b);
}

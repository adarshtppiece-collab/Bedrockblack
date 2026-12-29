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
struct P{V p;float u,v;};struct Tex{unsigned w,h;vector<unsigned char> a;};
struct T{P p[3];float c[3];int tid;};struct Model{vector<T> t;};
vector<Tex> tex;vector<Model> models;vector<T> tris;
struct Cam{V pos,r,u,d;float s,cx,cy;};
int W,H;uint32_t* buf;vector<float> depths,shadow;Cam cam,light;
V sun=unit({-0.57,-0.55,0.9});constexpr int SW=768;
Cam camera(V pos,V focus,float s,float cx,float cy){
 V d=unit(focus-pos),r=unit(cross(d,{0,0,1}));return {pos,r,cross(r,d),d,s,cx,cy};
}
V pr(V p,Cam c){V q=p-c.pos;return {c.cx+dot(q,c.r)*c.s,c.cy-dot(q,c.u)*c.s,dot(q,c.d)};}
extern "C" int load_model(const char* file){ifstream f(file,ios::binary);if(!f)return -1;unsigned n,m;f.read((char*)&n,4);f.read((char*)&m,4);unsigned off=tex.size();for(unsigned i=0;i<m;i++){Tex a;f.read((char*)&a.w,4);f.read((char*)&a.h,4);a.a.resize(a.w*a.h*3);f.read((char*)a.a.data(),a.a.size());tex.push_back(move(a));}Model o;o.t.resize(n);f.read((char*)o.t.data(),n*sizeof(T));if(!f)return -1;for(auto &v:o.t)if(v.tid>=0)v.tid+=off;models.push_back(move(o));return models.size()-1;}
extern "C" void begin(uint32_t* b,int w,int h,float px,float py,float pz,float cx,float cy,float cz,float extent,int indoor){
 buf=b;W=w;H=h;depths.assign(W*H,1e10f);tris.clear();cam=camera({px,py,pz},{cx,cy,cz},w/extent,w*.5f,h*.5f);
 light=camera(V{cx,cy,cz}+sun*90,{cx,cy,cz},SW/max(15.f,extent*2.3f),SW*.5f,SW*.5f);
 for(int y=0;y<H;y++){float a=float(y)/H;int r,g,b;if(indoor){r=216;g=218;b=212;}else{r=116+76*a;g=182+31*a;b=217+12*a;}for(int x=0;x<W;x++)buf[y*W+x]=0xff000000|(r<<16)|(g<<8)|b;}
}
void make(V a,V b,V c,unsigned color){T t={{{a,0,0},{b,0,0},{c,0,0}},{float((color>>16)&255)/255,float((color>>8)&255)/255,float(color&255)/255},-1};tris.push_back(t);}
V rot(V p,float angle){float c=cosf(angle),s=sinf(angle);return {c*p.x-s*p.y,s*p.x+c*p.y,p.z};}
extern "C" void model(int id,float x,float y,float z,float s,float yaw,float zclip){
 if(id<0)return;V k{x,y,z};float c=cosf(yaw),d=sinf(yaw);
 for(auto a:models[id].t){if(zclip>0&&(a.p[0].p.z>zclip||a.p[1].p.z>zclip||a.p[2].p.z>zclip))continue;
  for(P& v:a.p){V p=v.p*s;v.p={p.x*c-p.y*d+x,p.x*d+p.y*c+y,p.z+z};}tris.push_back(a);
 }
}
extern "C" void box(float x,float y,float z,float a,float b,float c,float yaw,float pitch,unsigned col){
 V vs[8];for(int i=0;i<8;i++){V p{((i&1)?1:-1)*a/2,((i&2)?1:-1)*b/2,((i&4)?1:-1)*c/2};float cs=cosf(pitch),sn=sinf(pitch);p={p.x,p.y*cs-p.z*sn,p.y*sn+p.z*cs};vs[i]=rot(p,yaw)+V{x,y,z};}
 int f[6][4]={{0,2,3,1},{4,5,7,6},{0,1,5,4},{2,6,7,3},{0,4,6,2},{1,3,7,5}};
 for(auto &g:f){make(vs[g[0]],vs[g[1]],vs[g[2]],col);make(vs[g[0]],vs[g[2]],vs[g[3]],col);}
}
extern "C" void cylinder(float x,float y,float z,float rx,float ry,float h,int axis,unsigned col){int n=12;V center{x,y,z};auto point=[&](int i,float q){float a=i*6.2831853f/n;V p{rx*cosf(a),ry*sinf(a),q};if(axis==1)p={p.x,p.z,p.y};return p+center;};V bot=point(0,-h/2),top=point(0,h/2);bot=center;top=center;if(axis==1){bot.y-=h/2;top.y+=h/2;}else{bot.z-=h/2;top.z+=h/2;}for(int i=0;i<n;i++){V a=point(i,-h/2),b=point(i+1,-h/2),c=point(i+1,h/2),d=point(i,h/2);make(a,b,c,col);make(a,c,d,col);make(top,d,c,col);make(bot,b,a,col);}}
extern "C" void ellipsoid(float x,float y,float z,float a,float b,float c,unsigned col){
 auto p=[&](int i,int j){float ph=i*6.2831853f/10,th=j*3.14159265f/6;return V{x+a*cosf(ph)*sinf(th),y+b*sinf(ph)*sinf(th),z+c*cosf(th)};};
 for(int i=0;i<10;i++)for(int j=0;j<6;j++){V a=p(i,j),b=p(i+1,j),c=p(i+1,j+1),d=p(i,j+1);make(a,b,c,col);make(a,c,d,col);}
}
extern "C" void triangle(float ax,float ay,float az,float bx,float by,float bz,float cx,float cy,float cz,unsigned col){make({ax,ay,az},{bx,by,bz},{cx,cy,cz},col);}
void raster(const T& t,bool sh){
 Cam C=sh?light:cam;int w=sh?SW:W,h=sh?SW:H;V a=pr(t.p[0].p,C),b=pr(t.p[1].p,C),c=pr(t.p[2].p,C);
 float area=(b.x-a.x)*(c.y-a.y)-(b.y-a.y)*(c.x-a.x);if(fabsf(area)<.04f)return;
 int xl=max(0,(int)ceilf(min({a.x,b.x,c.x})-.5f)),xh=min(w-1,(int)floorf(max({a.x,b.x,c.x})-.5f));
 int yl=max(0,(int)ceilf(min({a.y,b.y,c.y})-.5f)),yh=min(h-1,(int)floorf(max({a.y,b.y,c.y})-.5f));if(xl>xh||yl>yh)return;
 float inv=1/area,dx=(c.y-a.y)*inv,dy=-(c.x-a.x)*inv,ex=-(b.y-a.y)*inv,ey=(b.x-a.x)*inv;
 V n=unit(cross(t.p[1].p-t.p[0].p,t.p[2].p-t.p[0].p));float lit=.79f+.28f*max(0.f,dot(n,sun));if(dot(n,C.d)>0)lit=.79f+.28f*max(0.f,-dot(n,sun));
 V sa,sb,sc;if(!sh){sa=pr(t.p[0].p,light);sb=pr(t.p[1].p,light)-sa;sc=pr(t.p[2].p,light)-sa;}
 float u0=t.p[0].u,v0=t.p[0].v,du=t.p[1].u-u0,dv=t.p[1].v-v0,eu=t.p[2].u-u0,ev=t.p[2].v-v0;
 for(int y=yl;y<=yh;y++){float p=(xl+.5f-a.x)*dx+(y+.5f-a.y)*dy,q=(xl+.5f-a.x)*ex+(y+.5f-a.y)*ey;for(int x=xl;x<=xh;x++,p+=dx,q+=ex){if(p<-.0001f||q<-.0001f||p+q>1.0001f)continue;
 float z=a.z+(b.z-a.z)*p+(c.z-a.z)*q;int i=y*w+x;
 if(sh){if(z<shadow[i])shadow[i]=z;continue;}if(z>=depths[i])continue;depths[i]=z;
 float shade=lit;V s=sa+sb*p+sc*q;int X=(int)s.x,Y=(int)s.y;if(X>=1&&Y>=1&&X<SW-1&&Y<SW-1){float count=0;for(int j=0;j<2;j++)for(int k=0;k<2;k++)if(s.z>shadow[(Y+j)*SW+X+k]+.19f)count+=.25f;shade*=1-.22f*count;}
 float r=t.c[0],g=t.c[1],bl=t.c[2];if(t.tid>=0){auto &im=tex[t.tid];float u=u0+du*p+eu*q,v=v0+dv*p+ev*q;u-=floorf(u);v-=floorf(v);int ix=min(im.w-1,(unsigned)(u*im.w)),iy=min(im.h-1,(unsigned)(v*im.h));auto *pix=&im.a[(iy*im.w+ix)*3];r*=pix[0]/255.f;g*=pix[1]/255.f;bl*=pix[2]/255.f;}
 float fog=clamp((z-65.f)/100.f,0.f,.48f);
 int R=clamp(int(r*255*shade*(1-fog)+173*fog),0,255),G=clamp(int(g*255*shade*(1-fog)+192*fog),0,255),B=clamp(int(bl*255*shade*(1-fog)+197*fog),0,255);buf[i]=0xff000000|(R<<16)|(G<<8)|B;
 }}
}
extern "C" void finish(){shadow.assign(SW*SW,1e10f);for(const auto &t:tris)raster(t,true);for(const auto &t:tris)raster(t,false);}
extern "C" void project(float x,float y,float z,float* out){V p=pr({x,y,z},cam);out[0]=p.x;out[1]=p.y;out[2]=p.z;}

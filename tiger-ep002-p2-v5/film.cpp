#include<bits/stdc++.h>
using namespace std;
extern "C"{
using C=void*;
C cairo_image_surface_create_for_data(unsigned char*,int,int,int,int);
C cairo_create(C);
void cairo_destroy(C);void cairo_surface_destroy(C);void cairo_scale(C,double,double);
void cairo_set_source_rgba(C,double,double,double,double);void cairo_arc(C,double,double,double,double,double);void cairo_fill(C);void cairo_move_to(C,double,double);void cairo_line_to(C,double,double);void cairo_stroke(C);void cairo_set_line_width(C,double);void cairo_set_font_size(C,double);void cairo_select_font_face(C,const char*,int,int);void cairo_show_text(C,const char*);
}
using F=float;
const F pi=3.14159265;
F sat(F t){return min(1.f,max(0.f,t));}
F s(F a,F b,F t){F q=sat((t-a)/(b-a));return q*q*(3-2*q);}
struct V{
 F x=0,y=0,z=0;
 V operator+(V b)const{return{x+b.x,y+b.y,z+b.z};}
 V operator-(V b)const{return{x-b.x,y-b.y,z-b.z};}
 V operator*(F a)const{return{x*a,y*a,z*a};}
 F dot(V b){return x*b.x+y*b.y+z*b.z;}
 V cross(V b){return{y*b.z-z*b.y,z*b.x-x*b.z,x*b.y-y*b.x};}
 V unit(){return *this*(1/sqrtf(dot(*this)+1e-15));}
};
V rgb(int c){return{F(c>>16&255),F(c>>8&255),F(c&255)};}
V mix(V a,V b,F t){return a+(b-a)*sat(t);}
unsigned seed;
F r(){seed=seed*1664525+1013904223;return (seed>>8)/16777216.f;}
#include "clock.inc"
int W,H,beat,frame;F T,U,clockT;
F sq(F x){return x*x;}
F B(F a,F b){return s(a,b,U);}
F E(int a,int b){return s(at[a],at[b],T);}
F G(int a,int b){return sat((T-at[a])/(at[b]-at[a]));}
F hsh(int i,int j){unsigned x=i*256781u+j*1873011u;x=(x^(x>>16))*0x7feb352du;x=(x^(x>>15))*0x846ca68bu;return (x>>8)*5.96046448e-8f;}
F noise(F x,F y){
 int i=floorf(x),j=floorf(y);x=s(0,1,x-i);y=s(0,1,y-j);
 return (1-y)*((1-x)*hsh(i,j)+x*hsh(i+1,j))+y*((1-x)*hsh(i,j+1)+x*hsh(i+1,j+1));}
V eye,D,X,Y,aim;F foc,dist,span,aperture;
V sun=V{-.46,.82,-.32}.unit();
V crossY{0,1,0};
F len(V v){return sqrtf(v.dot(v));}
V rotate(V p,F a){return {p.x*cosf(a)+p.z*sinf(a),p.y,p.z*cosf(a)-p.x*sinf(a)};}
void camera(V p,F w,F az,F el,F radius,F blur=1){
 eye=p+V{cosf(el)*sinf(az),sinf(el),cosf(el)*cosf(az)}*radius;
 aim=p;span=w;dist=radius;D=(p-eye).unit();X=D.cross(crossY).unit();Y=X.cross(D);foc=radius*W/w;aperture=blur;}
V project(V p){p=p-eye;F z=p.dot(D);return {.5f*W+foc*p.dot(X)/z,.5f*H-foc*p.dot(Y)/z,z};}
bool visible(V p,F radius){
 V d=p-eye;F z=d.dot(D);return z+radius>.03&&abs(d.dot(X))<radius+(z+radius)*W*.5/foc&&abs(d.dot(Y))<radius+(z+radius)*H*.5/foc;}
vector<V> pixels,uv,buf;
vector<F> depth;
vector<int> mat;
vector<unsigned> out;
enum{BASIC,BARK,FLOOR,PELT,FACE,LEGS,TAIL,DEER,GREEN,EYE,SHELL,BLACK,IRIS,LEAVES,LIGHT,TRAP};
int id=0;
struct P{V p,u;};
struct Q{V p,u;F l;};
Q px(P p,F light){return {project(p.p),p.u,light};}
P pos(V p){return {p,p};}
F lum(V p,V n){
 if(n.dot(eye-p)<0)n=n*(-1);
 return .53+.45*max(0.f,n.dot(sun))+.165*n.y+.16*powf(1-abs(n.dot((eye-p).unit())),3);}
unsigned char* cutout=nullptr;
void tri(Q A,Q B,Q C,V col,int tag){
 V a=A.p,b=B.p,c=C.p;
 if(min({a.z,b.z,c.z})<.025)return;
 int x0=max(0,int(min({a.x,b.x,c.x}))),x1=min(W-1,int(max({a.x,b.x,c.x})));
 int y0=max(0,int(min({a.y,b.y,c.y}))),y1=min(H-1,int(max({a.y,b.y,c.y})));
 if(x0>x1||y0>y1)return;
 F az=1/a.z,bz=1/b.z,cz=1/c.z;
 b=b-a;c=c-a;F det=b.x*c.y-c.x*b.y;if(abs(det)<.0001)return;
 for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++){
 F dx=x+.5-a.x,dy=y+.5-a.y,u=(dx*c.y-dy*c.x)/det,v=(dy*b.x-dx*b.y)/det,w=1-u-v;
 if(min({u,v,w})<-.00001)continue;
 u*=bz;v*=cz;w*=az;F z=1/(u+v+w);
 int k=y*W+x;if(z>=depth[k])continue;
 V tex=(A.u*w+B.u*u+C.u*v)*z;
 if(cutout&&cutout[clamp(int(tex.y*512),0,511)*512+clamp(int(tex.x*512),0,511)]<132)continue;
 depth[k]=z;mat[k]=tag+id*32;uv[k]=tex;
 pixels[k]=col*((A.l*w+B.l*u+C.l*v)*z);}}
void quad(V a,V b,V c,V d,int color,int tag=0,F gain=1){
 F l=lum(a,(b-a).cross(d-a).unit())*gain;
 Q A=px(pos(a),l),B=px(pos(b),l),C=px(pos(c),l),D=px(pos(d),l);
 tri(A,B,C,rgb(color),tag);tri(A,C,D,rgb(color),tag);}
template<class Fun>void mesh(int m,int n,int color,int tag,Fun fn){
 static vector<P> pts;static vector<Q> raster;
 int count=(n+1)*(m+1);
 pts.resize(count);raster.resize(count);
 for(int i=0;i<=m;i++)for(int j=0;j<=n;j++)pts[i*(n+1)+j]=fn(F(i)/m,2*pi*j/n);
 for(int i=0;i<=m;i++)for(int j=0;j<=n;j++){
 int k=i*(n+1)+j;
 V r=pts[k+(i<m?n+1:0)].p-pts[k-(i?n+1:0)].p;
 V b=pts[k+(j<n?1:1-n)].p-pts[k-(j?1:1-n)].p;
 V normal=r.cross(b).unit();
 raster[k]=px(pts[k],lum(pts[k].p,normal));}
 for(int i=0;i<m;i++)for(int j=0;j<n;j++){
 int k=i*(n+1)+j,h=k+n+1;
 tri(raster[k],raster[k+1],raster[h],rgb(color),tag);tri(raster[h],raster[k+1],raster[h+1],rgb(color),tag);}}
void oval(V p,V size,int color,int tag=0,int n=16,F yaw=0,F roll=0){
 if(!visible(p,len(size)))return;
 mesh(n/2,n,color,tag,[&](F t,F a){
 F b=pi*(t-.5);V q={sinf(b),cosf(b)*cosf(a),cosf(b)*sinf(a)};
 F x=q.x*size.x,y=q.y*size.y;
 return P{p+rotate({x*cosf(roll)-y*sinf(roll),y*cosf(roll)+x*sinf(roll),q.z*size.z},yaw),q};});}
void tube(V a,V b,F w,F e,int color,int tag=0,int n=8){
 V axis=(b-a).unit(),x=axis.cross(abs(axis.y)<.92?V{0,1,0}:V{1,0,0}).unit(),y=axis.cross(x);
 mesh(1,n,color,tag,[&](F t,F q){V v=mix(a,b,t)+(x*cosf(q)+y*sinf(q))*(w+(e-w)*t);return pos(v);});}
V cat(V a,V b,V c,V d,F u){return b+(c-a)*(.5*u)+(a*2-b*5+c*4-d)*(.5*u*u)+(b*3-a-c*3+d)*(.5*u*u*u);}
V curve(const vector<V>& p,F u){
 F t=sat(u)*(p.size()-1);int i=min(int(t),int(p.size())-2);
 return cat(p[max(0,i-1)],p[i],p[i+1],p[min(int(p.size())-1,i+2)],t-i);}
void tendon(vector<V> path,vector<F> radii,int col,int tag,int rows=17,int seg=14){
 mesh(rows,seg,col,tag,[&](F u,F a){
 V p=curve(path,u),d=(curve(path,u+.002)-curve(path,u-.002)).unit(),x=d.cross({0,0,1}).unit(),y=x.cross(d);
 F b=u*(radii.size()-1);int k=min(int(b),int(radii.size()-2));
 F w=radii[k]+(radii[k+1]-radii[k])*s(0,1,b-k);
 V v=p+(x*(1.15*cosf(a))+y*sinf(a))*w;
 return P{v,{u,cosf(a),sinf(a)}};});}
bool study,flashback,trap,photo,trial;F hue,stripes,vision,walk,tx,ty,bob,headYaw,low,alert,blink,flick,look,tick;
V paws[4];V head,doe,observer,dh,focus;
F floorY(F x,F z){return -.53*s(-2.1,-3.4,x)*(1-s(-5.4,-6.6,x))*(1-s(.42,1.84,abs(z)))+.021*sinf(2*x+z)*s(.4,2,abs(z))+.33*s(-3,-7,z);}
F moving(F a,F b){F q=G(a,b);return (q<.13?3.846*q*q:q>.87?1-3.846*sq(1-q):q-.065)/.87-(q>.87?.13/.87:0);}
F earpulse(F x){return s(x,x+.105,T)*(1-s(x+.13,x+.38,T));}
void state(){
 study=beat>=37&&beat<45;trial=beat>=56&&beat<66;
 flashback=beat>=96&&beat<103;photo=beat>=99&&beat<103;trap=false;
 hue=B(30,31)*(1-B(31.12,31.53)+B(33.25,33.96)-B(49,49.9));
 stripes=1-B(81.36,81.94)+B(84.45,84.98);
 vision=B(48.31,48.9)*(1-B(49,49.15))+B(50.64,51.14)*(1-B(55.66,56))+B(65.12,65.6)*(1-B(66.62,67.1));
 tick=T;walk=.82*E(17,22)+.79*E(70,75)+.68*E(78,80)+2.8*E(96,108);
 if(beat==76||beat==77)vision=1-B(77,78);if(trial)tick=at[56];if(beat>=29&&beat<35||beat>=49&&beat<56||beat>=66&&beat<68)tick=at[29];
 if(beat>=81&&beat<85)tick=at[81];
 if(flashback){tick=min(T,float(at[98]+1.43));walk=3.4*s(at[96],at[98]+1.43,tick);if(photo)walk=3.4;}
 tx=flashback?3.05-walk:-walk;ty=floorY(tx,0);
 low=flashback?0:.05f+.045f*E(17,22)+.025f*E(70,75)-.03f*E(103,106)+.055f*E(106,109);
 bob=.014*sinf(walk*16)+.005*cosf(tick*2.6);
 headYaw=flashback?.04:.82-.66*E(8,16)+.23*E(23,25)-.22*E(68,71)+.13*E(75,77)-.13*E(78,81)+.27*E(108,111);
 blink=earpulse(at[7]+.22)+earpulse(at[36]+.42)+earpulse(at[68]+.3);
 flick=earpulse(at[4]+.13)+earpulse(at[7]+.66)+earpulse(at[76]+1)+earpulse(at[113]+.91);
 V pivot={tx-.123f,ty+.827f-low+bob,0};head=pivot+rotate({-.219f,.019f,0},headYaw);
 alert=E(74,75)*(1-E(85,88));look=E(112,113);
 doe={-11.7f,0,-.15f};observer={2.5f,0,-6.1f};
 dh=doe+V{.91f-.16f*alert,.405f+.96f*alert+.068f*sinf(1.7f*T),0};
}
#include "motion.inc"
V hpt(V p){return head+rotate(p,headYaw);}
#include "animals.inc"
// Stable forest populations. Each plant has its own seed, independent of the lens.
F breeze(F x,F z){return .043*sinf(x*2+z+1.6*tick)+.016*sinf(3*x-z-2.8*tick);}
bool clearLine(V p,F w);
void frond(V start,F a,F size,int c){
 if((t2>=128&&t2<137||t2>=325.5&&t2<335)&&(clearLine(start,.85f)||len(start-eye)<2.6f))return;
 V axis={sinf(a),0,cosf(a)},w=axis.cross(crossY);
 V d=axis*(size*.76)+crossY*(size*.64);
 V b=start;
 for(int j=1;j<=8;j++){
 F q=j*.125;V p=start+d*q+crossY*(-size*.45*q*q);
 tube(b,p,size*.006,size*.002,0x6e7a2f,0,4);b=p;
 for(int l:{-1,1}){
 V r=p+axis*(.18*size)+w*(l*.27*size*(1-.75*q))+crossY*(size*(.064-.105*q));
 V m=mix(p,r,.39);V h=axis*(.043*size*(1-.5*q));
 quad(p,m+h,r,m-h,c,LEAVES,.85+.12*l);}}
}
void grass(V base,F a,F h,F w,int c,F push=0){
 V lateral={cosf(a),0,-sinf(a)},dir={sinf(a),0,cosf(a)};
 F sway=breeze(base.x,base.z);
 if((t2>=128&&t2<137||t2>=325.5&&t2<335)&&(clearLine(base+V{0,h*.5f,0},.85f)||len(base-eye)<2.8f))return;
 if((t2>=17.7&&t2<23.6||t2>=54&&t2<59.4||t2>=64&&t2<76.4)&&len(base-eye)<1.55f)return;
 if(!visible(base+V{0,h*.45f,0},h*1.16f+.7f))return;
 F active=tx-.35f-base.x;
 F contact=s(-.94f,-.54f,base.x-tx)*(1-s(1.49f,2.06f,base.x-tx))*(1-s(.51f,.93f,abs(base.z)));
 F side=base.z<0?-1.f:1.f;
 F disp=push+.25f*s(.24f,-.35f,active)*(1-s(.6f,1.8f,-active))*(1-s(.12f,.43f,abs(base.z)));
 V p=base;V edge=lateral*w;
 for(int j=1;j<=4;j++){
 F t=j*.25f;
 V b=base+dir*(h*.264f*t*t)+V{(sway*h-disp)*t*t,h*t*(1-.16f*t)-.25f*disp*t*t,.033f*h*t*t};
 F fold=contact*s(0.f,.24f,t*h);
 b.z+=side*fold*max(0.f,.61f-side*b.z);
 b.y=base.y+(b.y-base.y)*(1-.96f*contact*(1-s(.15f,.39f,abs(base.z))));
 V f=lateral*(w*(1-t*t));
 quad(p-edge,p+edge,b+f,b-f,c,LEAVES,.68f+.48f*t);edge=f;p=b;}}
void trunk(F x,F z,F radius,F h,F lean){
 V p={x,floorY(x,z)-.18f,z};V top=p+V{lean,h,.08f};
 if(t2>280&&t2<314.8&&abs(z)<6&&x<-11&&abs(x+20.13)>.01)return;
 if(t2>=448&&t2<459.5&&z>-5.2)return;
 if(t2>=423&&t2<433&&abs(z)>1.5&&z<0)return;
 if(t2>=469.5&&abs(z)<8)return;
 if(t2>=128&&t2<137&&clearLine({x,aim.y,z},1.35f))return;
 if(t2>=325.5&&t2<335&&clearLine({x,aim.y,z},1.4f))return;
 if(t2>=344&&t2<352&&z>-5.5f)return;
 if(t2>=401.5&&t2<406.5&&len(V{x,0,z}-V{observer.x,0,observer.z})<4.5f)return;
 if(t2>=137&&t2<151&&abs(x+8.92)>.01)return; if(!visible(p+V{0,h*.5f,0},h*.58))return;
 if((beat>=18&&beat<22||trial||beat>=104&&beat<=109||beat==14&&U<14.52)&&abs(z)<8.9)return;
 if(flashback&&abs(z)<5&&abs(x)>.1)return;
 mesh(8,12,0x765338,BARK,[&](F q,F a){F w=radius*(1+.46*expf(-16*q)-.46*q+.086*sinf(5*a+x)+.055*cosf(11*a+z));
 V u=mix(p,top,q)+V{w*cosf(a)+.06f*sinf(q*6+x),0,w*sinf(a)};
 return P{u,u};});
 for(int i:{-1,1}){
 V t=mix(p,top,.33f);
 V q=t+V{h*.23f*i,h*.36f,.63f};
 tube(t,q,radius*.5,radius*.089,0x745334,BARK,7);
 for(int j=0;j<34;j++){
 V center=q+V{2*r()-1,r()*1.37f-.65f,r()*1.4f-.7f};
 if(visible(center,.92))oval(center,{.63,.41,.66},j%2?0x627337:0x374c27,LEAVES,6);}}}
bool clearLine(V p,F w){
 V d=p-eye;F z=d.dot(D);
 return z>0&&z<dist*.93&&abs(d.dot(X))<w+span*.39*z/dist&&abs(d.dot(Y))<w+span*.2*z/dist;
}
void forest(){
 for(int i=0;i<40;i++){
 V o{-22.f+39.f*hsh(i,191),-.34f,-9.f-11.f*hsh(i,182)};
 F scale=9.f+8.f*hsh(i,18);
 if(visible(o+V{0,scale*.5f,0},scale*.73f))tree.draw(0,5,[&](V p){return o+rotate(p*scale,i*2.39f);});}
 if(!trial&&!flashback&&!diagram){
 for(int i=0;i<36;i++){
 V o{-14.f+18.f*hsh(i,511),0,(i%2?1.f:-1.f)*(.95f+.72f*hsh(i,522))};
 o.y=floorY(o.x,o.z)-.018f;
 if((t2>=128&&t2<137||t2>=325.5&&t2<335)&&(clearLine(o,.95f)||len(o-eye)<2.8f))continue;
 if(!visible(o,.83f))continue;
 blade.draw(0,4,[&](V p){return o+rotate(p*.32f,i*2.4f)+V{.02f*p.y*p.y*sinf(tick+i),0,0};});}}
 seed=50;
 if(!flashback&&visible({-4.29,-.23,0},3.2)){
 auto terrain=[](int i,int j){F x=-6.85+.075*i,z=-2+.08*j;return V{x,floorY(x,z),z};};
 for(int i=0;i<68;i++)for(int j=0;j<50;j++)quad(terrain(i,j),terrain(i+1,j),terrain(i+1,j+1),terrain(i,j+1),0x906540,FLOOR);}
 
 if(eye.y<4&&t2<469.5&&!(t2>282&&t2<315)){
 for(int k=0;k<147;k++){
 F a=6.28*k/147,x=-5+22*cosf(a),z=18*sinf(a);
 V p{x,-.12,z};
 if(!visible(p+V{0,4,0},6))continue;
 tube(p,p+V{1.3f*hsh(k,7),11,0},.24+.59*hsh(k,3),.22,0x453c24,BARK,7);
 }}
 for(int i=0;i<300;i++){
 seed=1744+i*481;
 F x=-23+38*r(),z=-18+34*r();
 if(clearLine({x,aim.y,z},.51)||abs(z)<3.15||x>-2&&x<4&&z>-8&&z<1||x>-14&&x<-9&&z>0&&z<6)continue;
 trunk(x,z,.075+.32*r(),5+8*r(),1.3*r()-.65);}
 if(beat==27||beat==28)trunk(3.54,-2.48,.5,6,.2);if(!(beat>=18&&beat<22||trial||beat>=104&&beat<=109)){trunk(2.86,-6.9,.269,7.4,-.05);trunk(3.63,-5.52,.153,9,.49);
 tube({2.86,.8,-6.9},{1.48,5,-6.3},.176,.061,0x584636,BARK);}
 for(int j=0;j<58;j++){
 seed=j+144;
 F x=19*r()-10,z=-1.9-4.7*r();
 if(x>1.3&&x<3.9)continue;
 trunk(x,z,.041+.097*r(),6+5*r(),1.1*r()-.55);}
 for(int i=0;i<3400;i++){
 seed=83429u+i*7393141u;r();r();
 F x=r()*20-15,z=7*r()-4.7;
 if(t2>=282&&t2<315||t2>=469.5){x=x*1.62-11;z*=1.76;if(abs(z)<1.45)continue;}
 if(t2>136.8&&t2<150.3&&z>0)continue;
 if(flashback&&abs(z)<2.56&&abs(x)<3.3)continue;
 if(trial&&z>1.52)continue;
 if(beat==106&&abs(z)<.32&&x<-7.6)continue;
 bool far=abs(z)>1.4;
 bool screen=(x>-.95&&x<1.6&&z>.48&&z<1.31),tall=(x<-6.72&&x>-9.4&&abs(z)<1.14);
 bool hollow=x<-2.25&&x>-5.19&&abs(z)>.45&&abs(z)<1.52;
 F height=far?.6f+r()*.87f:tall?1.24f:hollow?1.05f:screen?.66f:.11f;
 if(beat==106&&abs(z)<.43&&x<-6.6)height=.66+.31*r();
 if(x<-11&&x>-13.8&&z>0&&z<2.55)height=.22;
 V base={x,floorY(x,z)-.012f,z};
 if(!((beat<3||beat==7||beat==8||beat==103||beat==106||beat>=85&&beat<89))&&clearLine(base+V{0,height*.5f,0},.18+height*.51))continue;
 if(beat>=85&&beat<89&&z>1.69)continue;
 if(!visible(base+V{0,height*.45f,0},height*.81))continue;
 if(far&&i%5==0)frond(base,x,height*.84,0x728835);
 int c[]={0x728237,0x88913c,0x485f25,0xc6ad57,0x92923e,0x48672e,0xac8b42};
 for(int j=0;j<(far?6:9);j++){
 V p=base+V{r()*.19f-.09f,0,r()*.14f-.07f};
 grass(p,6.28*r(),height*(.57+.7*r()),.009+.019*r(),c[(i+j)%7]);}}
 if(flashback||trial)return;
 for(int i=0;i<940;i++){
 seed=31751u+i*719381u;r();r();
 F x=-13.2+17*r(),z=4*r()-1.75;
 V p{x,floorY(x,z)+.004f,z};
 if(!visible(p,.13))continue;
 F w=.017+.062*r(),b=6.283*r(); V u={cosf(b)*w,.002f,sinf(b)*w},v={-u.z*.36f,.005f,u.x*.36f};
 int c=i%4==0?0xcaa357:i%4==1?0x94662d:i%4==2?0x663f1b:0xb38c46;
 quad(p-u,p+v,p+u,p-v,c,LEAVES);
 }for(int i=0;i<120;i++){
 seed=13245+i*5423;
 F x=-.81-1.07*r(),z=.42*r()-.21;
 V p{x,0,z};
 if(!clearLine(p+V{0,.3,0},.42)||beat>=70&&beat<73)grass(p,r()*6.28,.41+.49*r(),.009+.009*r(),i%2?0xbca74c:0x91a041,.23*B(72,73)*(1-B(75,77)));
 }
 grass({-1.49,0,.21},.52,.974,.019,0xc88c32,.43*B(71.02,71.79)*(1-B(73,75)));
 if(beat>=85&&beat<89)for(int i=0;i<19;i++){
 V p={-2.85f+2.72f*hsh(i,122),0,.58f+.44f*hsh(i,121)};
 p.y=floorY(p.x,p.z);
 grass(p,1.4+.88*hsh(i,73),.56+.72*hsh(i,53),.008+.025*hsh(i,36),i%3==0?0x54501d:0x6b712a);}
 for(int i=0;i<110;i++){
 seed=i*7461+120;V p={-1.22f+3.1f*r(),.0f,.63f+.49f*r()};
 if(!clearLine(p,.41)&&i%4==0)frond(p,r()*6.28,.47+r()*.78,i%2?0x6e8c33:0x577935);}
 for(int k=0;k<49;k++){seed=31234+k*7327;
 V p={-.81f+1.9f*r(),0,.48f+.18f*r()};
 if(beat==4||beat==5||beat==6||beat==36||beat==69)continue; if(!clearLine(p+V{0,.46,0},.35)||beat<4||beat==8){
 F h=.8+.52*r();grass(p,1.15+1.2*r(),h,.019+.03*r(),k%2?0x997338:0x516024);
 frond(p+V{0,.18,0},r()*6.28,h*.88,0x809438);}}
 if(visible({.35f,.21f,.78f},1.8f))wood.draw(0,6,[&](V p){return V{.35f,-.015f,.78f}+rotate(p*2.94f,.077f);});
 for(int i=0;i<39;i++){
 seed=3100+5413*i;
 V p={-10.24f+.26f*r(),.38f+.53f*r(),r()-.5f};if(!clearLine(p,.32))frond(p,r()*6.28,.36,0x7a9138);}
}
F mark(F x,F w){return 1-s(w-.0017,w+.0017,abs(x));}
V fur(V p,int type){
 F x=p.x,y=p.y,z=p.z,a=abs(z);
 F fibre=noise(400*x-223*y+58*z,810*y+130*z);
 F f=noise(x*21+z*26,y*24);
 F warp=.009*(f-.5)+.005*(fibre-.5);
 V gold=mix({183,100,44},{91,121,55},hue);
 V pale={238,218,184},dark={27,19,14};
 V c=gold;F m=0;
 if(type==PELT){
 F v=sat((.956-y)/.555),k=x+warp-.013*sinf(23*y+16*x)-.013*cosf(z*17+x*14);
 c=mix(gold*1.11,gold*.83,s(.7,.996,y));c=mix(c,pale,1-s(.443,.539+warp,y));
 for(int j=max(-4,int(k*10)-3);j<=min(12,int(k*10)+1);j++){
 F rr=hsh(j,1+(z<0)),u=j*.102+.012*rr;
 F t=v/(.65+.57*rr);
 if(j==2)t=v/.92;if(j==3)t=v/.53;if(j==4)t=v/.98;
 F offset=u+.032*sinf(5*v+j*.76)*v-.021*v;
 if(j==2)offset=u-.022*v;
 if(j==3)offset=u+.012*v;
 if(j==4)offset=u-.028*v;
 if(j==5)offset+=.041*v;
 if(j==4)offset+=.081*v*v;
 F w=(.016+.014*rr)*(1-s(.47,1,t));
 if(t<1)m=max(m,mark(k-offset,w));
 if(j==2&&t>.36&&t<.99)m=max(m,mark(k-offset-.062*(t-.36),.012*(1-s(.71,1,t))));
 else if(j!=3&&j!=4&&rr>.76&&t>.53&&t<.86)m=max(m,mark(k-offset+.056*(t-.53),.012*(1-s(.63,.88,t))));
 }
 }else if(type==FACE){
 F v=a+warp;
 c=mix(gold,pale,(1-s(-.09,-.035,y))*.94);
 c=mix(c,pale,s(.115,.165,a)*(1-s(.014,.06,y)));
 F b=abs(x+.127),q=v+.32*b;
 c=mix(c,pale,(1-s(.009,.048,abs(y-.048-.24*(v-.067))))*s(.042,.069,v)*(1-s(.014,.07,b)));
 c=mix(c,pale,s(.105,.154,v)*(1-s(.013,.063,y)));
 F bridge=abs(v-.069-.39*(.019-y)-warp);
 m=max(m,mark(y-.066+.12*(v-.067)-.008*sinf(56*v),.006)*s(.04,.073,v)*s(.153,.118,v)*s(-.073,-.137,x));
 m=max(m,mark(y-.026+.14*(v-.093)+.01*sinf(53*v),.005)*s(.076,.097,v)*s(.144,.124,v)*s(-.072,-.135,x));
 m=max(m,(1-s(.006,.015,bridge))*s(.03,.004,y)*s(-.098,-.061,y)*(1-s(.05,.092,b)));
 if(v>.079&&x>-.148){
 F r=y+warp+.045*cosf(19*x+v*7);
 m=max(m,mark(r+.032,.012)*s(-.137,-.075,x));
 m=max(m,mark(r+.074,.012)*s(-.099,-.064,x));
 m=max(m,mark(r-.023,.014)*s(-.15,-.096,x));
 m=max(m,mark(r-.071,.009)*s(-.109,-.076,x));}
 if(y>.042){
 for(int i=0;i<6;i++){
 F w=v+warp;
 F d=x+.118-.043*i-.38*w+.017*cosf(44*w+i*1.97)+.006*sinf(91*w);
 m=max(m,mark(d,.008+.004*sin(39*w+i))*s(.14,.081,w)*s(.043,.075,y));}
 m=max(m,mark(v-.021-.015*sinf(49*x),.006)*s(-.138,-.103,x));}
 c=mix(c,{135,70,33},.23*(1-s(.046,.123,v)));
 }else if(type==LEGS){
 c=mix(gold,pale,s(.69,.99,x)*.6);
 F q=x*39+y*.8+sin(2*z+13*x)*.59;
 m=s(.28,.54,sinf(q))*s(.92,.64,x);
 }else{c=mix(gold,pale,s(.74,.97,x));m=max(s(.04,.19,sinf(69*x+.7*y)),s(.89,.93,x));}
 return mix(c,dark,sat(m*stripes))*(.772+.308*fibre+.155*f);}
F dapple(V p){
 F a=p.x+.58*p.y,b=p.z+.49*p.y;
 return .79+.46*s(.35,.7,noise(a*1.93,b*1.93)+.24*noise(a*9,b*9)-.12);}
void develop(){
 for(int j=0;j<H;j++)for(int i=0;i<W;i++){
 int k=j*W+i;F z=depth[k];V dir=D+X*((i+.5f-W*.5f)/foc)+Y*((H*.5f-j-.5f)/foc);
 V col=pixels[k],p=eye+dir*z,v=uv[k];int type=mat[k]%32,who=mat[k]/32;
 if(z>=90){
 col=mix({249,216,150},{131,187,187},s(0,.77,dir.y));z=88;
 if(dir.y<-.01&&!study){
 z=-eye.y/dir.y;p=eye+dir*z;
 if(z>0){for(int j=0;j<3;j++){z=(floorY(p.x,p.z)-eye.y)/dir.y;p=eye+dir*z;}
 col=rgb(0x906540);type=FLOOR;}
 else z=40;}}
 if(type==FLOOR){
 F a=noise(p.x*1.32,p.z*1.32);
 col=mix({81,58,32},{165,124,70},noise(p.x*8,p.z*8))*(.55+.51*a+.39*noise(p.x*163,p.z*163)+.18*noise(p.x*43,p.z*51));
 if(!flashback)col=col*(1-.48*s(-.02,-.54,p.y));
 col=col*(1-.74f*expf(-sq((p.x-tx-.45f)/.88f)-sq(p.z/.38f))-.52f*expf(-sq((p.x-doe.x)/1.1f)-sq((p.z-doe.z)/.46f))-.46f*expf(-sq((p.x-observer.x)/1.1f)-sq((p.z-observer.z)/.52f)));}
 else if(type==BARK){
 F a=p.x+p.z*.79+p.y*.053;col=col*(.41+.57*noise(a*15,p.y*2)+.51*noise(a*104,p.y*10)+.33*noise(a*412,p.y*76));}
 else if(type==17){
 V c=(who==1?catModel:(who==2||who==3)?stag:who==4?blade:who==5?tree:who==6?wood:macaqueModel).sample(v);
 // who==1 tiger/run, who==2 main deer, who==3 observer deer, who==4 blade, who==5 tree, who==6 wood, who==7 macaque
 if(who==1){
  F orange=s(6,54,c.x-c.y);
  c=mix(c,{.47f*c.x,.69f*c.x,.32f*c.x},orange*hue);
 }
 col=c*(col.x*(who==1?1.24f:(who==2||who==3)?.86f:who==7?1.08f:1.15f));}
 else if(type==PELT||type==FACE||type==TAIL||type==LEGS)col=fur(v,type)*(col.x/255);
 else if(type==DEER)col=mix({90,61,44},{147,95,53},s(.14,1,v.y))*(col.x/255);
 else if(type==IRIS)col=col*(.87+.5*noise(52*atan2f(v.y,v.z),v.y*2));
 else if(type==SHELL)col=col*(.92+.17*noise(v.x*351,v.y*229));
 if(catdemo&&type==FLOOR){
 col=rgb(0xe8f1f6)*(.94f+.06f*noise(p.x*18,p.z*18));
 F stepX=.79f, ph=p.x/stepX+(p.z>0?.29f:-.21f);
 F dx=(ph-roundf(ph))*stepX, dz=abs(p.z)-.145f;
 if(p.x>tx-.10f&&abs(dx)<.08f&&abs(dz)<.07f){
  F pad=expf(-sq(dx/.024f)-sq(dz/.022f));
  F toes=expf(-sq((dx+.030f)/.012f)-sq((dz-.017f)/.011f))
        +expf(-sq((dx+.036f)/.012f)-sq(dz/.011f))
        +expf(-sq((dx+.030f)/.012f)-sq((dz+.017f)/.011f));
  F d=sat(pad+.85f*toes);
  col=mix(col,rgb(0x9fb3c2),.55f*d);
 }
 }
 if(catdemo&&who==1){
  F lumV=.30f*col.x+.59f*col.y+.11f*col.z;
  col=mix(col,{lumV*.78f,lumV*.68f,lumV*.58f},.82f);
 }
 if(!study){
 F f=catdemo&&type==FLOOR?(.94f+.06f*dapple(p)):dapple(p);
 if(who==1){F pawAO=.76f+.24f*s(0.f,.28f,p.y-ty);f=(.90f*f+.07f)*pawAO+.51f*expf(-sq((p.x-tx-.102f)/.19f))*B(73,73.26)*(1-B(73.27,73.61));}
 if(type==LEAVES)f*=.82+.26*noise(31*p.x,38*p.y);
 if(type==LIGHT)f=1.21;
 if(who==1)f*=.68+.32*s(-.18,-1.1,p.x);
 if(who==1&&type==FACE) f*=.87+.21*s(-.13,.09,v.y)+.135*noise(765*v.z,315*v.y);
 if(type==FLOOR&&!trial&&abs(p.x-tx)<2&&abs(p.z)<.55)for(V pad:paws)f*=1-.79*expf(-sq((pad.x-p.x-.032)/.18)-sq((pad.z-p.z)/.103)-sq((pad.y-p.y-.04)/.09));
 if(type==FLOOR&&!flashback)f*=1-.66*expf(-sq((p.x-.43)/1.56)-sq((p.z-.65)/.35));col=col*f;
 F fog=1-expf(-.083f*max(.0f,z-.76f*dist));
 V mist=mix({105,147,121},{250,209,132},sat(.79-1.1*i/W+.6*dir.y));
 col=mix(col,mist,fog);
 if(!trial&&z>dist*.7f&&eye.y<3){
 F q=(p.x-.58*p.y)*.49+p.z*.36;
 F shafts=s(.62,.81,noise(q,1.56f))*(1-expf(-.14f*max(0.f,z-.67f*dist)));
 col=mix(col,{255,223,159},.153f*shafts);}
 
 }else if(z>30)col=mix({7,22,30},{27,65,62},1.f-j/F(H));
 pixels[k]=col;depth[k]=z;}
 // Lens defocus with depth-aware sampling, preserving the animal's silhouette.
 for(int j=0;j<H;j++)for(int i=0;i<W;i++){
 int k=j*W+i;F z=depth[k],r=aperture*min(.018f*W,.011f*W*abs(dist/max(.15f,z)-1));
 V c=pixels[k];
 if(r>.59){
 F w=1;for(int m=1;m<=14;m++){
 static const auto offsets=[](){array<V,15> p{};for(int h=1;h<=14;h++)p[h]=V{cosf(h*2.39996f),sinf(h*2.39996f),0}*sqrtf(h/14.f);return p;}();
 int x=clamp(int(i+.5+r*offsets[m].x),0,W-1),y=clamp(int(j+.5+r*offsets[m].y),0,H-1),q=y*W+x;
 if(depth[q]>z*.8f||z<dist){c=c+pixels[q];w++;}}c=c*(1/w);}
 if(vision>0)c=mix(c,{.58f*c.x+.42f*c.y,.52f*c.x+.48f*c.y,.17f*c.y+.83f*c.z},vision);
 F vign=1.09-.44*(sq(i/F(W)-.5)+sq(j/F(H)-.5));
 c=c*vign;
 auto val=[](F x){return int(clamp((x-61)*1.055f+61,0.f,255.f));};
 out[k]=0xff000000u+val(c.x)*65536+val(c.y)*256+val(c.z);}}
#include "director.inc"
int main(int argc,char**argv){
 if(argc!=5||atoi(argv[1])<160||atoi(argv[1])%16||atoi(argv[2])<1||atoi(argv[3])<0||atoi(argv[4])<=atoi(argv[3]))return 2;
 W=atoi(argv[1]);H=W*9/16;int fps=atoi(argv[2]);int n=W*H;
 depth.resize(n);pixels.resize(n);uv.resize(n);mat.resize(n);out.resize(n);
 for(int i=atoi(argv[3]);i<atoi(argv[4]);i++){
 frame=i;T=F(i)/fps;beat=clamp(int(upper_bound(begin(at),end(at),T)-at)-1,0,113);
 U=beat+sat((T-at[beat])/(at[beat+1]-at[beat]));
 fill(depth.begin(),depth.end(),100);fill(mat.begin(),mat.end(),0);id=0;seed=21;
 t2=T;act();direct();develop();overlay();
 fwrite(out.data(),4,n,stdout);}}

// V2 geological sequences. Every surface is world-space geometry; no flat explanatory cards.
#include "approved_probe.inc"
static void iceFace(V a,V b,V c,int mode){
 V n=(b-a).cross(c-a).unit();if(n.dot(eye-a)<0)n=n*(-1.f);
 auto q=[&](V p){return Q{project(p),p,n.x,n.y,n.z};};
 triPBR(q(a),q(b),q(c),mode);
}
static void globeSlice3(F t,F model,bool thermal=false,bool seismic=false){
 reset3(true); exposureGain=.80f;geoModel3=model;geoHeat3=thermal?.85f:0;geoTime3=t; sun=V{-0.65f,.45f,-.62f}.unit();
 V C={0,0,4}; F u=t;
 F gap=.92f, ang=.15f+.23f*sinf(t*.06f);
 F f=8.5f;V target=C;
 if(t<39.98f){ F q=s(22.24f,33.f,t);gap=mix(.05f,1.04f,q);ang=.06f+.25f*q;f=mix(7.1f,8.9f,q);target=C+V{0,.6f*(1-q),0}; }
 if(t>=83.45f&&t<97.54f){ang=-.38f+.35f*s(83.45f,97.54f,t);f=7.9f;target=C+V{-.32f,.36f,0};}
 if(t>=144.26f&&t<175.46f){ang=-.51f+.80f*s(144.26f,175.46f,t);f=8.55f;gap=1.10f;}
 if(seismic){ang=.10f+.15f*sinf(t*.12f);f=8.4f;gap=1.12f;}
 camera(target,f,pi+ang,.16f,11.0f);
 const int NX=100,NY=56;
 auto p=[&](F a,F l,F r){return C+V{r*cosf(l)*sinf(a),r*sinf(l),-r*cosf(l)*cosf(a)};};
 auto sph=[&](V v,F a,F l){
   V N=(v-C).unit(),vv=(eye-v).unit();
   F nd=.10f+.83f*sat((sun.dot(N)+.12f)/1.12f);
   F limb=.17f*powf(1-sat(N.dot(vv)),3.2f);
   return Q{project(v),{a/(2*pi),.5f-l/pi,0},nd,0,limb};
 };
 curMesh=titanGlobe.get();curRimCol={186,116,55};
 for(int j=0;j<NY;j++)for(int i=0;i<NX;i++){
  F a=mix(gap,2*pi-gap,F(i)/NX),b=mix(gap,2*pi-gap,F(i+1)/NX);
  F l=-pi*.5f+pi*j/NY,m=-pi*.5f+pi*(j+1)/NY;
  Q A=sph(p(a,l,3),a,l),B=sph(p(b,l,3),b,l),D0=sph(p(a,m,3),a,m),E=sph(p(b,m,3),b,m);
  triTex(A,B,E,20);triTex(A,E,D0,20);
 }curMesh=nullptr;
 // Two radial faces of a solid 3D globe, not a flat circular panel.
 for(int k=0;k<2;k++){
  F a=k?2*pi-gap:gap;
  for(int j=0;j<80;j++){
   F l=-pi*.5f+pi*j/80,m=-pi*.5f+pi*(j+1)/80;
   V A=p(a,l,0),B=p(a,l,3),E=p(a,m,3);
   iceFace(A,B,E,10);
  }
 }
 if(seismic&&t>=423.70f){
  // Wavefronts along the actual meridional plane, originating at surface.
  F a=gap;V dir={sinf(a),0,-cosf(a)}, off={-.058f*cosf(a),0,-.058f*sinf(a)};
  V src=C+V{0,2.93f,0}+off;
  F ages[2]={t-423.7f,t-440.34f};
  for(int wave=0;wave<2;wave++){
   if(ages[wave]<0)continue;
   for(int pulse=0;pulse<3;pulse++){
    F rad=fmodf(ages[wave]*(wave?.41f:.62f)+6.f-pulse*1.45f,6.f);
    if(rad<0||rad>5.9f)continue;
    for(int i=0;i<180;i++){
     F v=2*pi*i/180,w=2*pi*(i+1)/180;
     V A=src+dir*(rad*cosf(v))+V{0,rad*sinf(v),0},B=src+dir*(rad*cosf(w))+V{0,rad*sinf(w),0};
     F rr=len(A-C),r2=len(B-C);
     if(rr>2.98f||r2>2.98f|| (A-C).dot(dir)<0 || (B-C).dot(dir)<0)continue;
     if(wave==1&&model<.5f&&(rr<2.66f||r2<2.66f))continue;
     drawThinLine(A,B,.036f,wave?V{229,167,74}:V{126,220,239},1.f);
    }
   }
  }
 }
}
static void magnificentOrbit(F t,bool stress){
 reset3(true);exposureGain=.86f;sun=V{-.6f,.36f,.71f}.unit();
 F u=t-(stress?97.54f:39.98f), phase=u*.25f;
 // Titan radius=1, Saturn radius=23.4, orbit radius 475 Titan radii.
 V moon{},S={-155,0,-448.4f};
 F orbitalAngle=stress?.17f*sinf(phase*.6f):.42f*sinf(u*.08f); S=rotY(S,orbitalAngle);
 F spin=.28f+u*.024f;
 if(stress){
   F zoom=s(0,6,u);
   lens({-.9f+1.2f*sinf(phase*.33f),.55f,5.9f-1.1f*zoom},{0,.02f,0},.94f);
 }else{
   F q=s(0,5,u),close=s(17.8f,21.8f,u);
   // Wide context moves to Titan while retaining astronomical scale.
   V cameraAt=mix(V{13,20,112},V{2.6f,1.7f,19.f},q);
   cameraAt=mix(cameraAt,V{-.8f,.65f,4.8f},close);
   V d1=(moon-cameraAt).unit(),d2=(S-cameraAt).unit();
   V view=mix(d1,d2,.42f*(1-close)).unit();
   lens(cameraAt,cameraAt+view,mix(.62f,.94f,close));
 }
 saturnGlobe->draw(101,[&](V p){return rotZ(rotX(rotY(V{p.x*23.4f,p.y*21.11f,p.z*23.4f},.4f+u*.004f),.38f),-.18f)+S;},.045f,.90f,.012f,.05f,{196,157,106});
 drawSaturnRings(S,28.9f,53.15f,.38f,-.18f,23.4f);
 F squash=(stress?.068f*sinf(phase-.78f):.046f*s(58.05f,60.f,t)*sinf(phase))*1;
 titanGlobe->draw(20,[&](V p){return rotY(V{p.x*(1+squash),p.y*(1-squash*.5f),p.z*(1-squash*.5f)},spin);},.065f,.86f,.015f,.30f,{155,87,41});
}
// A camera follows a continuous liquid-rich intergranular boundary, surrounded by solid ice.
// These are magnified local analogues; darkness is intentional; not a giant underground cavern.
static void packedIce(F t,int type){
 dark3();hazeDensity=.055f;hazeCol={12,25,32};skyTop=skyBot={5,12,17};exposureGain=.95f;
 geoHeat3=type==0?.92f:type==2?.75f:type==3?.40f:.12f;geoTime3=t;
 F start=type==1?204.02f:type==2?269.06f:type==3?232.18f:120.42f,u=t-start;
 F zz=1.4f+(type==2?.26f:type==3?.13f:.19f)*u;
 F tension=type==1?s(210.66f,231.8f,t):type==2?s(283.46f,307.6f,t):s(0,20,u);
 auto mid=[&](F z){return V{(type==2?.88f:.50f)*sinf(z*.37f+type),(.19f+.08f*type)*cosf(z*.48f+type*.5f),z};};
 V a=mid(zz),b=mid(zz+4.f);
 if(type==3)lens(a+V{.19f,.20f,0},b+V{0,-.4f,0},1.34f);
 else if(type==2)lens(a+V{.12f*sinf(u*.14f),-.14f,0},b+V{.08f,.13f,0},1.05f);
 else lens(a+V{.14f*sinf(u*.14f),-.05f,0},b,1.14f);
 sun=V{-.65f,.51f,-.56f}.unit();
 auto tube=[&](F a,F z){
  // Packed boundaries with crystalline ridges. Thin seam widens at intergranular melt pockets.
  F r=(type==2?.77f:type==3?1.25f:.94f)+.23f*sinf(3*a+z*.68f+type)+.12f*sinf(7*a-1.25f*z)+.14f*noise(a*3,z*3);
  if(type==2)r+=.55f*expf(-sq((z-7.4f)/2.3f))+.38f*expf(-sq((z-13.2f)/2.1f));
  r+=.23f*expf(-sq((z-9.4f)/2.0f))*sinf(a*2+.9f);
  r+=.075f*tension*sinf(z*.7f+a*2);
  return mid(z)+V{r*cosf(a),r*sinf(a)*.81f,0};
 };
 const int N=52,M=84;
 for(int j=0;j<M;j++)for(int i=0;i<N;i++){
  F z=zz-1+F(j)*14.f/M,z2=zz-1+F(j+1)*14.f/M,a=2*pi*i/N,b=2*pi*(i+1)/N;
  V A=tube(a,z),B=tube(b,z),D0=tube(a,z2),E=tube(b,z2);
  iceFace(A,B,E,9);iceFace(A,E,D0,9);
 }
 // Ice grains attached to the boundary; fixed absolute locations, not floating blocks.
 for(int i=0;i<67;i++){
  F z=1.1f+19.0f*hsh(i,47);if(z<zz-.5f||z>zz+11)continue;
  F a=2*pi*hsh(i,75);V c=tube(a,z);
  F sc=.20f+.43f*sq(hsh(i,41));
  iceGrain->draw(103,[&](V p){return rotY({p.x*.72f,p.y*.91f,p.z},i*1.7f)*sc+c;},.21f,.72f,.22f,.20f,{70,104,127});
 }
 // Suspended dissolved-matter visual tracers, bounded inside liquid, no organisms.
 for(int i=0;i<130;i++){
  F z=1+fmodf(hsh(i,48)*24+u*.12f,24.f);
  if(z<zz||z>zz+12)continue;
  F a=hsh(i,53)*2*pi,rad=.15f+.30f*hsh(i,68);
  V c=mid(z)+V{rad*cosf(a),rad*sinf(a),0};
  if(type==3){F ph=hsh(i,53)*2*pi+u*.19f; c=mid(z)+V{.44f*cosf(ph),.60f*sinf(ph),0};}
  mote(c,.009f+.012f*hsh(i,2),.18f+.22f*hsh(i,1));
 }
}
static void atmosphericTitan(F t){
 reset3(true); exposureGain=.82f;
 F u=t-254.34f;sun=V{-.68f,.40f,.63f}.unit();camera({.10f,0,4},7.0f+.07f*u,.55f+.03f*u,.07f,8.4f);
 titan3({0,0,4},2.65f,.25f+.023f*u);
}
static void huygensRecap(F t){
 reset3();sun=V{-.55f,.36f,-.75f}.unit();skyTop={39,24,15};skyBot={113,76,44};hazeCol={105,71,42};hazeDensity=.022f;exposureGain=.95f;
 initAdiriCobbles();huygensShadowAmt=1;
 F u=t<477.86f?t-470.26f:t-517.14f;
 camera({.10f,.27f,0},3.4f+.16f*u,.48f+.11f*u,.11f+.025f*u,4.05f+.2f*u);
 drawPbrTerrain(-64,64,-64,64,105,105,11);
 F pad=adiriHeight(0,0)+.143f;
 drawHuygensScientificProbe({0,pad,0},.86f,.4f,.028f,.012f);
 for(const auto& c:adiriCobbles){
  F py=adiriHeight(c.x,c.z)-c.sy*.14f;
  pebbleMesh->draw(7,[&](V p){return rotY({p.x*c.sx,p.y*c.sy,p.z*c.sz},c.yaw)+V{c.x,py,c.z};},.22f,.78f,.24f,.14f,{195,120,52});
 }
}

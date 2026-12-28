#include "previous.inc"
// P3: deterministic geometry and absolute narration time; no per-frame state.
static void reset3(bool space=false){
 spaceBgMode=space;sun=V{-.58f,.62f,-.53f}.unit();
 skyTop={34,24,20};skyBot={105,73,45};hazeCol={101,73,49};
 hazeDensity=space?0:.012f;hazeHeightScale=.022f;exposureGain=.89f;
 sunGlowAmt=space?0:.24f;sunScreenDir=V{-.55f,.35f,.76f}.unit();
 liquidWaveAmp=0;liquidCurrentSpeed=0;magicPatchAmt=0;underwaterAmt=0;underwaterDepthM=0;floodlightAmt=0;
 activeTerrainMode=7;seabedDepthBase=-13;seabedSlopeMode=0;craftShadow3={0,-999,0};craftFly3=0;
}
static void dark3(){reset3(false);skyTop={3,5,10};skyBot={9,14,24};hazeCol={13,21,32};hazeDensity=.004f;hazeHeightScale=0;sunGlowAmt=0;sun=V{-.5f,.7f,-.65f}.unit();}
static Q litQ(V p,V n,F amb=.27f){
 V vv=(eye-p).unit(); if(n.dot(vv)<0)n=n*(-1);
 F d=max(0.f,n.dot(sun)),sp=powf(max(0.f,n.dot((sun+vv).unit())),22.f);
 return {project(p),{},amb+.88f*d,.24f*sp,.12f*powf(1-sat(n.dot(vv)),3)};
}
static void face3(V a,V b,V c,V col,F amb=.26f){
 V n=(b-a).cross(c-a).unit();
 triSmooth(litQ(a,n,amb),litQ(b,n,amb),litQ(c,n,amb),col,{130,170,202},{60,83,110});
}
static void ball3(V ctr,F r,V col,int n=18,F rough=0){
 for(int j=0;j<n/2;j++)for(int i=0;i<n;i++){
 auto p=[&](int x,int y){F a=2*pi*x/n,b=pi*y/(n/2);V d={sinf(b)*cosf(a),cosf(b),sinf(b)*sinf(a)};return ctr+d*r*(1+rough*(hsh((x%n)+y*n,47)-.5f));};
 V a=p(i,j),b=p(i+1,j),c=p(i+1,j+1),d=p(i,j+1);
 triSmooth(litQ(a,(a-ctr).unit()),litQ(b,(b-ctr).unit()),litQ(c,(c-ctr).unit()),col,{185,212,235},{65,90,123});
 triSmooth(litQ(a,(a-ctr).unit()),litQ(c,(c-ctr).unit()),litQ(d,(d-ctr).unit()),col,{185,212,235},{65,90,123});
 }}
static void curve3(V ctr,F rad,F phase,V col,F width=.014f,int n=80){
 for(int i=0;i<n;i++){F a=2*pi*i/n,b=2*pi*(i+1)/n;drawThinLine(ctr+V{rad*cosf(a),rad*sinf(a),phase},ctr+V{rad*cosf(b),rad*sinf(b),phase},width,col,1);}
}
static void titan3(V c,F r,F a,F squash=0){
 titanGlobe->draw(20,[&](V p){return rotY(V{p.x*(1+squash),p.y*(1-squash*.45f),p.z*(1-squash*.45f)},a)*r+c;},.15f,.91f,.05f,.48f,{235,153,63});
}
static void orbit3(F t){
 reset3(true); F u=t-39.98f, a=.6f+u*.16f;
 lens({5.6f*cosf(.3f+u*.025f),6.1f,-15.5f},{0,0,2},1.30f);
 saturnGlobe->draw(20,[&](V p){return rotZ(V{p.x,p.y*.902f,p.z},.19f)*2.5f;},.12f,.9f,.04f,.18f,{230,192,145});
 drawSaturnRings({},3.06f,5.65f,.12f,.19f,2.5f);
 V c={8.0f*cosf(a),0,7.6f*sinf(a)};F deform=.075f*s(58,60,t)*(.5f+.5f*cosf(a));
 titan3(c,.42f,a,deform);
 // during deformation, close orbital camera follows the moon; exaggerated deformation visually distinguished
 if(t>58.05f){
  F q=s(58.05f,60.1f,t);
  // previous composition remains visible until camera tracks the near scene
  lens(mix(eye,c+V{1.2f,1.2f,-3.6f},q),mix(aim,c,q),mix(1.30f,.82f,q));
  fill(depth.begin(),depth.end(),1e9f);fill(pixels.begin(),pixels.end(),V{});
  saturnGlobe->draw(20,[&](V p){return rotZ(V{p.x,p.y*.902f,p.z},.19f)*2.5f;},.12f,.9f,.04f,.18f,{230,192,145});
  drawSaturnRings({},3.06f,5.65f,.12f,.19f,2.5f);
  titan3(c,.42f,a,deform);
 }
}
// Macro reconstruction, camera passes persistent grains, no pop-in.
static void macro3(F t,int type){
 dark3(); hazeDensity=.025f;sun=V{-.7f,.6f,-.42f}.unit();
 F u=t-(type==0?175.46f:type==1?204.02f:269.06f);
 if(type==0){
 F compress=s(183.14f,194.7f,t);F cell=mix(1.18f,.83f,compress);
 lens({-1.9f+.10f*u,1.4f-.02f*u,-3.5f+.047f*u},{.2f,0,3.2f},1.1f);
 for(int z=0;z<6;z++)for(int y=-2;y<=2;y++)for(int x=-3;x<=3;x++){
  V p={x*cell+.5f*(y&1),y*cell,(z+1)*cell+.4f*(x&1)};
  // stylized water molecule, not crystallographic structure
  V h1=p+V{.22f,.18f,0},h2=p+V{-.22f,.18f,0};
  ball3(p,.17f,{101,166,193},10);ball3(h1,.10f,{217,224,230},10);ball3(h2,.10f,{217,224,230},10);
  drawThinLine(p,h1,.025f,{164,196,209},.76f);drawThinLine(p,h2,.025f,{164,196,209},.76f);
  if(z<5)drawThinLine(p,p+V{.5f,0,cell},.009f,{70,112,143},.55f);
 }
 return;
 }
 F move=type==1?s(210.66f,231.8f,t):s(283.46f,307.6f,t);
 lens({.25f*sinf(u*.13f),.23f*cosf(u*.13f),-1.8f+.075f*u},{0,0,3.8f+.07f*u},1.18f);
 for(int i=0;i<67;i++){
 F x=(hsh(i,18)-.5f)*6.6f,y=(hsh(i,37)-.5f)*3.5f,z=1+9*hsh(i,79);
 F flow=.65f*move*sinf(z*.78f+i*.37f);
 V c={x+flow,y+.24f*move*cosf(i*3.2f),z};
 // central elongated liquid pathway, embedded in ice
 if(fabsf(x)<.74f&&fabsf(y)<.6f) continue;
 F sc=.62f+1.1f*sq(hsh(i,26));
 iceGrain->draw(58,[&](V p){return rotY(V{p.x,p.y*.84f,p.z*1.17f},i*2.4f+.07f*move)*sc+c;},.31f,.82f,.34f,.42f,{112,186,221});
 }
 // Liquid-rich intergranular channel; tracers represent compounds, not organisms.
 for(int i=0;i<100;i++){
 F z=1+fmodf(hsh(i,48)*9+u*.16f,9.f);
 V c={.61f*sinf(i*3.7f+z*.57f),.38f*cosf(i*4.2f+z*.43f),z};
 mote(c,.018f+(type==2?.036f:.016f)*hsh(i,51),.65f);
 }
}
// Actual supplied print meshes, adapted body joining and stacked rotor pairs.
static void dragon3(V c,F yaw,F pitch,F scale,F rotor){
 auto transform=[&](V p){return rotY(rotX(p,pitch),yaw)*scale+c;};
 for(int i=1;i<=2;i++)dfMesh[i]->draw(103,[&](V p){return transform(p);},.19f,.86f,.39f,.08f,{157,124,81});
 dfMesh[3]->draw(103,[&](V p){return transform(p+V{0,1.8f,-.56f});},.18f,.85f,.42f,.09f,{173,149,103});
 dfMesh[4]->draw(103,[&](V p){return transform(p+V{0,1.99f,-.56f});},.18f,.85f,.42f,.09f,{173,149,103});
 dfMesh[5]->draw(103,[&](V p){return transform(rotX(p,.37f)+V{0,2.18f,-.55f});},.18f,.85f,.37f,.08f,{174,147,103});
 dfMesh[6]->draw(103,[&](V p){return transform(p+V{.66f,.15f,-1.08f});},.22f,.83f,.33f,.11f,{165,130,85});
 for(int j=0;j<4;j++){
  F x=(j%2==0?-1:1)*1.14f,z=j<2?1.25f:-.66f;
  for(int k=0;k<2;k++){
   F spin=fabsf(rotor)*(k?1:-1)*(j%2?1:-1)+j*.71f;
   dfRotors[j][k]->draw(103,[&](V p){return transform(rotY(p,spin)+V{x,1.52f,z});},.22f,.69f,.16f,.10f,{152,121,83});
   if(rotor>0){
    F yy=1.52f+(k?-.16f:.16f);
    V C=transform({x,yy,z});
    for(int n=0;n<48;n++){F a=2*pi*n/48,b=2*pi*(n+1)/48;V A=transform({x+.79f*cosf(a),yy,z+.79f*sinf(a)}),B=transform({x+.79f*cosf(b),yy,z+.79f*sinf(b)});triAlpha(px(pos(C),1),px(pos(A),1),px(pos(B),1),{69,65,58},.045f);}
   }
  }
 }

}
static void ground3(F t,bool crater,bool machine,bool landed){
 reset3();activeTerrainMode=crater?8:7;
 sun=crater?V{-.60f,.50f,.58f}.unit():V{-.84f,.31f,-.45f}.unit();
 F u=t-(crater?390.26f:331.06f),z=crater?20+u*.12f:7+u*.58f;
 F x=crater?2.f*sinf(u*.08f):2.5f*sinf(.06f*u);
 if(t>522.34f){u=t-522.34f;z=48+u*1.05f;x=-2+.4f*u;}
 F flight=landed?0:(t>522?1.f:1.f-s(374,380.69f,t));
 if(crater)flight=0;
 if(!crater&&t>=380.69f&&t<390.26f){z=7+(380.69f-331.06f)*.58f;x=2.5f*sinf(.06f*(380.69f-331.06f));}
 if(crater&&machine){z=24;x=-2.8f;}
 auto ht=[&](F xx,F zz){return crater?craterHeight(xx,zz):duneHeight(xx,zz);};
 V p={x,ht(x,z)+.03f+flight*3.35f,z};
 if(machine){
  craftShadow3={p.x-.65f*flight,p.y,p.z+.47f*flight};craftFly3=flight;
  // Distinct flyby, hardware close-up, touchdown, field inspection and final departing composition.
  F az=2.20f+.044f*u,el=.18f+.14f*sinf(.14f*u),width=8.0f,rad=7.1f;
  if(!crater&&t<380.69f){
   F q=s(349.46f,356.5f,t),tracking=s(359.94f,367.8f,t),power=s(371.22f,375.f,t);
   width=mix(14.f,6.8f,q)+5.5f*tracking*(1-power);rad=width*.90f;el=mix(.42f,.19f,q)+.28f*tracking*(1-power);
  }else if(crater&&t<418.58f){width=mix(11.5f,6.0f,s(408.13f,415.f,t));rad=width*.93f;az=.9f+.18f*(t-408.13f);}
  else if(crater){width=8.0f+3.8f*s(454,470,t);rad=width;az=2.8f+.12f*(t-454);}
  if(t>522){az=3.9f+u*.05f;width=7.2f+u*.95f;rad=width*.95f;el=.20f+u*.035f;}
  camera(p+V{0,1.0f,0},width,az,el,rad);
 }else{
  F q=s(331.06f,340.82f,t);
  lens({-17+7*sinf(u*.07f),mix(8.5f,18.5f,q),z-18},{0,1.2f,z+18},1.22f);
 }
 // persistent terrain patch in world coordinates, distant silhouette and near detail.
 F centerZ=crater?26:36;
 drawPbrTerrain(-95,95,centerZ-92,centerZ+150,134,180,crater?8:7);
 drawPbrTerrain(-15,15,centerZ-17,centerZ+22,95,105,crater?8:7);
 for(int i=0;i<125;i++){
  F xx=(hsh(i,172)-.5f)*65,zz=centerZ-35+100*hsh(i,179),sc=.085f+.40f*sq(hsh(i,37));
  if(fabsf(xx-x)<2.2f&&fabsf(zz-z)<2.8f)continue;
  if(len(V{xx,ht(xx,zz),zz}-eye)>44)continue;
  rockFaceMesh->draw(42,[&](V a){return rotY(a,i)*sc+V{xx,ht(xx,zz)-.07f*sc,zz};},.22f,.71f,.09f,.12f,{136,99,73});
 }
 if(machine){
  F yaw=crater?.8f:.4f+.18f*sinf(u*.18f);
  F rotor=t<374?t*47.f:374*47.f+47.f*(min(t,380.69f)-374)*(1-.5f*s(374,380.69f,min(t,380.69f)));
 if(landed)rotor=-rotor;
  if(crater)rotor=-2.3f;
  dragon3(p,yaw,-.04f*flight,1,rotor);
 }
}
#include "p3_new.inc"
void direct(){
 F t=min(T,AUDIO_END);
 if(t<15.34f){
  T=597.433333f+t*.55f;
  directP2();
  return;
 }
 if(t<22.24f){reset3();activeTerrainMode=2;F z=58+(t-15.34f)*3.2f;lens({canyonCenter(z)+8,7.0f,z},{canyonCenter(z+10),1.6f,z+17},1.15f);drawPbrTerrain(-25,25,z-15,z+95,120,150,2);drawMethaneLiquid(-50,50,z-10,z+115,30,45,.08f);return;}
 if(t<39.98f){globeSlice3(t,0);return;}
 if(t<63.38f){magnificentOrbit(t,false);return;}
 if(t<83.45f){reset3(true);drawOrbitalCassiniScene((t-63.38f)*.15f,0,false);return;}
 if(t<97.54f){globeSlice3(t,0);return;}
 if(t<120.42f){magnificentOrbit(t,true);return;}
 if(t<131.78f){reset3(true);drawOrbitalCassiniScene((t-120.42f)*.11f,0,false);return;}
 if(t<144.26f){packedIce(t,0);return;}
 if(t<175.46f){
  F model=s(166.37f,172.9f,t);globeSlice3(t,model,true);return;
 }
 if(t<204.02f){macro3(t,0);return;}
 if(t<232.18f){packedIce(t,1);return;}
 if(t<254.34f){packedIce(t,3);return;}
 if(t<269.06f){atmosphericTitan(t);return;}
 if(t<309.f){packedIce(t,2);return;}
 if(t<331.06f){reset3(true);exposureGain=.82f;F q=s(309,331,t);camera({0,0,4},mix(6.3f,12.6f,q),.23f+.55f*q,.10f,10.f);titan3({0,0,4},2.60f,.45f+.38f*q);return;}
 if(t<349.46f){ground3(t,false,false,false);return;}
 if(t<380.69f){ground3(t,false,true,false);return;}
 if(t<390.26f){ground3(t,false,true,true);return;}
 if(t<408.13f){
 ground3(t,true,false,true);
 // transient impact-melt interpretation concealed beneath ice, shown as exposed crater before refreezing
 F q=s(390.26f,396.10f,t)*(1-s(401.3f,408.13f,t));
 if(q>.01f)for(int i=0;i<40;i++){
 F x=(hsh(i,68)-.5f)*14,z=26+(hsh(i,69)-.5f)*14,rr=.45f+1.45f*hsh(i,40);
 for(int j=0;j<14;j++){
 F a=2*pi*j/14,b=2*pi*(j+1)/14;V A={x+rr*cosf(a),0,z+rr*sinf(a)},B={x+rr*cosf(b),0,z+rr*sinf(b)},C={x,0,z};
 for(V* v:{&A,&B,&C})v->y=craterHeight(v->x,v->z)+.018f;
 triAlpha(px(pos(A),1),px(pos(B),1),px(pos(C),1),{74,111,115},q*.45f);
 }}
 return;
 }
 if(t<418.58f){ground3(t,true,true,true);return;}
 if(t<454.f){globeSlice3(t,t>=445.06f? s(445.06f,449.f,t):0,false,true);return;}
 if(t<470.26f){ground3(t,true,true,true);return;}
 if(t<477.86f|| (t>=517.14f&&t<519.62f)){huygensRecap(t);return;}
 if(t<487.33f||(t>=519.62f&&t<522.34f)){reset3(true);drawOrbitalCassiniScene((t-477.86f)*.04f,0,false);return;}
 if(t<497.06f){
 reset3();activeTerrainMode=2;F u=t-487.33f;F z=55+u*5.5f;
 lens({canyonCenter(z)+3,8+u*.34f,z},{canyonCenter(z+15),1,z+20},1.3f);
 drawPbrTerrain(-35,35,z-15,z+90,126,145,2);drawMethaneLiquid(-70,70,z-20,z+140,26,35,.08f);return;
 }
 if(t<505.78f){reset3();F u=t-497.06f;activeTerrainMode=3;lens({2*cosf(u*.2f),5.1f+u*.3f,30+u*4},{0,0,60+u*4},1.25f);drawPbrTerrain(-75,75,0,220,130,160,3);drawMethaneLiquid(-140,140,-10,300,28,36,.08f);return;}
 if(t<517.14f){packedIce(t-235.f,2);return;}
 // Last scene is future flight, not a still logo.
 ground3(t,false,true,false);
}

static void drawSaturnRings(V center, F rIn, F rOut, F tiltX, F tiltZ, F satRadius) {
  const int NSEG = 112, NRAD = 44;
  for (int ir = 0; ir < NRAD; ir++) {
    F f0 = F(ir) / NRAD, f1 = F(ir + 1) / NRAD, fm = 0.5f * (f0 + f1);
    V col; F alpha = 0.f;
    saturnRings->sample(fm, col, alpha);
    if (alpha < 0.03f) continue;
    F r0 = rIn + (rOut - rIn) * f0, r1 = rIn + (rOut - rIn) * f1;
    for (int j = 0; j < NSEG; j++) {
      F a0 = 2.f * pi * j / NSEG, a1 = 2.f * pi * (j + 1) / NSEG;
      auto pt = [&](F rr, F aa) {
        V p = {rr * cosf(aa), 0, rr * sinf(aa)};
        return rotZ(rotX(p, tiltX), tiltZ) + center;
      };
      V p00 = pt(r0, a0), p01 = pt(r0, a1), p10 = pt(r1, a0), p11 = pt(r1, a1);
      V mid = (p00 + p11) * 0.5f - center;
      F projSun = mid.dot(sun);
      F shad = 1.0f;
      if (projSun < 0.f) {
        V perp = mid - sun * projSun;
        F distAxis = sqrtf(perp.x * perp.x + (perp.y / 0.902f) * (perp.y / 0.902f) + perp.z * perp.z);
        shad = s(satRadius * 0.96f, satRadius * 1.03f, distAxis);
        shad = 0.06f + 0.94f * shad;
      }
      V shadedCol = col * (0.94f * shad);
      triAlpha(px(pos(p00), 1.f), px(pos(p01), 1.f), px(pos(p11), 1.f), shadedCol, alpha * 0.92f);
      triAlpha(px(pos(p00), 1.f), px(pos(p11), 1.f), px(pos(p10), 1.f), shadedCol, alpha * 0.92f);
    }
  }
}

static void drawCassiniOrbiter(V pos, F sc, F yaw, F pitch) {
  if (!cassiniMesh) return;
  cassiniMesh->draw(60, [&](V p) { return rotX(rotY(p, yaw), pitch) * sc + pos; }, 0.24f, 0.95f, 0.38f, 0.28f, {235, 185, 125});
}

static void drawOrbitalCassiniScene(F tLocal, F pulseFrac, bool echoReturns) {
  spaceBgMode = true;
  hazeDensity = 0.0f; hazeHeightScale = 0.0f; sunGlowAmt = 0.0f;
  sun = V{-0.62f, 0.44f, 0.65f}.unit();

  eye = {2.1f*sinf(T*.155f), 2.8f+1.8f*cosf(T*.146f), -14.f+3.f*sinf(T*.164f)}; aim = {0.f, 0.4f, 4.0f};
  D = (aim - eye).unit(); X = D.cross(crossY).unit(); Y = X.cross(D);
  dist = len(aim - eye); span = 14.5f; foc = dist * W / span;

  if (titanGlobe) {
    V titanPos = {0.f, -21.8f, 12.5f};
    titanGlobe->draw(20, [&](V p) { return rotY(p, 0.65f + tLocal * 0.008f) * 21.0f + titanPos; }, 0.12f, 0.92f, 0.08f, 0.58f, {245, 152, 62});
  }

  V cPos = {-2.8f + tLocal * 0.12f, 2.25f - 0.04f * sinf(tLocal * 0.4f), -1.8f};
  drawCassiniOrbiter(cPos, 1.38f, 0.85f + tLocal * 0.03f, 0.25f);

  V dishPt = cPos + V{0.35f, -0.45f, 0.25f};
  V seaPt  = {0.8f, -0.95f, 5.2f};
  V side = (seaPt - dishPt).cross(D).unit();

  auto drawPulseArc = [&](F frac, V col, F alpha, F halfW) {
    V center = mix(dishPt, seaPt, frac);
    drawThinLine(center - side * halfW, center + side * halfW, 0.048f, col, alpha);
  };

  if (pulseFrac < 0.52f) {
    F u = pulseFrac / 0.52f;
    for (int k = 0; k < 3; k++) {
      F uk = u - k * 0.085f;
      if (uk > 0.02f && uk < 0.98f) drawPulseArc(uk, {120, 212, 255}, (0.88f - k * 0.22f), 0.25f + uk * 0.95f);
    }
  } else if (echoReturns) {
    F u = (pulseFrac - 0.52f) / 0.48f;
    for (int k = 0; k < 3; k++) {
      F uk = 1.f - (u - k * 0.085f);
      if (uk > 0.02f && uk < 0.98f) drawPulseArc(uk, {168, 242, 255}, (0.90f - k * 0.24f), 0.25f + uk * 0.95f);
    }
  }
}
#include "water.inc"
void direct() {
  F t = min(T, AUDIO_END);
  spaceBgMode = false;
  sun = V{-0.36f, 0.66f, 0.66f}.unit();
  skyTop = {50, 24, 9}; skyBot = {128, 64, 21}; hazeCol = {118, 56, 18};
  hazeDensity = 0.015f; hazeHeightScale = 0.085f; exposureGain = 1.0f;
  sunGlowAmt = 0.24f; sunScreenDir = V{-0.22f, 0.42f, 0.88f}.unit();
  liquidWaveAmp = 0.0f; liquidCurrentSpeed = 0.0f;
  magicPatchAmt = 0.0f; underwaterAmt = 0.0f; underwaterDepthM = 0.0f; floodlightAmt = 0.0f;
  activeTerrainMode = 2; seabedDepthBase = -1.70f; seabedSlopeMode = 0.0f;

  volatile F tP1 = 366.0f;
  F p1OpenSea = s(346.7f, 368.50f, (F)tP1);
  F p1Z = 14.f + 26.f * s(286.31f, 307.74f, (F)tP1) + 1.4f * s(307.74f, 326.5f, (F)tP1) + 133.f * s(326.5f, 366.f, (F)tP1);
  F p1Cx = canyonCenter(p1Z);
  F p1CamY = mix(mix(mix(2.15f, 2.75f, 0.f), 1.05f, 0.f), 1.25f, p1OpenSea);
  V p1Eye = {p1Cx, p1CamY, p1Z};
  F p1AheadZ = p1Z + 18.f;
  V p1Aim = {mix(canyonCenter(p1AheadZ), p1Cx, p1OpenSea * 0.72f), p1CamY - 0.16f * p1OpenSea, p1AheadZ};
  F p1Span = mix(mix(11.0f, 11.4f, 0.f), 22.0f, p1OpenSea);

  if (t < 31.26f) {
    F glideOut = s(0.0f, 10.68f, t), climbWide = s(10.68f, 23.92f, t);
    V e = p1Eye + V{2.5f * glideOut - 5.5f * climbWide, -0.25f * glideOut + 4.2f * climbWide, 16.f * glideOut + 22.f * climbWide};
    V a = p1Aim + V{3.5f * glideOut - 6.0f * climbWide, -0.20f * glideOut + 2.0f * climbWide - 6.f*s(23.92f,31.26f,t), 18.f * glideOut + 28.f * climbWide};
    eye = e; aim = a; D = (aim - eye).unit(); X = D.cross(crossY).unit(); Y = X.cross(D);
    dist = len(aim - eye); span = mix(p1Span, 28.0f, climbWide); foc = dist * W / span;
    drawPbrTerrain(-90.f, 90.f, 0.f, 310.f, 180, 310, 2);
    // Preserve the inherited opening geometry; coastal assets appear in later shots.
    drawMethaneLiquid(-145.f, 145.f, 0.f, 620.f, 12, 40, 0.08f);
    return;
  }
 if(t<38.32f || (t>=261.2f&&t<269.76f)||(t>=491.36f&&t<502.03f)){
 F u=t-(t<39?31.26f:t<300?261.2f:491.36f);
 drawOrbitalCassiniScene(u*1.8f,fmodf(u*.33f,1.f),true);return;}
 if(t<103.76f){
 F q=s(38.32f,58,t),high=s(50,64,t),low=s(85,102,t);
 F x=mix(-13,8,q)+7*s(64,87,t)-22*low;
 lens({x,2+high*25-25*low, -4+7*q+5*low},{x*.4f,0,17+5*high},1.35f);
 erosionMech=t<70?0:2;erosionProg=t<70?s(64.24f,69.9f,t):s(70,92,t);
 liquidWaveAmp=.94f*s(70,76,t);
 drawPbrTerrain(-65,65,1,126,220,186,6);
 drawMethaneLiquid(-100,100,-16,140,28,40,.08f);return;}
 if(t<148.4f || (t>=228.88f&&t<261.2f)||(t>=299.36f&&t<309.76f)){
 F rise=s(128,138,t)*(1-s(141,148.4f,t)),wide=s(236,258,t)*(1-s(261,269,t));
 F z=153+12*s(100,130,t)+16*s(130,148,t)+8*wide+12*s(299,309,t);
 F ht=1.2f+23*rise+17*wide-1.04f*s(299.36f,309.76f,t);
 if(t>=228.88f&&t<250)ht-=.98f*(1-wide);
 lens({-5,ht,z},{-4,.07f+rise*12,z+5+wide*11});
 drawPbrTerrain(-86,86,100,310,140,180,2);
 liquidWaveAmp=.55f*s(228,231,t)*(1-s(234,239,t));
 drawMethaneLiquid(-130,130,60,550,24,40,.08f);
 if(t>130&&t<149)for(int i=0;i<3400;i++){
 F y=30*fmodf(hsh(i,41)+.04f*(149-t),1.f);
 mote({-9+10*hsh(i,42),y,181+9*hsh(i,43)},.012f,s(130,136,t)*.84f);}
 if(t>228&&t<240)for(int i=0;i<380;i++){
 F age=t-228.8f-hsh(i,15)*7;
 if(age>=0&&age<1.8f) mote({-4.1f+2*(hsh(i,27)-.5f),.081f,157+3*hsh(i,26)},.03f+.085f*age,.88f*(1-age/1.8f),true);}
 return;}
 if(t<203.04f){
 F q=s(148.4f,166,t),join=s(165.04f,174,t),wet=s(188.24f,197,t),sink=s(195,203,t);
 F macro=s(168,175,t)*(1-s(177,182,t))+.77f*s(186,191,t)*(1-s(192,197,t));
 V core={0,.081f-.58f*sink,4};
 F az=2.55f+.028f*(t-148),r=3.4f-1.8f*q-1.05f*macro+1.3f*sink;
 camera({0,.08f,4},1.25f*r,az,.29f+.42f*s(153,170,t)-.35f*wet,r);
 sun=V{.5f,.68f,-.4f}.unit();hazeDensity=.035f;
 drawMethaneLiquid(-100,100,-80,110,26,28,.08f);
 for(int i=0;i<16;i++){
 F a=i*2.4f,f=s(165+3*hsh(i,28),173+3*hsh(i,43),t);
 F radius=sqrtf(i/16.f)*(.39f+(1-f)*(1.8f+hsh(i,11)));
 F sc=.054f+.084f*hsh(i,13);
 V c=core+V{radius*cosf(a),.015f*sinf(a+t)+.041f*f-.04f*wet,radius*sinf(a)};
 pumiceMesh->draw(72,[&](V p){p=p*(.84f+.31f*noise(p.x*5+i,p.z*6)+.12f*noise(p.x*19,p.y*19));p.y*=1.4f;return rotY(rotZ(p,.2f*sinf(a+t*.34f)+wet*.29f),a)*sc+c;},.25f-.16f*wet,.96f-.55f*wet,.22f,.17f,{227,164,86});
 }
 for(int i=0;i<1600;i++){
 F a=i*2.4f,rad=sqrtf(hsh(i,37))*(2.35f-1.88f*join);
 F y=max(0.f,(148+17*hsh(i,42)-t)*.16f);
 mote(core+V{rad*cosf(a),y+.004f+join*hsh(i,742)*.093f,rad*sinf(a)},.0015f+.004f*hsh(i,58),.9f);}
 for(int i=0;i<55;i++){
 F u=t-188.3f-hsh(i,87)*6.6f;
 if(u>0&&u<1.3f)mote({hsh(i,76)*.66f-.33f,.087f+.02f*u,3.6f+.8f*hsh(i,75)},.014f*s(0,.4f,u),1-s(.65f,1.3f,u),true);}
 return;}
 if(t<228.88f){
 F u=s(203,227,t);submerged(3,0);lens({-.54f+u,-1.65f+.8f*u,1.7f+u},{0,-.55f+u*.95f,4},1.35f);
 drift(1,7,t,.004f,.004f);
 for(int i=0;i<650;i++){
 F phase=fmodf(hsh(i,84)+(t-200)*(.11f+.055f*hsh(i,36)),1.f);
 F a=s(213+6*hsh(i,73),223,t);
 mote({(hsh(i,34)-.5f)*2+.065f*sinf(i+phase*9),-2.17f+2.24f*phase,3.16f+1.84f*hsh(i,29)},(.004f+.025f*sq(hsh(i,24)))*a*s(0,.27f,phase),a*s(1,.965f,phase),true);}
 return;}
 if(t<299.36f || (t>=502.03f&&t<536.4f)){
 bool kr=t>500;F u=t-(kr?502.03f:269.76f),drop=kr?s(8,17,u):0;
 submerged(45+90*drop,.76f);lens({1.55f*cosf(.16f*u),-.43f-.43f*s(0,14,u)-1.6f*drop,.26f+u*.047f},{0,-1.08f-3*drop,4},1.28f);
 hazeDensity=.18f+.62f*drop;if(drop<.85f)floorSet(-2.2f-13*drop);
 F cycle=(!kr&&u<4.48f)?u/4.48f:fmodf(u/5.6f,1.f);
 F h=drop>.6f?6*cycle:4.18f*min(cycle,1-cycle);
 if(t<514.32f)for(int j=0;j<5;j++)ping(-h-j*.035f,.5f+h*.44f+j*.024f,(1-j*.16f)*(1-s(2,5,h)),4);
 if(kr&&t>=514.32f){
 F f=s(514.32f,516,t);
 for(int j=0;j<3;j++){F v=fmodf((t-514.32f)*.23f+j*.3333f,1.f);
 for(int i=0;i<420;i++){F a=i*2*pi/420,rad=.24f+.96f*v;
 mote({rad*cosf(a),-2.12f-4.3f*v,4+rad*sinf(a)},.013f,f*s(0,.14f,v)*s(1,.45f,v),true);}}}
 drift(0,12,t,.006f,.008f);return;}
 if((t>=364.48f&&t<371.84f)||(t>=552.24f&&t<562.96f)){
 int n=t>500?2:1;F u=t-(n==1?364.48f:552.24f);
 submerged(55,.65f);hazeDensity=.067f;camera({0,-.75f*n,4},3.62f*n,2.58f+.092f*u,.05f,3.15f*n);
 if(n==1)floorSet(-1.82f);
 for(int j=0;j<n;j++)skyscraperMesh->draw(91,[&](V p){return p*1.5f+V{0,-1.5f*(1+j),4};},.61f,.48f,.06f,.28f,{170,214,242});
 drift(-4,12,t,.006f,.009f);return;}
 if(t<402.8f||t>=536.4f){
 bool last=t>500;F u=t-(last?536.4f:309.76f);
 F prog=last?s(27,58,u):s(17,60,u),z=1+.26f*u;
 F dep=last?mix(165,320,s(0,36,u)):mix(2,166,s(0,57,u));
 F above=last?0:1-s(14,27,u);
 F floorRise=last?s(34,46,u):s(24,56,u);
 F base=last?-13.f:-6.6f;
 submerged(dep,.15f+floorRise*1.12f);
 F y=mix(last?-2.f:-.45f,base+.63f,floorRise);
 F x=.7f*sinf(.21f*u)+1.36f*s(385,399,t)*(1-s(402,405,t))+1.12f*s(585,597,t);
 lens({x,y,z},{1.13f*sinf(.21f*u+.8f),y+2.1f*above-.51f*floorRise-.37f*sinf(.235f*u),z+2.32f},1.3f);
 if(last)hazeDensity=.85f-.65f*floorRise;
 if(!last||t>=580.16f)floorSet(base);drift(0,34,t,.014f,.019f);
 if(last&&t<580.16f) {
   for(int i=0;i<8;i++){
    F age=t-536.4f-i*2.8f,sc=.052f+.043f*hsh(i,65);
    V c={.59f*sinf(i*4.2f+.15f*age),y+1.58f-age*.23f,z+2.15f+.64f*cosf(i+age*.28f)};
    if(fabsf(c.y-y)<3) pumiceMesh->draw(72,[&](V p){return rotZ(rotY(p,.27f*age+i),.34f*age)*sc+c;},.32f,.92f,.22f,.4f,{215,166,90});
   }
 }
 if(last&&t<581){
 for(int i=0;i<190;i++){
 F d=hsh(i,77),a=2*pi*hsh(i,17),f=fmodf(hsh(i,103)+u*.047f,1.f);
 V p={1.3f*cosf(a)+.45f*sinf(i+u*.42f),y+5*f-2.5f,z+1+6*d};
 mote(p,.009f+.031f*sq(hsh(i,272)),s(0,.25f,f)*s(1,.8f,f)*(1-s(578,581,t))*.64f);
 }}
 return;}
 if(t<435.76f){
 F q=s(402.8f,435.76f,t),z=7+128*q;
 activeTerrainMode=3;hazeDensity=.012f;
 lens({15*cosf(q*5),10+21*s(0,.5f,q)-20*s(.64f,1,q),z},{0,0,z+25},1.42f);
 drawPbrTerrain(-110,110,0,300,190,264,3);drawMethaneLiquid(-180,180,-10,400,32,48,.08f);return;}
 if(t>=444.08f&&t<461.52f){
 spaceBgMode=true;hazeDensity=0;sun=V{-.62f,.44f,-.65f}.unit();
 F u=(t-444.08f)/17.44f,ph=pi*.55f+2*pi*u;
 lens({-3+u*7,4+u*5,-17},{0,0,3},1.22f);
 saturnGlobe->draw(20,[&](V p){return rotZ(V{p.x,p.y*.90f,p.z},.18f)*2.8f+V{0,0,3};},.1f,.8f,.04f,.2f,{235,198,140});
 drawSaturnRings({0,0,3},3.6f,6.5f,.10f,.18f,2.8f);
 titanGlobe->draw(21,[&](V p){return p*.43f+V{8.25f*cosf(ph)-.24f,0,3+8.24f*sinf(ph)};},.18f,.92f,.05f,.40f,{225,142,65});return;}
 F u=t<444.08f?t-435.76f:t-461.52f+8.32f,z=3+2.94f*u;
 activeTerrainMode=4;liquidCurrentSpeed=1;liquidWaveAmp=.53f;
 F y=14-13.51f*s(0,17,u)+6*s(27,38,u);
 lens({seldonCenter(z),y,z},{seldonCenter(z+7),.04f,z+7+y*.46f},1.32f);
 drawPbrTerrain(-65,65,-4,202,138,226,4);drawMethaneLiquid(-110,110,-10,320,28,45,.08f);
}

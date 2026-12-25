// EP002 / the clearing. All action is evaluated in absolute time, including cutaways.
void vest(){
 V pole{5,0,-.65};trunk(5,-.65,.26,7,0);
 V O={4.43f,1.63f,-.43f};
 tube(pole+V{.17,1.28,0},O+V{-.29,.08,0},.079,.024,0x563b21,BARK);
 for(int j:{-1,1})for(int i=0;i<64;i++)for(int l=0;l<50;l++){
 auto fold=[&](int i,int l){
 F y=l/50.f,q=i/64.f;
 F dx=.008+.191*q+.113*sqrtf(y)*q+.066*(1-q)*(1-s(0,.36,y));
 F z=.04+.024*sinf(15*q+y*2+.22*sinf(T*2))+.047*sinf(pi*q)+.068*y*y*sinf(T*1.85+4*q);
 return O+V{dx*j+.027f*y*sinf(T*2),-.666f*y-.065f*q+.04f*sinf(8*q)*y*y,z};};
 bool trim=(l>26&&l<31)||(l>39&&l<43)||(i>21&&i<34&&l<29);
 quad(fold(i,l),fold(i+1,l),fold(i+1,l+1),fold(i,l+1),trim?0xffebbe:0xff5505,0,1.68);}
}
void box(V p,V h,int c){
 V a{h.x,0,0},b{0,h.y,0},d{0,0,h.z};
 for(int j:{-1,1}){V q=p+a*j;quad(q-b-d,q-b+d,q+b+d,q+b-d,c);
 q=p+b*j;quad(q-a-d,q-a+d,q+a+d,q+a-d,c);
 q=p+d*j;quad(q-a-b,q-a+b,q+a+b,q+a-b,c);}}
void traps(){
 for(int j:{-1,1}){
 V P={0,.84f,1.71f*j};trunk(0,j*2.014,.219,8,.05);
 tube({0,.794,2.014f*j},{0,.877,2.014f*j},.285,.285,0x393125,0,32);
 box(P,{.104,.148,.061},0x585c42);
 box(P+V{0,.089f,-.063f*j},{.084,.041,.009},0x15190f);
 for(int i=-2;i<=2;i++)for(int l:{-1,1})
 oval(P+V{.03f*i,.089f+.016f*l,-.074f*j},{.011,.011,.005},0x707069,0,12);
 V A=P+V{0,.003f,-.06f*j},d={0,0,-.029f*j};
 tube(A,A+d,.048,.041,0x1a1c18,0,40);
 oval(A+d,{.038,.038,.011},0x16222b,0,36);
 oval(A+d+V{.011,.014,-.009f*j},{.009,.006,.002},0xb3d2cc,LIGHT,20);
 oval(A+V{0,-.088f,-.008f*j},{.042,.031,.019},0xaba98b,0,24);}}
void flowers(){
 for(int j=0;j<14;j++){
 F x=-10.2f+.103f*j;
 V p={x,0,.61f+.23f*sinf(j*29.f)};
 V b=p+V{.08f*sinf(3*j+T),.44f+.144f*cosf(17*j),0};
 tube(p,b,.006,.003,0x62823d);frond(p,j*1.8,.37,0x83a246);
 for(int i=0;i<8;i++){
 F a=i*pi/4;oval(b+V{.038f*cosf(a),.035f*sinf(a),.006},{.037,.017,.015},j%3==0?0x6a8fee:j%3==1?0xff5c12:0xf5ca49,0,12,0,a);}
 oval(b+V{0,0,.012},{.022,.022,.018},0xfeca44);}
}
// Small field of retinal photoreceptors, schematic geometry with separate outer segments.
void retina(){
 F approach=E(37,40),split=E(40,42),turn=E(37,43);
 camera({-.12f+.12f*approach,.53f,.0},2.4-.99*approach+1.33*split,-.61+.72*turn,.44-.335*approach,2.92,1.62);
 int palette[]={0x609fec,0x50c696,0xf68c5d};
 for(int j=-6;j<=1;j++)for(int i=-9;i<=9;i++){
 F h=hsh(i,j);bool hero=j==0&&abs(i)<=1;
 F spread=.215+.092*split;V base={spread*(i+.4f*(j%2)),0,j*.293f};
 if(!hero&&j>=0&&abs(i)<4)continue;
 F k=hero?1.f:.64f+.22f*h;
 F n=1-B(43.18,44.02);
 if(hero&&i==1)k*=n;
 if(hero&&i<=0)base.x+=.154*(1-n);
 if(k<.005)continue;
 int col=hero&&U>39+(i+1)*.53?palette[i+1]:0x6c9691;
 V q=base+V{0,.36f*k,0},top=q+V{0,.21f*k,0};
 tube(base,q,.02,.033,0x4a7b79,0,10);
 oval(base+V{0,.245f*k,0},{.071f*k,.133f*k,.071f*k},0x689796,0,18);
 oval(q+V{0,.109f*k,0},{.085f*k,.137f*k,.085f*k},col,0,24);
 int slices=hero?35:8;
 for(int l=0;l<slices;l++){
 F y=l/F(slices),w=.068*(1-.71*y)*k;
 tube(top+V{0,.389f*y*k,0},top+V{0,.389f*(y+.94f/slices)*k,0},w,w*.976,col,0,hero?22:8);}
 if(hero&&beat>=39){
 F z=fmodf((T-at[39])*.68f+.213f*(i+1),1.f);
 oval(top+V{0,k*(.91f-.52f*z),0},{.011,.058,.011},0xffedb1,LIGHT,14);}
 }}
void direct(){
 head=catPos({-.29,.81,0});dh=grazing({.81,1.38,0});
 V body{tx+.47f,ty+.68f-.62f*low,0};
 V shoulder{tx+.218f,ty+.722f-.75f*low+bob,.216};
 V ear=hpt({.07,.132,.134}),nearEye=hpt({-.128,-.023,.084});
 F drift=.014f*sinf(.42f*T);
 auto findHer=[&](){camera({-2.1f+drift,.78f,0},9.64,-.39+.012f*sinf(.31f*T),.055,12,.22);};
 auto profile=[&](F w,F a){camera(body,w,a+drift,.098,4.3,.9);};
 auto face=[&](F w,F a){camera(head+V{0,.021,0},w,-1.57+headYaw+a+drift,.08,1.82,1.31);};
 auto eyes=[&](F w){camera(nearEye,w,-1.57+headYaw+.26,.076,1.49,1.45);};
 auto sambar=[&](F w,F a){camera(dh+V{.026,.017,0},w,a,.09,2.25,1.31);};
 auto survey=[&](F q){camera({-4.91f-.65f*q,.36,0},15.6-.65*q,.019,1.363-.22*q,18,.11);};
 auto coat=[&](){camera(body+V{0,.02,0},3.81,-.4+drift,.091,3.55,.68);};
 if(beat<3)findHer();
 else if(beat==3)camera({.159,.64,0},3.58-.52*E(3,4),-.64,.11,5.58);
 else if(beat==4)camera(ear,.59,-.72,.14,1.21,1.6);
 else if(beat==5)camera(mix(ear,body+V{.334,.11,0},E(5,6)),1.35+.58*G(5,6),-.31,.083,2.24);
 else if(beat==6)face(1.16,.028);
 else if(beat==7)findHer();else if(beat==8)findHer();
 else if(beat<11)profile(3.43-.61*E(9,11),-.68+.22*E(9,11));
 else if(beat==11)camera(body,4.73,-.86,.53,6.7);
 else if(beat<14)camera(shoulder,.81-.2*E(12,14),-.09,.13,1.9);
 else if(beat==14&&U<14.52)survey(G(14,15));
 else if(beat<16)camera(doe+V{.119,.639,0},4.12-.4*E(14,16),.55,.078,4.06);
 else if(beat==16){
 if(U<16.56)camera(dh+V{-.13,.09,0},1.93-.22*B(16,16.56),.18,.08,2.25,.9);
 else camera(dh+V{-.19,.106,.086},1.98-.11*B(16.56,17),.3,.056,1.36,1.59);}
 else if(beat==17)profile(3.34,-.94+.44*G(17,18));
 else if(beat<20)camera({-3.46f-4.26f*E(18,20),.27,0},6.43,-.15,1.09,7.11,.43);
 else if(beat==20)survey(G(20,21));
 else if(beat==21)camera({-6.09,.194,0},3.88,.44,.34,4.79,.72);
 else if(beat==22)face(.91,.54);
 else if(beat==23)sambar(1.25,.67);
 else if(beat==24&&U<24.6)profile(3.66,-.65+.41*G(24,25));
 else if(beat<26)camera(shoulder,1.37-.48*E(24,26),-.36,.11,2);
 else if(beat<27)camera(body,4.18+.57*G(26,27),-.27,.063,5.01,.56);
 else if(beat<29){camera({4.57,1.22,-.38},2.96-.87*E(27,29),.27-.23*G(27,29),.04,4.19);vest();}
 else if(beat==29)camera(body+V{0,.02,0},3.15-.35*E(29,30),-.44,.11,3.35,.68);
 // Continuous green coat scene: smooth elevated zoom-out showing green tiger in untouched forest
 else if(beat>=30&&beat<35){
  F z=E(30,35);
  camera(body+V{0,.05f+.08f*z,0},2.80f+2.65f*z,-.44f+.22f*z,.11f+.28f*z,3.25f+2.95f*z,.62f);
 }
 else if(beat==35)face(.92-.23*E(35,36),.28);
 else if(beat==36)eyes(.52-.14*E(36,37));
 else if(study){retina();return;}
 else if(beat==45)sambar(1.83,.16);
 else if(beat<49){camera({-9.71,.409,.72},1.64,.33-.53*E(46,48),.09,2.3,1.54);flowers();}
 else if(beat<52)camera(body+V{0,.03,0},3.75-.45*E(49,52),-.42+.14*E(49,52),.10,3.55,.68);
 else if(beat<54)camera(shoulder,1.11+.83*E(52,54),-.36,.28,2.45,.94);
 else if(beat<56)camera(body+V{0,.03,0},3.45+.65*E(54,56),-.34+.12*E(54,56),.11,3.75,.68);
 else if(trial){
  // Bristol 2019: 5 grounded 3D balls of identical size nestled in forest grass!
  V center={-7.65f,.24f,1.28f};
  if(beat<59){
   F f=E(56,59);
   camera(center+V{0,.18f,0},4.65f-1.35f*f,-.26f+.22f*f,.30f-.08f*f,5.25f,.48f);
  }else if(beat==59){
   F f=E(59,60);
   camera(center+V{0,.10f,0},3.30f-.35f*f,-.04f+.16f*f,.22f-.05f*f,4.55f,.55f);
  }else if(beat<65){
   // Intimate low tracking glide sweeping across all 5 grounded balls
   F g=E(60,65);
   camera({-8.28f+1.26f*g,.20f,1.28f},2.25f+.55f*E(62,65),-.18f+.38f*g,.16f+.06f*g,3.65f,.62f);
  }else{
   // Beat 65: Pull back cleanly as dichromatic vision shifts — orange & green balls vanish, blue stands out
   F p=E(65,66);
   camera(center+V{0,.12f,0},3.35f+.55f*p,.14f-.16f*p,.24f+.04f*p,4.65f,.45f);
  }
  const int ballCol[5]={0xd66a2a,0x6b8036,0x4e7eb5,0x7c542c,0xc4a450};
  for(int i=0;i<5;i++){
   F appear=s(58.85f+.16f*i,59.15f+.16f*i,U);
   if(appear<.01f)continue;
   F rad=.155f*appear;
   V bp=trialBalls[i];
   bp.y=floorY(bp.x,bp.z)+rad-.014f;
   oval(bp,{rad,rad,rad},ballCol[i],0,40);
  }
  forest();return;}
 else if(beat==66&&U>.5)profile(2.77,-.304);else if(beat<68)coat();
 else if(beat==68)face(.92,.28);
 else if(beat==69)camera({tx-.094f,.246,.149},1.29,-.86,.26,1.98);
 else if(beat<73)camera({-1.68,.438,.078},1.75-.25*E(70,72),-.22,.14,1.77,1.3);
 else if(beat==73)camera(shoulder,1.46,-.49,.28,2.38);
 else if(beat==74)sambar(1.64,.52);
 else if(beat==75)face(.91,.66);
 else if(beat==76&&U<76.58)camera(doe+V{.233,1.09,0},2.94,.38,.015,4);
 else if(beat<78)face(1.19-.33*E(76,78),.61);
 else if(beat==78)camera(body+V{0,.128,0},2.24,-.21,.089,3.44);
 else if(beat==79)camera({tx+.274f,ty+.226f,.127},1.82,.035,.041,2.41);
 else if(beat==83)camera({tx+.081f+.91f*E(83,84),ty+.68f-.62f*low,.19},1.34,-.054,.049,2.46,1.4);
 else if(beat<84)profile(3.15,-.144);
 // Beats 84-89: Stripes return — low side/three-quarter camera looking THROUGH dense vertical foreground grass!
 else if(beat==84)camera(body+V{0,-.04f,0},2.95,-.24+.14*E(84,85),.055,4.15,.95);
 else if(beat<87)camera(body+V{0,-.06f,0},2.65+.55*E(85,87),-.10+.36*E(85,87),.048,4.35,1.05);
 else if(beat==87)camera(body+V{0,-.05f,0},3.65,.26+.10*E(87,88),.052,4.65,.95);
 else if(beat<90)camera(shoulder+V{0,-.04f,0},1.65-.65*E(88,90),-.28+.34*E(88,90),.042,2.65,1.1);
 else if(beat<95){
 F detail=B(90.57,91)*(1-B(93.69,94));
 camera({tx+.298f+detail*(-.087f+.205f*E(91,94)),ty+.711f-low*.75f+bob-.086f*detail,.207},1.02-.263*detail,.008,.022,1.96,1.27);}
 else if(beat==95)profile(2.65,.18);
 else if(flashback){
 if(beat==96)camera({1.42,.81,0},6.7,-.96,.64,6.3,.5);
 if(beat==97&&U<97.47)camera({.0,.847,1.71},.87,.46+G(97,98)*.2+pi,.16,1.11);
 else if(beat==97)camera({0,.815,0},5.67,-1.52,.66,5.39,.51);
 if(beat>=98)camera({.237,.655,0},3.13,beat==100?pi:0,.083,1.55,.33);
 if(beat==101&&U<101.52)camera({tx+.298f,ty+.711f+bob,.207},2.82-1.8*B(101,101.52),.008,.022,1.96,1);
 if(beat==101&&U>=101.52||beat==102)camera({tx+.298f,ty+.711f+bob,.207},1.02+.76*E(102,103),.008,.022,1.96,1);if(!photo)traps();}
 else if(beat==103)findHer();
 else if(beat<106)camera({tx-.21f,0,0},7.57-2.11*E(104,106),-.18,.71+.82*E(104,106),9.2,.41);
 else if(beat==106)camera({tx,.24,0},3.22,-1.545,.155,2.25,.67);
 else if(beat==107)camera(head,1.28,-.19,.24,1.32,.68);
 else if(beat<110)camera({-6.41,.23,0},5.48,.084,1.21-.5*E(108,110),6.46);
 else if(beat<112)camera(doe+V{.339,.66,0},3.48-1.12*E(110,112),.49,.081,4.09);
 else if(beat==112)camera(dh+V{.075,.07,.033},1.58,.35,.141,1.52,1.28);
 else camera(head+V{0,.018,0},1.18-.20*E(113,114),.23,.24,1.34,.58);
 tiger();if(!flashback){deer(false);}forest();
}
#include "titles.inc"

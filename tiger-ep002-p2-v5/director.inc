#include "opening.inc"
void litter(V o,F w,int c){
 int leafCol=0x7c532b,veinCol=0x5c3c1e;
 for(int i=0;i<16;i++){
 auto surface=[&](int j,int k){
  F u=j/16.f;
  F env=sinf(pi*u)*(.82f+.18f*sinf(3.f*pi*u));
  F curl=w*(.008f+.055f*sq(2*u-1)+.038f*abs(k)*env);
  return o+V{w*(2*u-1),curl,w*.38f*k*env};
 };
 for(int j:{-1,1})quad(surface(i,0),surface(i,j),surface(i+1,j),surface(i+1,0),leafCol,LEAVES,.86f+.08f*j);
 tube(surface(i,0),surface(i+1,0),w*.006f,w*.003f,veinCol,0,5);}}
void macro(){
 study=true;
 F q=ease(34.8,37.9),load=ease(38,40.7),curl=ease(43.4,44.35);
 camera({0,.084,0},.495-.159*ease(29,34)+.22*q-.125*ease(41,44),-.22-.67*ease(40,46),-1.37+1.42*q,.72);
 F y=.106-.062*q-.011*load;
 oval({0,y+.059f,0},{.124,.075,.11},0xbe7434,SHELL,64);
 oval({0,y,0},{.071f+.009f*load,.043f-.011f*load,.068},0x4a3030,SHELL,52);
 for(int j=0;j<4;j++){
 F x=(j-1.5)*.052,z=.107-.024*abs(j-1.5);
 oval({x,y+.032f,z},{.035,.055,.055},0xd09355,SHELL,40);
 oval({x,y,z},{.025,.033f-.01f*load,.038},0x442828,SHELL,34);
 tendon({{x,y+.055f,z+.021f},{x,y+.063f,z+.059f-.024f*curl},{x,y+.014f+.05f*curl,z+.073f-.05f*curl}},{.011,.007,.0001},0xffe6bd,0);}
 if(q>.45)quad({-2,0,-2},{2,0,-2},{2,0,2},{-2,0,2},0x86613f);}
void macaque(V o,F r,F shift){
 F g=ease(359+shift,360+shift)+ease(365+shift,366+shift)-ease(368,371)-ease(373,376);
 F yaw=-.18f+.34f*g+.05f*sinf(t2*1.5f+shift);
 F headTurn=.28f*g+.05f*sinf(t2*1.9f+shift);
 if(!visible(o+V{0,.28f*r,0},.85f*r))return;
 macaqueModel.draw(0,7,[&](V p){
  F headM=s(.36f,.44f,p.y);
  V hp={0,.40f,.12f};
  p=mix(p,hp+rotate(p-hp,headTurn),headM);
  return o+rotate(p*r,yaw)+V{0,.005f*r*g,0};
 });}
void direct(){
 F a=t2;
 if(!a||recall&&a<448){original();return;}
 if(a>=28.9&&a<48.3){macro();return;}
 V body={tx+.446f,ty+.64f-low*.65f+bob+flight,0},nose=dh+rotate({.16f,-.04f,0},turn);
 V o=deerPos({.78f,1.38f,0},true);
 auto face=[&](F w,F az){camera(head,w,-1.57f+headYaw+az+.012f*sinf(.42f*T),.081f,1.9f,1.25f);};
 auto side=[&](F w,F az){camera(body,w,az+.014f*sinf(.38f*T),.14f,4.09f);};
 auto top=[&](F x,F w){camera({x,.35,0},w,.024,1.41,w*1.4,.22);beat=104;};
 auto graze=[&](F w){camera(dh,w,.39,.08,2.11);};
 auto witness=[&](F w){camera(o,w,-.65,.076,2.41);};
 bool monkeys=a>=351.6&&a<378||a>=387.4&&a<389.4;
 if(a<6)camera(hpt({-.139,.032,.084}),.67+.144*ease(0,6),-1.46+headYaw,.076,1.49,1.45);
 else if(a<8.6)camera(hpt({.069,.132,.134}),.46,-.54,.26,1.24);
 else if(a<11.5)side(3.16,-.45);
 else if(a<17.7)camera(body+V{.34,.16,0},3.9,-1.29+.53*ease(11.5,17.7),.28,5.2);
 else if(a<23.6||a>=54&&a<59.4||a>=64&&a<76.4)camera({-5.19f-.52f*ease(18,22),-.33f,-.149},1.32-.61*ease(18,22)+.52*ease(64,66),-2.82,.69,1.77,.81);
 else if(a<28.9||a>=48.3&&a<54)face(1.04+.68*ease(24,28),.26);
 else if(a<64)top(-5.57,3.89);
 else if(catdemo)camera(body,a<83?3.45:2.38,.05,a<83?.09:1.36,4.9);
 else if(a<99)side(3.59,-.47);
 else if(a<106.3)top(-9.31,7.73);
 else if(a<113.3)camera(nose,1.01-.64*ease(106,113),.42,.12,1.5);
 else if(a<119)camera({-8.58f+1.11f*ease(113,119),.94,0},1.11+1.21*ease(116,119),-.12,.08,2.7);
 else if(a<128.3)top(-9.52,7.68);
 else if(a<136.8)camera({-6.52,.791,0},6.67,-.43,.48,7.6);
 else if(a<150.3)camera({-8.96,.91,0},5.89,.31-.58*ease(137,150),.24,6.1);
 else if(a<156)top(-9.45,7.81);
 else if(a<162.6)graze(.84);
 else if(a<169.8)side(3.9,-.58);
 else if(a<174.4)camera(doe+V{.49,.784,0},2.95,.43,.13,4.5);
 else if(a<178.2)graze(.95);
 else if(a<182.4)side(2.93,-.13);
 else if(a<192)top(-9.15,8.44-2.07*ease(182,192));
 else if(a<195.6)face(1.17,.34);
 else if(a<204)camera(body+V{.45f-1.01f*ease(197,201),-.11,.115},1.54,.09,.09,2.1);
 else if(a<209.5)graze(1.31);
 else if(a<217.3)camera(doe+V{.12,.81,0},3.21,.23,.14,4.22);
 else if(a<223)side(3.05,-.56);
 else if(a<228)top(-9.26,6.33);
 else if(diagram){
 side(3.85,-.08);
 if(a>=240.7&&a<246.2)camera(body+V{.44,-.12,0},2.35,.15,.07,3.45);
 if(a>=252.7&&a<260)camera(body+V{-.22f,-.08f,0},2.45f,-.14f,.08f,3.45f);}
 else if(a<270.4)graze(1.36-.64*ease(264,270));
 else if(a<275.4)face(.966,.53);
 else if(a<279.5)graze(1.43);
 else if(a<285.1)side(4.06,-.34);
 else if(a<292)camera(doe+V{0,.831,0},4.74,-.39,.226,5.42);
 else if(a<297.35)camera(mix(doe,body,.5)+V{0,.28,0},11.95,.0,.39,13);
 else if(a<301.7)top((tx+doe.x)/2,14.8);
 else if(a<307.6)side(3.63,-.36);
 else if(a<314.8)face(.88+.37*ease(307,315),.16);
 else if(a<320.8)graze(1.34-.53*ease(315,320));
 else if(a<325.8)camera(nose,.54,.32,.01,1.34);
 else if(a<334.7)camera({-10.4f+10.64f*ease(325.8,334.7),.63,0},4.06,.08,.93,5.21);
 else if(a<344.1)witness(3.16-2.43*ease(334.7,341));
 else if(a<351.6)camera({.32,1.04,-2.7},9.7,-.64,.31,10);
 else if(monkeys)camera({1.52f+.38f*ease(365,371),2.56,-1.12},a<357?3.8:2.15+.51*cosf(a*.56),.18*sinf(a*.64),.01,3.04);
 else if(a<381.7)face(1.08,.27);
 else if(a<386.4)graze(1.69);
 else if(a<387.4)witness(1.31);
 else if(a<397.2)top(-4.46,16.22);
 else if(a<401.6)witness(1.54);
 else if(a<406.4)camera(deerPos({.26f,.30f,.10f},true),1.35f,-1.55f,.12f,2.45f);
 else if(a<410.1)witness(3.41);
 else if(a<414.3){camera({tx,.19,0},3.22,-1.563,.119,5.58,.67);beat=106;}
 else if(a<423.4)camera(body,4.8,-.01+2.55*ease(414.3,422),.67,5.24);
 else if(a<432.9)camera({-5.63,.36,0},5.38,2.39,.14,7.97);
 else if(a<435.7)face(1.06,.21);
 else if(a<459.5){F q=ease(448,453);camera(mix({.34,.76,0},o,q),5.51-4.05*q,-.67,.105,7.4-4.1*q,.42);}
 else if(a<464.6){original();return;}
 else if(a<469.5)witness(1.19);
 else if(a<476.5)side(4.33,-.31);
 else if(a<485)camera(body,4.4,.24+.14*ease(476,485),.36,6);
 else camera(body,4.1+7.16*ease(485,493),.19,.21+.46*ease(485,493),12);
 if(monkeys){
 tube({-.6,2.11,-1.19},{3.8,2.22,-1.19},.112,.062,0x563a22,BARK,22);
 macaque({1.44,2.17,-1.14},1.08f,0);macaque({2.05,2.18,-1.14},.74f,1.41f);
 for(int j=0;j<21;j++)frond({.64f+.124f*j,2.18f,-1.35f},3.1+.51*sin(j),.84,0x71852c);}
 tiger();
 if(!catdemo&&!diagram){
 deer(false);deer(true);
 if(a>=17.7&&a<76.4)litter({-5.739f,floorY(-5.739,-.302),-.302},.124,0xc07522);
 if(a>=169.8&&a<397.2){
 // Natural low leafy shrub near deer (floating stick removed)
 V shrub={-9.68f,.58f+.022f*cosf(8*tick)*chew,-.34f};
 frond(shrub,-1.21,.34f,0x779929);
}
 if(a>=113.3&&a<169.8)for(int i=0;i<96;i++){
 F u=fmodf(.4f*a+4*hsh(i,17),4);
 V p={-9.29f+u,.81f+.28f*hsh(i,55)+.052f*sinf(u*4+i),hsh(i,23)-.5f};
 tube(p,p+V{.023,.01,0},.005,.0001,0xffe8b1,LIGHT,5);}
 if(a>=142&&a<150.3)trunk(-8.92,-.14,.28,7,.01);
 if(a>=287&&a<292)for(int j:{-1,1})trunk(-20.13,j*2.46-.31,.29,6,.1);}
 if(!catdemo)forest();
 if(a>=469.5)for(int j=0;j<45;j++){F x=-35+18*hsh(j,8);tube({x,0,-2.2f-3*hsh(j,6)},{x+.34f,9,-2.2f-3*hsh(j,6)},.09+.2*hsh(j,2),.12,0x694632,BARK,12);}
}
#include "titles.inc"

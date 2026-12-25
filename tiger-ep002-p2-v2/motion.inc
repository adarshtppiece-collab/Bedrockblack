F t2,run,flight,phase,turn,retreat,stamp,chew,catwalk,dash,claw,veer;
bool recall,diagram,catdemo;
F ease(F a,F b){return s(a,b,t2);}
void act(){
 F a=t2;
 recall=a>=435.7&&a<469.5;
 diagram=a>=228&&a<263.7;
 catdemo=a>=76.4&&a<94;
 T=recall?min(10.f,a-435.7f):456.766667f;
 beat=clamp(int(upper_bound(begin(at),end(at),T)-at)-1,0,113);
 U=beat+sat((T-at[beat])/(at[beat+1]-at[beat]));
 state();
 run=flight=phase=turn=retreat=stamp=chew=catwalk=dash=claw=veer=0;
 if(recall||a==0)return;
 beat=113;U=114;
 F b=a>=314.8&&a<325.8?277.11f+(a-320.3f)*.17f:a>=325.8&&a<397.2?276:a>=397.2&&a<435.7?max(0.f,(a-423.4f)*10+69):a;
 T=tick=456.76667f+b;
 F approach=s(64,67.2,b)*.26f+s(70,75,b)*.82f+s(94,96,b)*.53f+s(96.2,99,b)*.86f;
 F hunt=s(280.2,299.65,b);
 walk=5.09f+approach+17.95f*hunt+1.33f*s(301.6,307,b)+5.1f*s(469.5,493,b);
 if(diagram){walk=9.5f+7.5f*ease(230.9,263.7);run=ease(231,233);phase=(a-231.f)*.26f;claw=ease(254.9,255.8);}
 else{run=s(280.2,281.6,b)*(1-s(298.9,301.6,b));phase=(walk-7.56f)/2.45f+.19f;}
 if(catdemo)walk=10.f+.54f*(a-76.4f);
 tx=-walk;ty=floorY(tx,0);
 // Anatomically natural feline crouch (capped cleanly — never squashed like a dog)
 low=.105f-.055f*s(63.8,66,b)+.068f*s(178.2,181.8,b)-.10f*s(280.2,282,b);
 if(diagram)low=.095f-.085f*run;
 if(catdemo)low=.01f;
 flight=run*.195f*sq(max(0.f,sinf(6.283185f*phase)));
 bob=.012f*sinf(walk*15.f)+.006f*cosf(tick*2.2f);
 headYaw=.44f-.34f*s(16,23,b)+.21f*s(113,119,b)-.21f*s(166,172,b)+.49f*s(302,308,b)-.42f*s(469,476,b);
 if(diagram||catdemo)headYaw=.04f;
 flick=s(6.85,7.8,b)*(1-s(14,17,b))+.66f*earpulse(456.76667f+277.1f);
 blink=earpulse(456.76667f+9.3f)+earpulse(456.76667f+109.f)+earpulse(456.76667f+305.f);
 head=V{tx-.123f,ty+.827f-low*.75f+bob+flight,0}+rotate({-.219f,.019f,0},headYaw);
 alert=.55f*s(170,173,b)+.45f*s(278.25,279.16,b);
 look=1.f-.88f*s(100,107,b)+.84f*s(277.15,278,b);
 catwalk=s(169.81,172.74,b)*.96f;
 retreat=16.8f*s(279,300,b)+7.f*s(298,306,b);
 dash=s(279.15,280.22,b);turn=-pi*s(279.02,282,b)+.51f*s(288.55,290,b)-1.08f*s(297.4,299,b);
 veer=-2.24f*s(288,295,b)+6.f*s(297,305,b);
 doe={-11.7f+catwalk-retreat,0,-.15f+veer};
 dh=doe+rotate({.84f-.10f*alert,.52f+.86f*alert+.055f*sinf(1.7f*T),0},turn);
 stamp=ease(402.49,403.56)*(1-ease(404.54,405.06));
 chew=s(172.85,173.4,b)*(1-s(278,278.6,b));
}

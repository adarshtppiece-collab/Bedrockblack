struct Animal{
 vector<unsigned char> alpha; int n,m,count,w,h;
 vector<array<F,2>> st; vector<int> ix;vector<unsigned char> map;vector<V> poses;
 Animal(string file){
 ifstream in(file,ios::binary);in.exceptions(ios::badbit|ios::failbit);
 for(int *p:{&n,&m,&count,&w,&h})in.read((char*)p,4);
 auto load=[&](auto &v,int size){v.resize(size);in.read((char*)v.data(),size*sizeof(v[0]));};
 load(st,n);load(ix,m);load(map,w*h*3);load(poses,count*n);if(file=="blade.bin"||file=="tree.bin")load(alpha,w*h);
 if(count>=12){
  int blend=4;
  for(int f=count-blend;f<count;f++){
   F k=s(F(count-blend-1),F(count),F(f));
   for(int i=0;i<n;i++)poses[f*n+i]=mix(poses[f*n+i],poses[i],k);
  }
 }}
 V sample(V q){
 float x=clamp(q.x*w-.5f,0.f,w-1.001f),y=clamp(q.y*h-.5f,0.f,h-1.001f);
 int k=3*(int(x)+int(y)*w);auto c=[&](int i){return V{F(map[i]),F(map[i+1]),F(map[i+2])};};
 return mix(mix(c(k),c(k+3),x-int(x)),mix(c(k+3*w),c(k+3*w+3),x-int(x)),y-int(y));}
 template<class Fn>void draw(F t,int who,Fn fn){
 cutout=alpha.empty()?nullptr:alpha.data();id=who;
 F tf=fmodf(t,F(count));if(tf<0)tf+=count;
 int a=int(tf)%count,b=(a+1)%count,p0=(a+count-1)%count,p3=(b+1)%count;
 F u=tf-floorf(tf);
 vector<V> v(n),normal(n);vector<Q> vert(n);
 if(count>3){
  for(int i=0;i<n;i++)v[i]=fn(cat(poses[p0*n+i],poses[a*n+i],poses[b*n+i],poses[p3*n+i],u));
 }else{
  for(int i=0;i<n;i++)v[i]=fn(mix(poses[a*n+i],poses[b*n+i],u));
 }
 for(int i=0;i<m;i+=3){
 int l=ix[i],j=ix[i+1],k=ix[i+2];V N=(v[j]-v[l]).cross(v[k]-v[l]);
 for(int z:{l,j,k})normal[z]=normal[z]+N;}
 for(int i=0;i<n;i++){
 V N=normal[i].unit();F light=.70+.42*max(0.f,N.dot(sun))+.16*N.y+.17*powf(1-abs(N.dot((eye-v[i]).unit())),3);
 vert[i]=px({v[i],{st[i][0],st[i][1],0}},light);}
 for(int i=0;i<m;i+=3)tri(vert[ix[i]],vert[ix[i+1]],vert[ix[i+2]],{1,1,1},17);
 id=0;cutout=nullptr;}
} catModel("tiger.bin"),stag("animated_deer.bin"),wood("wood.bin"),blade("blade.bin"),tree("tree.bin");

V catPos(V p){
 // Sleeker smaller domestic cat silhouette during snow track demo
 if(catdemo)p=p*.72f;
 // Ear flick / turn backward
 F ear=s(.87f,.98f,p.y)*s(-.06f,-.18f,p.x);
 p.z+=ear*flick*(p.z>0?.052f:-.052f);p.y-=.038f*ear*flick;
 // Living head & neck sway
 F front=s(.29f,-.13f,p.x)*s(.29f,.55f,p.y);
 V pivot={-.058f,.79f,0};
 F liveYaw=headYaw+(photo?0.f:.016f*sinf(1.15f*tick)+.008f*sinf(2.35f*tick));
 p=mix(p,pivot+rotate(p-pivot,liveYaw),front);
 // Subtle ribcage breathing
 F chest=s(-.05f,.22f,p.x)*(1-s(.68f,1.02f,p.x))*s(.26f,.72f,p.y);
 F breath=photo?0.f:sinf(2.2f*tick);
 p.z+=chest*(p.z>=0?1.f:-1.f)*(.0075f*breath);
 // Dynamic sprint/bound spine flexion & leg reach when run > 0
 if(run>.005f){
  F ph=6.283185f*phase;
  F flex=sinf(ph);
  F stretch=cosf(ph);
  F midSpine=s(-.1f,.45f,p.x)*(1-s(.55f,1.1f,p.x))*s(.25f,.85f,p.y);
  p.y+=run*(.095f*flex*midSpine + flight);
  // Longitudinal stretch & gather along body
  p.x+=run*(.11f*stretch*(p.x-.45f));
  // Front & hind leg stride extension
  F lowLeg=1-s(.08f,.48f,p.y);
  F isFront=1-s(.25f,.62f,p.x);
  F isHind=s(.55f,.90f,p.x);
  p.x+=run*lowLeg*(isFront*(-.22f*stretch) + isHind*(.22f*stretch));
  p.y+=run*lowLeg*(isFront*.12f*max(0.f,sinf(ph+.4f)) + isHind*.12f*max(0.f,-sinf(ph-.4f)));
 }
 // Anatomically clean feline stalk crouch (never squashes into a dog)
 F torsoH=s(.20f,.78f,p.y);
 p.y+=torsoH*(-low*.78f+bob+.009f*breath*s(1.25f,.40f,p.x));
 p.x-=low*.22f*s(.35f,-.25f,p.x)*s(.32f,.72f,p.y);
 // Living tail balance sway
 p.z+=(.11f+.05f*run)*s(1.15f,1.75f,p.x)*sinf((1.55f+2.5f*run)*tick+2.8f*p.x);
 p.x+=tx;p.y+=floorY(p.x,0);return p;}

void tiger(){
 if(!visible({tx+.45f,ty+.48f+flight,0},1.85f))return;
 F cycleFrame=run>.05f?(4.f+phase*48.f):(4.f+walk*48.f/1.68f);
 catModel.draw(cycleFrame,1,catPos);
 // Update paw positions for contact shadows & claw close-up
 paws[0]=catPos({-.02f,.04f,-.13f});
 paws[1]=catPos({-.02f,.04f,.11f});
 paws[2]=catPos({.95f,.04f,-.13f});
 paws[3]=catPos({.95f,.04f,.11f});
 // Extending ivory claws during slow-motion stride study (254.9–260s)
 if(claw>.01f){
  id=1;
  for(int side:{0,1}){
   V fp=paws[side];
   for(int k=-1;k<=1;k++){
    V base=fp+V{-.06f,.03f,k*.028f};
    tendon({base,base+V{-.055f-.035f*claw,-.003f,0},base+V{-.075f-.045f*claw,-.036f,0}},{.009f,.0055f,.0005f},0xffe7b6,0,10,7);
   }
  }
  id=0;
 }
}

V deerPos(V p,bool second){
 V base=second?observer:doe;
 F by=floorY(base.x,base.z);
 F az=second?-2.15f:turn;
 F raise=second?.90f:alert;
 // Natural grazing-to-alert neck/head articulation
 V c{.34f,.84f,0};
 F neck=s(.20f,.62f,p.x+.62f*(p.y-.82f));
 V hinge{.696f,1.385f,0};
 V local=p-hinge;
 F tilt=.83f*(1-raise)*s(1.42f,1.78f,p.y+.57f*p.x);
 p=hinge+V{local.x*cosf(tilt)-local.y*sinf(tilt),local.y*cosf(tilt)+local.x*sinf(tilt),local.z};
 // Subtle chewing motion on muzzle when browsing leaves (and during Replay!)
 if(!second&&chew>.01f){
  F jaw=s(.76f,.96f,p.x)*(1-s(1.18f,1.36f,p.y));
  p.y-=.018f*chew*jaw*(.5f+.5f*sinf(8.f*tick));
 }
 // Subtle alarm bark head-nod & jaw open on observer deer (340.8–341.5s)
 if(second){
  F bark=s(340.82f,341.13f,t2)*(1-s(341.13f,341.55f,t2));
  F jaw=s(.76f,.96f,p.x)*(1-s(1.18f,1.36f,p.y));
  p.y-=.032f*bark*jaw;
  p.y+=.035f*bark*s(.65f,.95f,p.x);
 }
 F angle=(-1.53f+.045f*sinf(2.f*T)+.016f*sinf(6.f*T))*(1-raise)-.045f*raise;
 V q=p-c;
 V b{q.x*cosf(angle)-q.y*sinf(angle),q.y*cosf(angle)+q.x*sinf(angle),q.z};
 p=mix(p,c+rotate(b,.055f*sinf(.84f*T)-(second?.04f:.16f*look)),neck);
 // Second deer front-right hoof stamp (402.5–405.1s)
 if(second&&stamp>.005f){
  F legMask=s(.02f,.22f,p.x)*(1-s(.68f,.92f,p.y))*s(-.02f,.08f,p.z);
  F lower=1-s(.10f,.58f,p.y);
  p.y+=.26f*stamp*legMask*lower;
  p.x+=.13f*stamp*legMask*lower;
 }
 // Main deer walking/bounding flight animation when retreating (170s walk & 279–306s chase!)
 F leap=0;
 if(!second){
  F cycle=6.283185f*(catwalk/.82f+retreat/2.25f);
  F moveG=max(dash,s(169.8f,170.3f,t2)*(1-ease(172.32f,172.74f)));
  if(moveG>.005f){
   F lowLeg=1-s(.12f,.72f,p.y);
   F isFront=s(-.15f,.18f,p.x);
   F isHind=1-s(-.35f,-.05f,p.x);
   F swF=sinf(cycle+(p.z>0?.35f:-.35f));
   F swH=sinf(cycle+pi+(p.z>0?.35f:-.35f));
   p.x+=moveG*lowLeg*(isFront*(.24f+.16f*dash)*swF + isHind*(.24f+.16f*dash)*swH);
   p.y+=moveG*lowLeg*(isFront*.16f*max(0.f,cosf(cycle)) + isHind*.16f*max(0.f,-cosf(cycle)));
  }
  leap=dash*.24f*max(0.f,sinf(cycle));
  // Subtle pitch during bound
  if(dash>.01f){
   F pitch=.12f*dash*cosf(cycle);
   p=V{p.x*cosf(pitch)-p.y*sinf(pitch),p.y*cosf(pitch)+p.x*sinf(pitch),p.z};
  }
 }
 return base+rotate(p,az)+V{0,by+leap,0};
}

V grazing(V p){return deerPos(p,false);}

void deer(bool second){
 V base=second?observer:doe;
 if(visible(base+V{0,.9f,0},1.85f))stag.draw(0,second?3:2,[&](V p){return deerPos(p,second);});
}

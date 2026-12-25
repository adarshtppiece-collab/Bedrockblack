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
} catModel("tiger.bin"),catRun("tiger_run.bin"),stag("animated_deer.bin"),wood("wood.bin"),blade("blade.bin"),tree("tree.bin"),macaqueModel("macaque.bin");

V catPos(V p){
 // Sleeker smaller domestic cat silhouette during snow track demo
 if(catdemo)p=p*.72f;
 // Ear flick / turn backward
 F ear=s(.87f,.98f,p.y)*s(-.06f,-.18f,p.x);
 p.z+=ear*flick*(p.z>0?.052f:-.052f);p.y-=.038f*ear*flick;
 // Living head & neck sway (only when walking/stalking; run animation carries its own neck motion)
 if(run<.05f){
  F front=s(.29f,-.13f,p.x)*s(.29f,.55f,p.y);
  V pivot={-.058f,.79f,0};
  F liveYaw=headYaw+(photo?0.f:.016f*sinf(1.15f*tick)+.008f*sinf(2.35f*tick));
  p=mix(p,pivot+rotate(p-pivot,liveYaw),front);
  // Subtle ribcage breathing
  F chest=s(-.05f,.22f,p.x)*(1-s(.68f,1.02f,p.x))*s(.26f,.72f,p.y);
  F breath=photo?0.f:sinf(2.2f*tick);
  p.z+=chest*(p.z>=0?1.f:-1.f)*(.0065f*breath);
  // Anatomically clean feline stalk crouch
  F torsoH=s(.20f,.78f,p.y);
  p.y+=torsoH*(-low*.75f+bob+.008f*breath*s(1.25f,.40f,p.x));
  p.x-=low*.18f*s(.35f,-.25f,p.x)*s(.32f,.72f,p.y);
  // Subtle tail balance sway
  p.z+=.09f*s(1.15f,1.75f,p.x)*sinf(1.55f*tick+2.8f*p.x);
 }else{
  // Rigid vertical airborne arc on top of real rigged run cycle (zero vertex stretching)
  p.y+=flight;
 }
 // Rigid-body terrain slope alignment (prevents vertical shearing on depression slopes)
 F yFront=floorY(tx-.10f,0),yBack=floorY(tx+1.05f,0);
 F slope=clamp(atan2f(yBack-yFront,1.15f),-.24f,.24f);
 V piv={.45f,0.f,0.f};
 V q=p-piv;
 p=piv+V{q.x*cosf(slope)-q.y*sinf(slope),q.y*cosf(slope)+q.x*sinf(slope),q.z};
 p.x+=tx;
 p.y+=.5f*(yFront+yBack);
 return p;}

void tiger(){
 if(!visible({tx+.45f,ty+.48f+flight,0},1.95f))return;
 if(run>.05f){
  catRun.draw(phase*24.f,1,catPos);
 }else{
  catModel.draw(4.f+walk*48.f/1.68f,1,catPos);
 }
 // Update paw positions for ground contact shadows
 paws[0]=catPos({-.02f,.04f,-.13f});
 paws[1]=catPos({-.02f,.04f,.11f});
 paws[2]=catPos({.95f,.04f,-.13f});
 paws[3]=catPos({.95f,.04f,.11f});
}

V rotZ(V p,V piv,F a){
 V q=p-piv;
 return piv+V{q.x*cosf(a)-q.y*sinf(a),q.y*cosf(a)+q.x*sinf(a),q.z};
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
 // Subtle chewing motion on muzzle when browsing leaves (and during Replay)
 if(!second&&chew>.01f){
  F jaw=s(.76f,.96f,p.x)*(1-s(1.18f,1.36f,p.y));
  p.y-=.016f*chew*jaw*(.5f+.5f*sinf(8.f*tick));
 }
 // Subtle alarm bark head-nod & jaw open on observer deer (340.8-341.5s)
 if(second){
  F bark=s(340.82f,341.13f,t2)*(1-s(341.13f,341.55f,t2));
  F jaw=s(.76f,.96f,p.x)*(1-s(1.18f,1.36f,p.y));
  p.y-=.028f*bark*jaw;
  p.y+=.030f*bark*s(.65f,.95f,p.x);
 }
 F angle=(-1.53f+.045f*sinf(2.f*T)+.016f*sinf(6.f*T))*(1-raise)-.045f*raise;
 V q=p-c;
 V b{q.x*cosf(angle)-q.y*sinf(angle),q.y*cosf(angle)+q.x*sinf(angle),q.z};
 p=mix(p,c+rotate(b,.055f*sinf(.84f*T)-(second?.04f:.16f*look)),neck);
 // Second deer articulated front-right leg lift & hoof stamp (shoulder + knee bend, 402.5-405.1s)
 if(second&&stamp>.005f){
  F legMask=s(.02f,.18f,p.x)*(1-s(.76f,.92f,p.y))*s(0.f,.06f,p.z);
  if(legMask>.001f){
   V sh={.24f,.90f,0.f};
   F shAng=.76f*stamp;
   V q1=rotZ(p,sh,shAng);
   F kneeMask=1-s(.38f,.50f,p.y);
   if(kneeMask>.001f){
    V kn=rotZ({.24f,.46f,0.f},sh,shAng);
    q1=mix(q1,rotZ(q1,kn,-.92f*stamp),kneeMask);
   }
   p=mix(p,q1,legMask);
  }
 }
 // Main deer articulated 2-segment leg swing (shoulder/hip + knee tuck) for walking & bounding
 F leap=0;
 if(!second){
  F cycle=6.283185f*(catwalk/.82f+retreat/2.25f);
  F moveG=max(dash,s(169.8f,170.3f,t2)*(1-ease(172.32f,172.74f)));
  if(moveG>.005f){
   F amp=(.30f+.26f*dash)*moveG;
   F fMask=s(.02f,.20f,p.x)*(1-s(.74f,.92f,p.y));
   F hMask=(1-s(-.32f,-.12f,p.x))*(1-s(.74f,.92f,p.y));
   F kneeMask=1-s(.38f,.50f,p.y);
   if(fMask>.001f){
    V sh={.24f,.90f,0.f};
    F phF=cycle+(p.z>0?.45f:-.45f);
    F angF=amp*sinf(phF);
    V q1=rotZ(p,sh,angF);
    F tuck=max(0.f,cosf(phF))*(.42f+.38f*dash)*moveG;
    if(kneeMask>.001f&&tuck>.001f){
     V kn=rotZ({.24f,.46f,0.f},sh,angF);
     q1=mix(q1,rotZ(q1,kn,-tuck),kneeMask);
    }
    p=mix(p,q1,fMask);
   }
   if(hMask>.001f){
    V hp={-.44f,.90f,0.f};
    F phH=cycle+pi+(p.z>0?.45f:-.45f);
    F angH=amp*sinf(phH);
    V q1=rotZ(p,hp,angH);
    F tuck=max(0.f,-cosf(phH))*(.36f+.32f*dash)*moveG;
    if(kneeMask>.001f&&tuck>.001f){
     V kn=rotZ({-.44f,.46f,0.f},hp,angH);
     q1=mix(q1,rotZ(q1,kn,tuck),kneeMask);
    }
    p=mix(p,q1,hMask);
   }
  }
  leap=dash*.18f*max(0.f,sinf(cycle));
  if(dash>.01f){
   F pitch=.09f*dash*cosf(cycle);
   p=rotZ(p,{0.f,.85f,0.f},pitch);
  }
 }
 return base+rotate(p,az)+V{0,by+leap,0};
}

V grazing(V p){return deerPos(p,false);}

void deer(bool second){
 V base=second?observer:doe;
 if(visible(base+V{0,.9f,0},1.85f))stag.draw(0,second?3:2,[&](V p){return deerPos(p,second);});
}

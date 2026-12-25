struct Animal{
 vector<unsigned char> alpha; int n,m,count,w,h;
 vector<array<F,2>> st; vector<int> ix;vector<unsigned char> map;vector<V> poses;
 Animal(string file){
 ifstream in(file,ios::binary);in.exceptions(ios::badbit|ios::failbit);
 for(int *p:{&n,&m,&count,&w,&h})in.read((char*)p,4);
 auto load=[&](auto &v,int size){v.resize(size);in.read((char*)v.data(),size*sizeof(v[0]));};
 load(st,n);load(ix,m);load(map,w*h*3);load(poses,count*n);if(file=="blade.bin"||file=="tree.bin")load(alpha,w*h);
 // Smooth the wrap-around seam on multi-frame loops (fixes pose 47->0 pop on tiger.bin)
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
 // Ear flick
 F ear=s(.87,.98,p.y)*s(-.06,-.18,p.x);
 p.z+=ear*flick*(p.z>0?.047:-.047);p.y-=.037*ear*flick;
 // Subtle living head/neck motion so standing poses never feel like a pasted cutout
 F front=s(.29,-.13,p.x)*s(.29,.55,p.y);
 V pivot={-.058,.79,0};
 F liveYaw=headYaw+(photo?0.f:.018f*sinf(1.15f*tick)+.009f*sinf(2.4f*tick));
 p=mix(p,pivot+rotate(p-pivot,liveYaw),front);
 // Subtle ribcage breathing expansion & gentle spine rise
 F chest=s(-.05f,.22f,p.x)*(1-s(.68f,1.02f,p.x))*s(.26f,.72f,p.y);
 F breath=photo?0.f:sinf(2.25f*tick);
 p.z+=chest*(p.z>=0?1.f:-1.f)*(.0075f*breath);
 // Anatomically clean feline stalk crouch (never squashes legs/torso into a dog shape)
 F torsoH=s(.20f,.78f,p.y);
 p.y+=torsoH*(-low*.78f+bob+.010f*breath*s(1.25f,.40f,p.x));
 p.x-=low*.22f*s(.35f,-.25f,p.x)*s(.32f,.72f,p.y);
 // Living tail sway
 p.z+=.12f*s(1.15f,1.75f,p.x)*sinf(1.55f*tick+2.8f*p.x);
 p.x+=tx;p.y+=floorY(p.x,0);return p;}
void tiger(){
 if(!visible({tx+.45f,ty+.48f,0},1.72))return;
 catModel.draw(4+walk*48/1.68f,1,catPos);}

V grazing(V p){
 V c{.34,.84,0};
 F neck=s(.2,.62,p.x+.62*(p.y-.82));
 V hinge{.696,1.385,0}; V local=p-hinge; F tilt=.83*(1-alert)*s(1.42,1.78,p.y+.57*p.x);
 p=hinge+V{local.x*cosf(tilt)-local.y*sinf(tilt),local.y*cosf(tilt)+local.x*sinf(tilt),local.z};
 F angle=(-1.53+.048*sinf(2*T)+.018*sinf(6*T))*(1-alert)-.055*alert;
 V q=p-c;
 V b{q.x*cosf(angle)-q.y*sinf(angle),q.y*cosf(angle)+q.x*sinf(angle),q.z};
 p=mix(p,c+rotate(b,.065*sinf(.84*T)-.16*look),neck);
 return doe+p+V{0,floorY(doe.x,doe.z),0};}
void deer(bool second){
 if(!second&&visible(doe+V{0,.9,0},1.65))stag.draw(0,2,grazing);}

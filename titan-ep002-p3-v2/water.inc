void lens(V a,V b,F field=1.17f){
 eye=a;aim=b;D=(aim-eye).unit();X=D.cross(crossY).unit();Y=X.cross(D);dist=len(aim-eye);span=dist*field;foc=W/field;
}
void submerged(F meters,F light){
 underwaterAmt=1; underwaterDepthM=meters; floodlightAmt=light;
 hazeDensity=.18f;hazeHeightScale=0;hazeCol=mix(V{66,36,17},V{9,10,13},s(0,145,meters));activeTerrainMode=5;
}
struct DustPixel{int k;V color;F opacity;};
vector<DustPixel> dust;
void mote(V center,F radius,F opacity,bool gas=false){
 V q=project(center);if(q.z<.09f)return;
 F r=radius*foc/q.z;opacity*=s(.09f,.4f,q.z)*min(1.f,r*1.6f);r=max(.86f,r);
 if(radius<=0||opacity<.005f||r>W)return;
 for(int j=max(0,int(q.y-r));j<=min(H-1,int(q.y+r));j++)for(int i=max(0,int(q.x-r));i<=min(W-1,int(q.x+r));i++){
 int k=j*W+i;if(q.z>=depth[k])continue;
 F x=(i+.5f-q.x)/r,y=(j+.5f-q.y)/r,u=x*x+y*y;if(u>=1)continue;
 F gl=expf(-38*(sq(x+.35f)+sq(y+.54f)));
 V c=gas?V{252,190,108}*(.18f+.8f*u*u+1.8f*gl):V{205,144,77}*(.6f-.32f*y+.16f*x);
 dust.push_back({k,c,opacity*min(1.f,(1-u)*r*1.6f)*(gas?.12f+.72f*u*u+gl:1.f)});
 }}
void drift(F z0,F z1,F t,F rate,F scale){
 for(int i=0;i<4800;i++){
 F x=(hsh(i,56)-.5f)*12,z=mix(z0,z1,hsh(i,712));
 F y=1.f-6.f*fmodf(hsh(i,32)+t*rate*(.55f+hsh(i,272)),1.f);
 mote({x+.045f*sinf(i+t*.6f),y,z},scale*(.15f+sq(hsh(i,448))),.63f*expf(-fabsf(z-eye.z)*.18f));
 }}
void floorSet(F base,F offset=0){
 seabedDepthBase=base;
 drawPbrTerrain(-12,12,offset-4,offset+36,116,168,5);
 for(int i=0;i<56;i++){
 F z=offset+30*hsh(i,361),x=(i%2?1:-1)*(.85f+4.f*hsh(i,37)),r=.07f+.67f*sq(hsh(i,233)),a=i*2.39f;
 V c={x,seabedHeight(x,z)-.12f*r,z};if((c-eye).dot(D)<-r||len(c-eye)>13)continue;
 rockFaceMesh->draw(42,[&](V p){return rotY(V{p.x,p.y*1.21f,p.z},a)*r+c;},.24f,.64f,.13f,.18f,{188,175,150});
 }}
void ping(F y,F rad,F intensity,F z=4){
 for(int i=0;i<94;i++){
 F a=2*pi*i/94,b=2*pi*(i+1)/94;
 V p={rad*cosf(a),y,z+rad*sinf(a)},q={rad*cosf(b),y,z+rad*sinf(b)};
 triAlpha(px(pos(p),1),px(pos(q),1),px(pos(p+V{0,.026f,0}),1),{140,216,245},intensity);
 triAlpha(px(pos(q),1),px(pos(q+V{0,.026f,0}),1),px(pos(p+V{0,.026f,0}),1),{140,216,245},intensity);
 }}

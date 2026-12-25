// Restrained documentary labels only where viewers need scientific or temporal context.
extern "C" void cairo_rectangle(C,double,double,double,double);
extern "C" void cairo_paint(C);
void overlay(){
 C sf=cairo_image_surface_create_for_data((unsigned char*)out.data(),1,W,H,W*4),g=cairo_create(sf);
 cairo_scale(g,W/960.,W/960.);
 auto ink=[&](int c,F a){V v=rgb(c);cairo_set_source_rgba(g,v.x/255.,v.y/255.,v.z/255.,sat(a));};
 auto dot=[&](F x,F y,F r,int c,F a){ink(c,a);cairo_arc(g,x,y,r,0,2*pi);cairo_fill(g);};
 auto label=[&](const char* msg,F x=54,F y=491,F size=24,F a=1,int c=0xfff5de){
 cairo_select_font_face(g,"DejaVu Sans",0,0);cairo_set_font_size(g,size);
 for(int i=3;i>=0;i--){ink(i?0x080e0b:c,i?a*.53:a);cairo_move_to(g,x+(i?.6:0),y+i);cairo_show_text(g,msg);}};
 auto shade=[&](F a){
 for(int j=0;j<135;j++){ink(0x071414,a*s(0,135,j));cairo_rectangle(g,0,405+j,960,1.05);cairo_fill(g);}};
 if(study){
 F q=B(40.62,41.23)*(1-B(42.81,43.2));
 int col[]={0x88ccff,0x62efba,0xff966d};
 if(q>0){
 shade(.85*q);
 F cursor=G(41,43);
 for(int i=0;i<3;i++){
 F mu[]={.19,.487,.615},sd[]={.095,.152,.161};
 auto response=[&](F x){return expf(-.5*sq((x-mu[i])/sd[i]));};
 ink(col[i],.97*q);cairo_set_line_width(g,3);
 for(int j=0;j<=300;j++){
 F x=j/300.f,y=478-101*response(x);
 if(!j)cairo_move_to(g,189,y);else cairo_line_to(g,189+582*x,y);}
 cairo_stroke(g);
 dot(189+582*cursor,478-101*response(cursor),5,col[i],q);}
 label("Shorter",96,510,19,q);label("Wavelength",423,510,19,q);label("Longer",790,510,19,q);}
 else if(beat<39)label("Retina    /    illustration",54,492,22,.89);
 else if(beat<43)label("Cone cells",54,491,25);
 else if(beat==44)label("Two cone classes",54,491,25,B(44,44.25));
 }
 if(vision>.01&&!trial){shade(.58*vision);label("Dichromatic vision    /    approximation",54,491,21,vision);}
 if(trial){
 shade(.64);label("Bristol, 2019    /    reconstruction",53,491,21);
 if(beat>=65)label("Two cone classes",695,491,21,vision);}
 if(beat==91||beat==92||beat==93||U>=101.53&&U<102.35){
 F t=U-floorf(U);
 auto spot=[&](int i,F a){
 F px[]={.225,.321,.449},py[]={.553,.680,.509};
 V p=project({tx+px[i],ty+py[i]-low*(1-.41f*s(0,1,px[i]))+bob,.191});
 F x=p.x*960/W,y=p.y*960/W;
 ink(0xffedb1,.85*a);cairo_set_line_width(g,1.7);cairo_arc(g,x,y,i==0?33:27,-1.511,4.24);cairo_stroke(g);};
 if(beat<94)spot(beat-91,s(.01,.18,t)*(1-s(.72,.988,t)));
 else for(int i=0;i<3;i++)spot(i,B(101.53,101.62)*(1-B(102.12,102.35)));}
 if(beat==96){shade(.61);label("Several weeks earlier",54,491,25,B(96,96.15)*(1-B(96.79,97)));}
 if(beat==98){F q=T-at[98]-1.43;if(q>0&&q<.19){ink(0xfff4db,.78*expf(-q*21));cairo_paint(g);}}
 if(photo){shade(.55);label(beat==100?"Camera B    /    opposite flank":"Camera A    /    reconstruction",54,491,21);}
 cairo_destroy(g);cairo_surface_destroy(sf);
}

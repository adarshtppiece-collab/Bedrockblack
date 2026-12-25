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
 F a=t2;
 if(a>=123.9&&a<167.4){
 F fa=s(123.9f,124.7f,a)*(1-s(166.5f,167.4f,a));
 shade(.58f*fa);label("Scent transport   /   illustration",49,494,21,fa);
 for(int i=0;i<750;i++){
 bool reverse=a>=156&&a<167.4;
 F d=fmodf((a-123.9f)*.97f+10*hsh(i,98),10),u=d;
 if(a>137)u=floorf(d)+.29*(d-floorf(d))+.36*sin(d*1.77);
 V p={reverse?-7.7f-u:-11.01f+u,.68f+.75f*hsh(i,14)+.18f*sinf(d*3+i),hsh(i,19)-.52f};
 if(a>137)p.z+=.52f*sinf(u*3+i);
 V q=project(p);if(q.z>.2)dot(q.x*960/W,q.y*960/W,1.7,reverse?0xffae57:0xabf7ff,.61*fa);}
 }
 if(diagram){
 F fa=s(228.f,228.8f,a)*(1-s(262.8f,263.7f,a));
 shade(.52f*fa);label("Stride study   /   slow motion",54,491,22,fa);
 }
 if(a>=314.8&&a<325.8){
 F fa=s(314.8f,315.4f,a)*(1-s(325.f,325.8f,a));
 shade(.48f*fa);label("Replay",52,492,22,fa);
 }
 if(a>=357.4&&a<365){
 F fa=s(357.4f,358.1f,a)*(1-s(364.2f,365.f,a));
 shade(.52f*fa);label("Southern India   /   reconstruction",52,492,21,fa);
 }
 if(a>490){ink(0,ease(490,493));cairo_paint(g);}
 cairo_destroy(g);cairo_surface_destroy(sf);}

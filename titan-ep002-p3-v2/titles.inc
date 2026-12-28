void overlay(){
 C sf=cairo_image_surface_create_for_data((unsigned char*)out.data(),1,W,H,W*4);
 C g=cairo_create(sf);cairo_scale(g,W/960.,W/960.);
 auto label=[&](F a,F b,const char* word,F size=25.f){
  F q=s(a,a+.35f,T)*(1-s(b-.45f,b,T));if(q<=.01f)return;
  cairo_select_font_face(g,"DejaVu Sans",0,1);cairo_set_font_size(g,size);
  cairo_set_source_rgba(g,0,0,0,q*.82f);cairo_move_to(g,40,495);cairo_show_text(g,word);
  cairo_set_source_rgba(g,1,.94,.84,q);cairo_move_to(g,39,494);cairo_show_text(g,word);
 };
 label(8.37f,10.8f,"−179°C",31);
 label(29.69f,34.f,"Earlier ocean model",22);
 label(58.05f,61.f,"Deformation exaggerated",20);
 label(166.37f,172.9f,"Proposed ice-rich interior",22);
 label(175.46f,179.3f,"Molecular arrangement • illustrative",20);
 label(204.02f,208.4f,"Illustrative high-pressure ice",20);
 label(269.06f,273.7f,"Hypothetical meltwater pockets",20);
 label(331.06f,335.f,"Shangri-La",23);
 label(390.26f,394.3f,"Selk crater • reconstruction",20);
 label(436.53f,440.34f,"P waves",21);
 label(440.34f,444.5f,"S waves",21);
 cairo_destroy(g);cairo_surface_destroy(sf);
}

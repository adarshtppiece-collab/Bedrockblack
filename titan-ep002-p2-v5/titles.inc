extern "C" {
  void cairo_save(void*); void cairo_restore(void*); void cairo_translate(void*, double, double);
  void cairo_set_source_surface(void*, void*, double, double); void cairo_paint_with_alpha(void*, double);
  void cairo_new_path(void*); void cairo_close_path(void*); void cairo_fill_preserve(void*);
}
static void drawRgbBox(C g, const RgbImg* img, F x, F y, F w, F h, F alpha) {
  if (!img || alpha <= 0.01f) return;
  int iw = img->w, ih = img->h;
  vector<unsigned char> bgra((size_t)iw * ih * 4);
  for (int i = 0; i < iw * ih; i++) {
    bgra[i*4+0] = img->rgb[i*3+2]; bgra[i*4+1] = img->rgb[i*3+1]; bgra[i*4+2] = img->rgb[i*3+0]; bgra[i*4+3] = 255;
  }
  C surf = cairo_image_surface_create_for_data(bgra.data(), 0, iw, ih, iw * 4);
  cairo_save(g); cairo_translate(g, x, y); cairo_scale(g, w / iw, h / ih);
  cairo_set_source_surface(g, surf, 0, 0); cairo_paint_with_alpha(g, sat(alpha));
  cairo_restore(g); cairo_surface_destroy(surf);
}
static void drawMultiRgbBox(C g, const MultiRgbImg* img, int frame, F x, F y, F w, F h, F alpha) {
  if (!img || alpha <= 0.01f) return;
  frame = clamp(frame, 0, img->frames - 1);
  int iw = img->w, ih = img->h; size_t off = (size_t)frame * iw * ih * 3;
  vector<unsigned char> bgra((size_t)iw * ih * 4);
  for (int i = 0; i < iw * ih; i++) {
    bgra[i*4+0] = img->rgb[off+i*3+2]; bgra[i*4+1] = img->rgb[off+i*3+1]; bgra[i*4+2] = img->rgb[off+i*3+0]; bgra[i*4+3] = 255;
  }
  C surf = cairo_image_surface_create_for_data(bgra.data(), 0, iw, ih, iw * 4);
  cairo_save(g); cairo_translate(g, x, y); cairo_scale(g, w / iw, h / ih);
  cairo_set_source_surface(g, surf, 0, 0); cairo_paint_with_alpha(g, sat(alpha));
  cairo_restore(g); cairo_surface_destroy(surf);
}
static void drawLakePoly(C g, const F (*pts)[2], int n, F cx, F cy, F kmScale, F alpha, int fillCol, int strokeCol) {
  if (n < 3 || alpha <= 0.01f) return;
  cairo_new_path(g);
  for (int i = 0; i < n; i++) {
    F px = cx + pts[i][0] * kmScale, py = cy - pts[i][1] * kmScale;
    if (i == 0) cairo_move_to(g, px, py); else cairo_line_to(g, px, py);
  }
  cairo_close_path(g);
  V fc = rgb(fillCol), sc = rgb(strokeCol);
  cairo_set_source_rgba(g, fc.x/255., fc.y/255., fc.z/255., sat(alpha)*0.28f); cairo_fill_preserve(g);
  cairo_set_source_rgba(g, sc.x/255., sc.y/255., sc.z/255., sat(alpha)*0.94f); cairo_set_line_width(g, 1.65f); cairo_stroke(g);
}
void overlay() {
  C sf = cairo_image_surface_create_for_data((unsigned char*)out.data(), 1, W, H, W * 4);
  C g = cairo_create(sf);
  cairo_scale(g, W / 960., W / 960.);
  auto ink = [&](int c, F a) { V v = rgb(c); cairo_set_source_rgba(g, v.x/255., v.y/255., v.z/255., sat(a)); };
  auto dot = [&](F x, F y, F r, int c, F a) { ink(c, a); cairo_arc(g, x, y, r, 0, 2*pi); cairo_fill(g); };
  auto ring = [&](F x, F y, F r, F lw, int c, F a) { ink(c, a); cairo_set_line_width(g, lw); cairo_arc(g, x, y, r, 0, 2*pi); cairo_stroke(g); };
  auto line = [&](F x0, F y0, F x1, F y1, F lw, int c, F a) { ink(c, a); cairo_set_line_width(g, lw); cairo_move_to(g, x0, y0); cairo_line_to(g, x1, y1); cairo_stroke(g); };
  auto box = [&](F x, F y, F w, F h, int fillC, F fa, int bdC, F ba) {
    ink(fillC, fa); cairo_rectangle(g, x, y, w, h); cairo_fill(g);
    if (ba > 0.01f) { ink(bdC, ba); cairo_set_line_width(g, 1.2f); cairo_rectangle(g, x, y, w, h); cairo_stroke(g); }
  };
  auto label = [&](const char* msg, F x, F y, F sz, F a, int c = 0xfff0d8) {
    if (a <= 0.01f) return;
    cairo_select_font_face(g, "DejaVu Sans", 0, 1); cairo_set_font_size(g, sz);
    ink(0x050302, a*0.85f); cairo_move_to(g, x+1.2, y+1.4); cairo_show_text(g, msg);
    ink(c, a); cairo_move_to(g, x, y); cairo_show_text(g, msg);
 };
 auto cap=[&](F a,F b,const char* msg){label(msg,54,478,27,s(a,a+.62f,T)*(1-s(b-.65f,b,T)));};
 cap(7.44f,12,"Ligeia Mare");
 cap(64.24f,69.96f,"Uniform erosion");cap(70,75,"Wave erosion");
 if(T>=103.76f&&T<122.68f){
 F a=s(103.76f,105,T)*(1-s(121,122.68f,T));
 int ep=T<107.15f?0:T<109.6f?1:T<113.06f?0:T<117.04f?2:3;
 const char* date[]={"2007","July 2013","August 2014","January 2015"};
 F w=790+(T-104)*4;
 box(0,0,960,540,0x080604,a,0,0);
 drawMultiRgbBox(g,magicIsland4Ep.get(),ep,480-w*.5f,270-w*.39f,w,w,a);
 label(date[ep],52,478,27,a);label("Cassini radar",737,478,23,a);
 }
 cap(148.4f,154,"Floating organics  /  hypothesis");cap(216.72f,222,"Nitrogen bubbles  /  hypothesis");
 cap(309.76f,315,"Underwater reconstruction");cap(364.48f,371.8f,"Scale comparison");
 cap(428.48f,434,"Kraken Mare");cap(439,444,"Seldon Fretum");cap(444.08f,449,"Orbit shown out of scale");
 cap(502.03f,507,"Moray Sinus");cap(547,552,"300 m  /  estimated lower bound");cap(552.24f,560,"Scale comparison");
 cap(580.16f,585.8f,"Possible seabed  /  reconstruction");
 cairo_destroy(g);cairo_surface_destroy(sf);
}

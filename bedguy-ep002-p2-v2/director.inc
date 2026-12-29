#include "p2_shared.inc"
#include "p2_geom.inc"
#include "p2_acts1_4.inc"
#include "p2_acts5_8.inc"

void direct() {
  if (tl < 78.560f) drawAct1();
  else if (tl < 102.240f) drawAct2();
  else if (tl < 149.920f) drawAct3();
  else if (tl < 212.720f) drawAct4();
  else if (tl < 248.470f) drawAct5();
  else if (tl < 317.360f) drawAct6();
  else if (tl < 443.520f) drawAct7();
  else drawAct8();
}

#include "p1_shared.inc"
#include "p1_acts1_2.inc"
#include "p1_acts3_4.inc"
#include "p1_act5.inc"

void direct() {
  if (tl < 55.840f)       drawAct1();
  else if (tl < 111.760f) drawAct2();
  else if (tl < 188.320f) drawAct3();
  else if (tl < 249.840f) drawAct4();
  else                    drawAct5();
}

#include "p1_shared.inc"
#include "p2_shared.inc"
#include "p2_act6.inc"
#include "p2_act7_8.inc"
#include "p2_act9.inc"
#include "p2_act10.inc"

void direct() {
  if (tl < 89.720f)       drawAct6();
  else if (tl < 261.240f) drawAct7And8();
  else if (tl < 317.120f) drawAct9();
  else                    drawAct10();
}

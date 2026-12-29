from director import draw
import hashlib
for fps in (10,30):
 edges=[463*fps*i//12 for i in range(13)]
 assert edges[0]==0 and edges[-1]==463*fps
 def digest(n):
  return hashlib.sha256(draw(n/fps,576).tobytes()).hexdigest()
 for n in edges[1:-1]:
  a,b=digest(n-1),digest(n)
  assert a==digest(n-1) and b==digest(n)
 print('deterministic boundary samples',fps,edges)

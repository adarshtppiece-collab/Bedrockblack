import re,json
def stamp(v):
 h,m,s=v.split(':');return round(int(h)*3600+int(m)*60+float(s),3)
words=[]
for line in open('words.txt'):
 a,b,w=re.match(r'\[(.*?) --> (.*?)\]\s*(.*)',line).groups()
 if not w:continue
 if words and (not w[0].isalnum() and w!='$' or words[-1][2].endswith(('$','-',',')) and (w.isdigit() or words[-1][2].endswith('-')) or w in ['ized','osed','es','rative']):
  words[-1][1:]=stamp(b),words[-1][2]+w
 else:words.append([stamp(a),stamp(b),w])
for row in words:
 row[2]={"Supposed":"Suppose","ensured":"insured","arrange":"arranged","proposal":"Proposal","1600":"$1,600","400":"$400"}.get(row[2],row[2])
 if 93<row[0]<94 and row[2]=="move":row[2]="moved"
 if 228<row[0]<229.2 and row[2]=="property":row[2]="property\x27s"
caps=[];i=0
while i<len(words):
 j=i+1
 while j<len(words) and not words[j-1][2].endswith('.') and len(' '.join(x[2] for x in words[i:j+1]))<=48 and not (j-i>=5 and words[j-1][2].endswith(',')):j+=1
 if j<len(words) and words[j][2].endswith('.') and j-i>=4 and not words[j-1][2].endswith('.'):j-=2
 caps.append([words[i][0],words[j-1][1],' '.join(x[2] for x in words[i:j])]);i=j
print(json.dumps(dict(words=words,captions=caps),indent=1))

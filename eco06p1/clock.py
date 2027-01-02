import re, json
def stamp(v):
 h, m, s = v.split(':')
 return round(int(h)*3600 + int(m)*60 + float(s), 3)

words = []
for line in open('words.txt'):
 m = re.match(r'\[(.*?) --> (.*?)\](.*)', line.rstrip('\n'))
 if not m: continue
 a, b, rest = m.groups()
 w = rest.strip()
 if not w: continue
 # Whisper marks new words with 3 spaces after `]`, and subword/punct continuations with 2 spaces
 is_cont = (not rest.startswith('   ')) or (words and words[-1][2] in ('"', '$'))
 if words and is_cont:
  words[-1][1] = stamp(b)
  words[-1][2] += w
 else:
  words.append([stamp(a), stamp(b), w])

# Contextual fixes merge the original time spans without changing words.txt.
fixed=[]
i=0
while i<len(words):
 row=words[i]
 if 218<row[0]<224 and row[2].lower()=='a' and i+1<len(words) and words[i+1][2].lower().startswith('firm'):
  nxt=words[i+1];fixed.append([row[0],nxt[1],'Affirm'+(',' if nxt[2].endswith(',') else '')]);i+=2;continue
 if row[2]=='ones' and 23<row[0]<26:row[2]='one’s'
 if row[2]=='do' and 23<row[0]<26:row[2]='due'
 if row[2]=='for' and 224<row[0]<226:row[2]='from'
 fixed.append(row);i+=1
words=fixed
caps = []; i = 0
while i < len(words):
 j = i + 1
 while j < len(words) and not words[j-1][2].endswith('.') and len(' '.join(x[2] for x in words[i:j+1])) <= 48 and not (j-i >= 5 and words[j-1][2].endswith(',')):
  j += 1
 if j < len(words) and words[j][2].endswith('.') and j-i >= 4 and not words[j-1][2].endswith('.'):
  j -= 2
 caps.append([words[i][0], words[j-1][1], ' '.join(x[2] for x in words[i:j])])
 i = j

print(json.dumps(dict(words=words, captions=caps), indent=1))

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

for row in words:
 t0, w = row[0], row[2]
 fixes = {
  '"re-insurance."': '"reinsurance."',
  're-insure': 'reinsurer',
  'homeowners': "homeowners'",
  '2,250.': '$2,250.',
  '2,500.': '$2,500.',
 }
 if w == 'homeowners' and not (252 < t0 < 255):
  continue
 row[2] = fixes.get(w, w)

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

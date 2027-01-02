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
 is_cont = (not rest.startswith('   ')) or (words and words[-1][2] in ('"', '$'))
 if words and is_cont:
  words[-1][1] = stamp(b)
  words[-1][2] += w
 else:
  words.append([stamp(a), stamp(b), w])

# Contextual Whisper typo fixes preserving exact original timestamps
fixed = []
i = 0
while i < len(words):
 t0, t1, w = words[i]
 if 262 < t0 < 263.5 and w == 'over' and i + 1 < len(words) and words[i+1][2] == 'drawing':
  fixed.append([t0, words[i+1][1], 'overdrawing']); i += 2; continue
 if 154 < t0 < 156 and w == 'do': w = 'due'
 elif 179.5 < t0 < 181.5 and w == 'Your': w = "You're"
 elif 250.5 < t0 < 252 and w == 'by': w = 'buy'
 elif 318 < t0 < 319.5 and w == 'mechanics': w = "mechanic's"
 elif 402.5 < t0 < 404 and w == 'mechanics': w = "mechanic's"
 elif 419.5 < t0 < 421 and w == 'wants': w = 'once'
 elif 421.8 < t0 < 423 and w == 'wants': w = 'once'
 elif 112 < t0 < 114.5 and w in ('consumer', 'financial', 'protection', 'bureau'):
  w = w.capitalize()
 fixed.append([t0, t1, w]); i += 1

words = fixed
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

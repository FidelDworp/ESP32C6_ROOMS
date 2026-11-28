#!/usr/bin/env python3
# Maakt een kopie van een Arduino-sketch met prototypes voor alle top-level functies,
# ingevoegd vóór de eerste functie (zoals de Arduino IDE doet). Gebruik: gen_protos.py <in.ino> <out.ino>
import re, sys
src = open(sys.argv[1], encoding='utf-8').read().split('\n')
start = re.compile(r'^(?:(?:static|inline|IRAM_ATTR)\s+)*[A-Za-z_][\w:<>]*(?:\s*[\*&])?(?:\s+[\w:<>]+(?:\s*[\*&])?)*?\s+[\*&]?\s*([A-Za-z_]\w*)\s*\(')
kw = {'if','for','while','switch','return','else','do','sizeof','case'}
protos = []; first = None; i = 0
while i < len(src):
    ln = src[i]
    m = start.match(ln)
    if m and not ln.startswith(('function ', 'var ', 'let ', 'const ')) and m.group(1) not in kw and '=' not in ln.split('(')[0] and '.' not in ln.split('(')[0] and not ln.startswith(('#', '//', ' ', '\t')):
        sig = ln; j = i
        while '{' not in sig and not sig.rstrip().endswith(';') and j + 1 < len(src) and j - i < 6:
            j += 1; sig += ' ' + src[j].strip()
        if '{' in sig and not sig.split('{')[0].rstrip().endswith(';'):
            head = sig.split('{')[0].rstrip()
            head = re.sub(r'//.*$', '', head).rstrip()
            if head.endswith(')') or head.endswith('const'):
                if m.group(1) not in ('setup', 'loop'):
                    protos.append(re.sub(r'\s*=\s*[^,)]+', '', head) + ';')
                if first is None: first = i
        i = j + 1; continue
    i += 1
out = src[:first] + ['// --- prototypes (gen_protos) ---'] + protos + src[first:]
open(sys.argv[2], 'w', encoding='utf-8').write('\n'.join(out))
print(len(protos), 'prototypes, ingevoegd vóór regel', first + 1)

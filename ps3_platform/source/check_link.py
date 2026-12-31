from pathlib import Path
import re
expected=sorted(re.findall(r'\bvoid sub_([0-9A-F]{8})\(void\);',Path('parts/recomp_funcs.h').read_text()))
names=sorted(x.strip().split()[-1][4:] for x in Path('full/linked.txt').read_text().splitlines())
if len(expected)!=8062 or expected!=names: raise SystemExit('PPU symbol mismatch')
print('Verified 8062 linked PPU functions against the generated header')

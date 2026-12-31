"""Run from source root after full/host_all.sh."""
from pathlib import Path
import re,subprocess
parts=Path('parts')
units=sorted(parts.glob('recomp_*.c'))
symbols=subprocess.check_output(['nm','--defined-only','full/host_all'],text=True)
linked=re.findall(r' T sub_([0-9A-Fa-f]{8})$',symbols,re.M)
entries=re.findall(r'\{ 0x(\w+)u, sub_(\w+) \}',(parts/'recomp_dispatch.c').read_text())
declared=re.findall(r'void sub_(\w+)\(void\);',(parts/'recomp_funcs.h').read_text())
defs=[]
refs=set()
for unit in units:
    s=unit.read_text()
    defs.extend(re.findall(r'void sub_(\w+)\(void\)\s*\{',s))
    refs.update(re.findall(r'\bsub_([0-9A-Fa-f]{8})\b',s))
addresses=[a for a,b in entries]
print(len(units),'translation units,',len(entries),'dispatch entries,',len(linked),'linked functions')
if any(a!=b for a,b in entries) or addresses!=sorted(set(addresses)):
    raise SystemExit('Dispatch mapping or order error')
for name,group in [('definitions',defs),('declarations',declared),('linked',linked),('references including dispatch',refs)]:
    print(name,len(group),'mismatches',len(set(group)^set(addresses)))
    if sorted(group)!=addresses: raise SystemExit(name+' mismatch')
if len(addresses)!=8062 or '004262F0' not in addresses: raise SystemExit('Unexpected coverage')
print('PASS including 0x004262F0')

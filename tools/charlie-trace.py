"""Decode the retained Charlie event window. No game files required."""
import re, sys
from pathlib import Path
if len(sys.argv) not in (2,3):
    sys.exit("Usage: python3 charlie-trace.py recent_trace.log [imports.inc]")
names={}
if len(sys.argv)==3:
    for addr,name in re.findall(r'\{(0x[0-9a-fA-F]+),"([^"]+)"',Path(sys.argv[2]).read_text()):
        names[int(addr,16)]=name
rows=[]
for line in Path(sys.argv[1]).read_text(errors="replace").splitlines():
    if line.startswith("Charlie"):
        print(line)
    if re.fullmatch(r"\d+ [1-6] [0-9a-f]{8} [0-9a-f]{8} [0-9a-f]{8}",line):
        rows.append(line.split())
if not rows:
    sys.exit("No Charlie event records in this snapshot")
for seq,kind,caller,detail,value in rows[-40:]:
    k=int(kind)
    name=names.get(int(detail,16),detail) if k in (2,3) else detail
    print(seq,["","function","call","result","frame","COM","allocation"][k],caller,name,value)

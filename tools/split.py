"""Apply the v0.0.2 PPU memory conversions and reproduce function boundaries."""
from pathlib import Path
import hashlib,json,re
source=Path('lift/src/recomp/gen')
stats=json.loads(Path('lift/work/lift_stats.json').read_text())
if (stats['lifted'],stats['errors'],stats['no_terminator'])!=(8062,0,86):
    raise SystemExit(f'Unexpected lift statistics {stats}')
out=Path('parts')
out.mkdir()
units={}
for row in Path(__file__).with_name('parts.tsv').read_text().splitlines():
    name,count,digest=row.split()
    original=re.sub(r'_\d{3}\.c$','.c',name)
    units.setdefault(original,[]).append((name,int(count),digest))
if set(units)!={p.name for p in source.glob('*.[ch]')}:
    raise SystemExit('Unexpected C file set')
for original,entries in units.items():
    data=(source/original).read_bytes()
    data=data.replace(b'*(float*)ADDR(',b'MEMF(').replace(b'*(double*)ADDR(',b'MEMD(')
    data=data.replace(b'*(float*)&MEM32(',b'MEMF(')
    offsets=[m.start() for m in re.finditer(rb'^void sub_',data,re.M)]+[len(data)]
    start=0
    for name,count,digest in entries:
        result=data if len(entries)==1 else data[:offsets[0]]+data[offsets[start]:offsets[start+count]]
        if hashlib.sha256(result).hexdigest()!=digest:
            raise SystemExit(f'{name} differs from verified v0.0.2. Check the pinned tools.')
        (out/name).write_bytes(result)
        start+=count
print('Verified all 110 C units and the declarations against v0.0.2')

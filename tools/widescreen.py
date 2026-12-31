"""Apply only to verified Classics units after split.py. Widths follow 8px alignment."""
from pathlib import Path
import hashlib

def hook(name, anchor, code):
    p = Path('parts') / name
    expected = next(row.split()[2] for row in Path(__file__).with_name('parts.tsv').read_text().splitlines()
                    if row.split()[0] == name)
    if hashlib.sha256(p.read_bytes()).hexdigest() != expected:
        raise SystemExit(f'Unexpected baseline for {name}')
    text = p.read_text()
    if text.count(anchor) != 1:
        raise SystemExit(f'Missing or ambiguous patch site {anchor}')
    p.write_text(text.replace(anchor, anchor + '\n    ' + code))

# World dimensions only. Keep the menu mode and cockpit border in guest pixels.
hook('recomp_0001_000.c', '/* 0x00413180: call 0x4641c0 */',
     'extern int sc_wide; if (sc_wide && MEM32(ebx)==640 && MEM32(edi)==480) MEM32(ebx)=848;')
# The painter needs the new center. Only its focal-length multiply should use
# the original half-width, in 20.12 fixed point, for all four world view sizes.
hook('recomp_0006_000.c', '/* 0x00472E28: mov dword ptr [0x503b50], eax */',
     'extern int sc_wide; if (!sc_wide) {} else if (eax==424u*4096 || eax==384u*4096) eax-=104u*4096;\n'
     '    else if (eax==212u*4096 || eax==192u*4096) eax-=52u*4096;')
print('Applied wide world and fixed focal length at 0x413180 and 0x472e28')

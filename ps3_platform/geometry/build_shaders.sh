#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
compiler=${RSX_CGC:-rsx-cgc}
"$compiler" -profile rsx_vp -bin -o geometry.vpo geometry_v.cg
"$compiler" -profile rsx_fp -bin -o geometry.fpo geometry_f.cg
python3 - <<'PY'
from pathlib import Path
d=Path('.')
out='/* Generated from original generic shaders. */\n'
for name,file in [('geometry_vpo','geometry.vpo'),('geometry_fpo','geometry.fpo')]:
 b=(d/file).read_bytes();assert b[:4]==b'RSXS'
 out+='static const unsigned char '+name+'[] __attribute__((aligned(16)))={\n'+','.join(str(v) for v in b)+'\n};\n'
(d/'geometry_bin.h').write_text(out)
PY

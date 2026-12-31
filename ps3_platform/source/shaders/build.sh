#!/usr/bin/env bash
# Regenerate embedded shaders using a functioning PSL1GHT rsx-cgc.
set -euo pipefail
cd "$(dirname "$0")"
compiler=${RSX_CGC:-rsx-cgc}
"$compiler" -profile rsx_vp -bin -o indexed.vpo indexed_v.cg
"$compiler" -profile rsx_fp -bin -o indexed.fpo indexed_f.cg
"$compiler" -profile rsx_fp -bin -o palette.fpo palette_f.cg
"$compiler" -profile rsx_fp -bin -o sprite.fpo sprite_f.cg
python3 - <<'PY'
from pathlib import Path
out='/* Generated from indexed_v.cg and indexed_f.cg. */\n'
for name,file in [('indexed_vpo','indexed.vpo'),('indexed_fpo','indexed.fpo'),('palette_fpo','palette.fpo'),('sprite_fpo','sprite.fpo')]:
 b=Path(file).read_bytes()
 assert b[:4]==b'RSXS'
 out+='static const unsigned char '+name+'[] __attribute__((aligned(16)))={\n'+','.join(str(v) for v in b)+'\n};\n'
Path('indexed_bin.h').write_text(out)
PY

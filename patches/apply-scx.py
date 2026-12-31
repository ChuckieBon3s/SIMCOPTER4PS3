"""Classics 1.0.1.4 only. Apply after tools/widescreen.py to a fresh lift."""
from pathlib import Path
from hashlib import sha256
units=[
('0002_001','3607c356a6afb4dce4a827a7d1f919266ce63caff46dfcec00401d348f3e2bbb',
'RECOMP_ICALL(esi); /* 0x004309CE: call esi */',3,
'RECOMP_ICALL(esi); /* 0x004309CE: call esi */\n    scx_after_poll(eax);'),
('0001_001','e76d6be28b0e0ef4554892ebc4f1081719a44274740c1da0455747a2421f0b00',
'if (CMP_NE(_flag_a, _flag_b)) goto L_0041CDB6; /* 0x0041CD86: jne 0x41cdb6 */',2,
'if (scx_palette(CMP_NE(_flag_a, _flag_b))) goto L_0041CDB6; /* SCX 0041CD7F */')]
writes={}
for unit,digest,anchor,n,code in units:
    p=Path('parts/recomp_'+unit+'.c')
    raw=p.read_bytes()
    if sha256(raw).hexdigest()!=digest or raw.count(anchor.encode())!=n:
        raise SystemExit('Unexpected or already patched Classics unit '+str(p))
    writes[p]=b'extern void scx_after_poll(unsigned);\nextern int scx_palette(int);\n'+raw.replace(anchor.encode(),code.encode())
for path,data in writes.items():
    path.write_bytes(data)
    print(path,sha256(data).hexdigest())

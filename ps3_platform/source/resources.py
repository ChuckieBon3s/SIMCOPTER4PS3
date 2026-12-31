# Extract PE RT_STRING entries into a simple little-endian record table.
import struct, pathlib, sys, hashlib
b=pathlib.Path(sys.argv[1]).read_bytes(); assert hashlib.md5(b).hexdigest()=='6bc646d182ab8625a0d2394112334005'
u=lambda p:struct.unpack_from('<I',b,p)[0]
h=lambda p:struct.unpack_from('<H',b,p)[0]
base=1183744; rva=2281472
def entries(off):
 p=base+off
 return [struct.unpack_from('<II',b,p+16+8*i) for i in range(h(p+12)+h(p+14))]
strings={}
for typ,off in entries(0):
 if typ!=6:continue
 for block,bo in entries(off&0x7fffffff):
  langs=entries(bo&0x7fffffff)
  lang,leaf=next((x for x in langs if x[0]==1033),langs[0]); p=base+leaf
  pos=base+u(p)-rva; end=pos+u(p+4)
  for i in range(16):
   n=h(pos);pos+=2;assert pos+2*n<=end
   if n:strings[(block-1)*16+i]=b[pos:pos+2*n].decode('utf-16le').encode('cp1252',errors='replace')
   pos+=2*n
out=bytearray(b'STR1')
for k,v in sorted(strings.items()):out+=struct.pack('<II',k,len(v))+v
pathlib.Path('full/pkg/USRDIR/STRINGS.DAT').write_bytes(out)
print(len(strings),'strings extracted')
# Preserve the original RT_VERSION bytes (US English, resource ID 1).
for typ,off in entries(0):
 if typ!=16:continue
 for key,bo in entries(off&0x7fffffff):
  if key!=1:continue
  langs=entries(bo&0x7fffffff)
  lang,leaf=next((x for x in langs if x[0]==1033),langs[0]);p=base+leaf
  pos=base+u(p)-rva; size=u(p+4)
  assert size>=92 and pos+size<=len(b)
  pathlib.Path('full/pkg/USRDIR/VERSION.DAT').write_bytes(b[pos:pos+size])
  print(size,'version resource bytes extracted')

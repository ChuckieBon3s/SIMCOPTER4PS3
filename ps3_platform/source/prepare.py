import sys,hashlib,struct,pathlib
b=pathlib.Path(sys.argv[1]).read_bytes()
if hashlib.md5(b).hexdigest()!='6bc646d182ab8625a0d2394112334005': sys.exit('Requires Classics 1.0.1.4')
def u(x,o):return struct.unpack_from('<I',x,o)[0]
pe=u(b,60); opt=pe+24
assert u(b,opt+16)==0xdcf20 and u(b,opt+28)==0x400000
m=bytearray(0x690000)
for i in range(6):
 off=opt+224+i*40
 name=b[off:off+8].rstrip(b'\0')
 if name not in (b'.text',b'.rdata',b'.data',b'.idata'):continue
 va=0x400000+u(b,off+12); n=u(b,off+16); pos=u(b,off+20)
 m[va:va+n]=b[pos:pos+n]
iat=0x400000+u(b,opt+104)
with open('full/imports.inc','w') as out:
 while u(m,iat+16):
  p=0x400000+u(m,iat+16)
  while u(m,p):
   v=u(m,p); k=0x400002+v
   name='ordinal%d'%(v&65535) if v>>31 else m[k:m.index(0,k)].decode()
   print('{0x%x,"%s"},'%(p,name),file=out)
   struct.pack_into('<I',m,p,p);p+=4
  iat+=20
data=m[0x401000:0x62d000]
pathlib.Path('full/pkg/USRDIR/INIT.DAT').write_bytes(data)
h=2166136261
for x in data:h=((h^x)*16777619)&0xffffffff
pathlib.Path('full/hash.h').write_text('#define DATA_HASH %du\n'%h)

"""Validate the linked PPU image, import layout, NPDRM metadata and packaging."""
from pathlib import Path
import struct,subprocess,sys,tempfile
def check(ok,label):
    if not ok: raise SystemExit("FAIL "+label)
def u(b,off,fmt="I"):
    return struct.unpack_from(">"+fmt,b,off)[0]
elf,stage=map(Path,sys.argv[1:3])
cid=sys.argv[3].encode()
e=elf.read_bytes()
check(e[:6]==b"\x7fELF\x02\x02" and e[7]==102 and e[16:20]==bytes.fromhex("00020015"),"Cell LV2 ELF")
h=[struct.unpack_from(">IIQQQQIIQQ",e,u(e,40,"Q")+i*u(e,58,"H")) for i in range(u(e,60,"H"))]
names=h[u(e,62,"H")][4]
s={e[names+x[0]:].split(b'\0',1)[0].decode():x[3:6] for x in h}
def section(key):
    a,o,n=s[key]
    return e[o:o+n]
def within(key,ptr,n):
    a,o,size=s[key]
    return a<=ptr and ptr+n<=a+size
proc=section('.sys_proc_param')
check(len(proc)==32 and u(proc,4)==0x13bcc5f6 and u(proc,16)==1001 and u(proc,20)==1048576,'process priority/stack')
stubs=section('.lib.stub')
prx=section('.sys_proc_prx_param')
check(u(prx,4)==0x1b434cec and u(prx,24)==s['.lib.stub'][0] and u(prx,28)==s['.lib.stub'][0]+len(stubs),'PRX metadata')
count=0
for pos in range(0,len(stubs),44):
    n=u(stubs,pos+6,'H')
    check(stubs[pos]==44 and n>0 and within('.rodata.sceResident',u(stubs,pos+16),1) and within('.rodata.sceFNID',u(stubs,pos+20),4*n) and within('.data.sceFStub',u(stubs,pos+24),4*n),'import layout')
    count+=n
entries=section('.data.sceFStub')
check(4*count==len(entries)==len(section('.rodata.sceFNID')) and all(within('.sceStub.text',ptr,4) for ptr, in struct.iter_unpack('>I',entries)),'function import targets')
opd=section('.opd')
check(len(opd)%24==0,'descriptor size')
for code,toc,c,t in struct.iter_unpack('>QQII',opd):
    check(code==c and toc==t,'PPU descriptor conversion')
nm=subprocess.check_output(['powerpc64-ps3-elf-nm','build/full/test.elf'],text=True)
ctor=next(int(l.split()[0],16) for l in nm.splitlines() if l.endswith(' juliet_pre_main'))
check(struct.pack('>Q',ctor) in section('.ctors'),'pre-main registration')
b=(stage/'USRDIR/EBOOT.BIN').read_bytes()
check(b[:12]==bytes.fromhex('534345000000000200010001') and u(b,u(b,40,'Q')+12)==8 and cid in b,'NPDRM SELF')
f=(stage/'PARAM.SFO').read_bytes()
check(f[:4]==b'\0PSF' and cid[7:16]+b'\0' in f and b'Alpha 4 Juliet' in f,'SFO')
print('PASS Cell LV2, process metadata, constructor, SELF, SFO,',count,'imports,',len(opd)//24,'descriptors')
for i,path in enumerate(sys.argv[4:]):
    p=Path(path).absolute()
    blob=p.read_bytes()
    check(blob[:4]==b'\x7fPKG' and u(blob,4)==(0x80000001 if i else 1) and blob[48:84]==cid and u(blob,24,'Q')==len(blob) and u(blob,20)==4 and u(blob,32,'Q')+u(blob,40,'Q')<=len(blob),'package header')
    if i==0:
        with tempfile.TemporaryDirectory() as tmp:
            subprocess.run(['pkg','-x',str(p)],cwd=tmp,check=True,stdout=subprocess.DEVNULL)
            for name in ('USRDIR/EBOOT.BIN','PARAM.SFO','ICON0.PNG'):
                src=(stage/name).read_bytes()
                dst=(Path(tmp)/cid.decode()/name).read_bytes()
                check(dst.startswith(src) and len(dst)-len(src)<=64 and not any(dst[len(src):]),name)
    print('PASS',p.name,len(blob),'finalized header' if i else 'base package and extracted contents')

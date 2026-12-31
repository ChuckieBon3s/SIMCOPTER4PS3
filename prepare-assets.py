"""Prepare a separate USB/HDD folder. Windows, Linux or WSL, Python 3.10+."""
import sys,shutil,subprocess,tempfile,hashlib,struct
from pathlib import Path
home=Path(__file__).resolve().parent
if len(sys.argv) not in (2,3):sys.exit('Usage: python prepare-assets.py DISC.iso-or-ZIP-or-v12-USRDIR [SimCopter.exe]')
source=Path(sys.argv[1]).resolve()
dest=home/'SC_DATA'
if dest.exists():sys.exit('SC_DATA already exists. Move it aside first.')
if not source.exists():sys.exit('Input not found')
def copy_data(src):
    for name in ['INIT.DAT','VERSION.DAT','STRINGS.DAT','game/SIMCOPTER/BMP/CATALOG.BMP','game/SIMCOPTER/CITIES/CAREER/CITY0.SC2']:
        if not (src/name).is_file():sys.exit('Missing '+name)
    if hashlib.sha256((src/'INIT.DAT').read_bytes()).hexdigest()!='9b78379b459e4f279bf1b8817efd35c7a301edb905775dbd4fa1d0fc7ab2aab6':sys.exit('INIT.DAT does not match supported Classics version')
    for name in ['INTRO1','INTRO2','MENUSKY','HRGLASS','CITY0_S','CITY1_S','CITY2_S']:
        p=src/'game/SIMCOPTER/SMK'/(name+'.scv')
        with p.open('rb') as f:tag,w,h,num,den,count=struct.unpack('<4s5I',f.read(24))
        if tag!=b'SCV1' or not min(w,h,num,den,count) or p.stat().st_size!=24+count*(w*h+1024)+4*(count*44100*den//num):sys.exit('Invalid movie '+str(p))
    with tempfile.TemporaryDirectory(dir=home) as td:
        stage=Path(td)/'SC_DATA'
        stage.mkdir()
        for name in ['INIT.DAT','VERSION.DAT','STRINGS.DAT']:shutil.copyfile(src/name,stage/name)
        for p in (src/'game/SIMCOPTER').rglob('*'):
            rel=p.relative_to(src/'game/SIMCOPTER')
            if not p.is_file() or rel.parts[:2]==('SOUND','RADIO') or rel.parts[0]=='HELP' or p.suffix.lower() in ('.exe','.dll'):continue
            q=stage/p.relative_to(src);q.parent.mkdir(parents=True,exist_ok=True);shutil.copyfile(p,q)
        stage.rename(dest)
    files=[p for p in dest.rglob('*') if p.is_file()]
    print('OK',dest,len(files),'files',sum(x.stat().st_size for x in files),'bytes')
if source.is_dir():copy_data(source)
else:
    for t in ['ffmpeg','ffprobe']:
        if not shutil.which(t):sys.exit(t+' required on PATH')
    with tempfile.TemporaryDirectory() as td:
        d=Path(td); exe=d/'lift/game/SIMCOPTER/SimCopter.exe';exe.parent.mkdir(parents=True)
        src=d/'full/pkg/USRDIR';src.mkdir(parents=True)
        def run(script,*args):subprocess.run([sys.executable,home/'ps3_platform/source'/script,*args],cwd=d,check=True)
        run('extract_cd.py',source,Path(sys.argv[2]).resolve() if len(sys.argv)==3 else source.with_name('SimCopter.exe'))
        run('prepare.py',exe);run('resources.py',exe)
        movies=src/'game/SIMCOPTER/SMK'
        for name in ['INTRO1','INTRO2','MENUSKY','HRGLASS','CITY0_S','CITY1_S','CITY2_S']:run('prepare_movies.py',movies/(name+'.SMK'),movies)
        copy_data(src)

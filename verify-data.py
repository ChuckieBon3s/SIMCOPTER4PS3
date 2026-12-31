"""Check the supplied 1b data release, including copies on removable drives."""
import hashlib,sys
from pathlib import Path
root=Path(sys.argv[1]) if len(sys.argv)>1 else Path(__file__).resolve().parent/'SC_DATA'
lines=Path(__file__).with_name('data.sha256').read_text().splitlines()
errors=0
for line in lines:
    digest,name=line.split('  ',1)
    try:
        h=hashlib.sha256()
        with (root/name).open('rb') as f:
            for block in iter(lambda:f.read(1048576),b''):h.update(block)
        if h.hexdigest()==digest:continue
    except OSError:pass
    print('Missing or different',name)
    errors+=1
print(len(lines)-errors,'of',len(lines),'match')
sys.exit(int(bool(errors)))

"""Run with two or more runtime.log files copied from HEN."""
from pathlib import Path
import re,sys
if len(sys.argv)<3: sys.exit('Usage: python compare-logs.py alpha3.log alpha4.log [other.log ...]')
for path in sys.argv[1:]:
    lines=Path(path).read_text(errors='replace').splitlines()
    print('\n'+path)
    for tag in ['[BUILD]', '[DATA] selected','[RAM] after graphics','[STARTUP] MENU FRAME','[SCX]', '[STARTUP]', '[STOP]']:
        hits=[s for s in lines if tag in s]
        if hits: print(hits[-1])
    if not any('[STARTUP] MENU FRAME' in s for s in lines): print('No menu marker recorded')
    errors=[s for s in lines if '[ERROR]' in s]
    print('Errors logged',len(errors))
    if errors:print(errors[-1])
    print('Directional presses',sum(bool(re.search(r'\[PAD\].*(up|down)=1',s)) for s in lines))

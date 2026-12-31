"""Optional extra career scenes. Run against your writable extracted data folder."""
from pathlib import Path
import sys
from ps3_platform.source.prepare_movies import convert
root=Path(sys.argv[1] if len(sys.argv)>1 else 'SC_DATA')/'game/SIMCOPTER/SMK'
for name in ('CITY0_B','MOVIE01'):
    dst=root/(name+'.scv')
    if not dst.exists(): convert(root/(name+'.SMK'),dst)

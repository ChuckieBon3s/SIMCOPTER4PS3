"""Run from the extracted port source root after preparing SC_DATA."""
from pathlib import Path
from ps3_platform.source.prepare_movies import convert
root=Path('SC_DATA/game/SIMCOPTER/SMK')
for p in [root/'CITY0_B.SMK',*sorted(root.glob('MOVIE*.SMK'))]:
 convert(p,p.with_suffix('.scv'))

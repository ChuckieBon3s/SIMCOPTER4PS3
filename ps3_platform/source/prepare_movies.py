#!/usr/bin/env python3
"""Decode original SMK assets on build host; no proprietary data distributed."""
import argparse, json, subprocess, tempfile, struct
from fractions import Fraction
from pathlib import Path

def run(*args): subprocess.run(args,check=True)
def convert(src,dst):
    info=json.loads(subprocess.check_output(['ffprobe','-v','error','-show_streams','-of','json',str(src)]))['streams']
    v=next(s for s in info if s['codec_type']=='video'); w,h=v['width'],v['height']; fps=Fraction(v['r_frame_rate']); size=w*h+1024
    dst.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.TemporaryDirectory() as td:
        video=Path(td)/'video'; audio=Path(td)/'audio'
        run('ffmpeg','-v','error','-y','-i',str(src),'-map','0:v:0','-pix_fmt','pal8','-f','rawvideo','-threads','1',str(video))
        if any(s['codec_type']=='audio' for s in info): run('ffmpeg','-v','error','-y','-i',str(src),'-map','0:a:0','-ac','2','-ar','44100','-f','s16le',str(audio))
        else: audio.touch()
        count,rem=divmod(video.stat().st_size,size)
        if rem or not count: raise ValueError('invalid decoded frames')
        with video.open('rb') as vf,audio.open('rb') as af,dst.with_suffix('.tmp').open('wb') as out:
            out.write(struct.pack('<4s5I',b'SCV1',w,h,fps.numerator,fps.denominator,count))
            for i in range(count):
                n=(i+1)*44100*fps.denominator//fps.numerator-i*44100*fps.denominator//fps.numerator
                pcm=af.read(n*4); out.write(vf.read(size)); out.write(pcm.ljust(n*4,b'\0'))
        dst.with_suffix('.tmp').replace(dst)
        print(src.name,w,h,str(fps),count,'frames',dst.stat().st_size,'bytes')
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('source',type=Path);p.add_argument('destination',type=Path);a=p.parse_args()
    for s in ([a.source] if a.source.is_file() else sorted(x for x in a.source.iterdir() if x.suffix.lower()=='.smk')): convert(s,a.destination/(s.stem+'.scv'))

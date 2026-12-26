"""Bildene av stedene til Places i journalen: assets/ui/steder.png, ett sted per rad. Kjør pack.py etterpå."""
import glob, json, os, subprocess, tempfile
import numpy as np
from PIL import Image
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
W, H = 212, 100
AT = {'krypt': (10, 10), 'druknet': (0, 20), 'kapell': (130, 0), 'galleri': (10, 0), 'klokke': (90, 30), 'celler': (60, 0), 'koret': (90, 30), 'hoffet': (90, 60)}  # øverst til venstre i utsnittet
core = f'{ROOT}/unreal/Source/Tower/Core'
with tempfile.TemporaryDirectory() as t:
    subprocess.run(['g++', '-std=c++17', '-O2', '-fno-access-control', f'-I{core}', f'{ROOT}/tools/unreal/steder.cpp', *sorted(glob.glob(f'{core}/*.cpp')), '-o', f'{t}/steder', '-pthread'], check=True)
    subprocess.run([f'{t}/steder', t], check=True, cwd=ROOT)
    out = Image.new('RGB', (W, H * len(AT)))
    for i, (k, (x, y)) in enumerate(AT.items()):
        b = open(f'{t}/{k}.bin', 'rb').read(); n = b.index(b'\n'); w, h = map(int, b[:n].split())
        out.paste(Image.fromarray(np.frombuffer(b[n + 1:], np.uint8).reshape(h, w, 3)).crop((x, y, x + W, y + H)), (0, i * H))
out.save(f'{ROOT}/assets/ui/steder.png')
json.dump(list(AT), open(f'{ROOT}/assets/ui/steder.json', 'w'))

#!/usr/bin/env python3
"""thu_nhe.py - so LSFG ban du / ban du theo dot / ban nhe tren anh game that (truot nen + vat di truoc nen), co khung giua that de cham PSNR.
Chay WSL: ~/venv_bb/bin/python hoac python co numpy + Pillow."""
import os, glob, subprocess, numpy as np
from PIL import Image
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__))) + '/'; T = '/tmp/thu_nhe/'; os.makedirs(T, exist_ok=True); W, Hh = 960, 540; N = 25
TP = H + 'third_party/'
cmd = 'g++ -std=c++20 -O2 -w -I%sinclude -I%ssrc -I%slsfg-deko3d/include -I%srenut -I%sscheduler -DLSFG_SWITCH_GL=1 -o %sthu %stest/thu_nhe.cpp %ssrc/gl_backend.cpp %ssrc/common.cpp %sscheduler/SwitchLSFGScheduler.cpp %s -lEGL -lGL' % (
    H, H, TP, TP, TP, T, H, H, H, TP, ' '.join(f for f in glob.glob(TP + 'lsfg-deko3d/src/*.cpp')))
r = subprocess.run(cmd, shell=True, capture_output=True, text=True)
if r.returncode: print(r.stderr[:5000]); raise SystemExit('BIEN DICH LOI')
A = [p for p in ('/mnt/c/port/work_x360/anh/sho_k3_5.jpg', '/mnt/c/port/work_x360/anh/sho_k3_8.jpg', '/mnt/c/port/work_x360/anh/sho_k1_6.jpg') if os.path.exists(p)] or sorted(glob.glob('/mnt/c/port/work_x360/anh/sho_*_5.jpg'))[:3]
print('anh', A)
def psnr(a, b): m = ((a.astype(float) - b) ** 2).mean(); return 99. if m == 0 else 10 * np.log10(65025 / m)
KQ = {}
for ia, p in enumerate(A):
    nen = Image.open(p).convert('RGB').resize((1440, 810)); vat = Image.open(A[(ia + 1) % len(A)]).convert('RGB').resize((960, 540)).crop((360, 120, 600, 480))
    D = T + 'a%d' % ia; os.makedirs(D, exist_ok=True); that = []
    for i in range(N):  # nen truot 6 px/khung, vat di nguoc 5 px/khung
        k = nen.crop((40 + 6 * i, 100 + 2 * i, 40 + 6 * i + W, 100 + 2 * i + Hh)); k.paste(vat, (600 - 5 * i, 100)); a = np.array(k.convert('RGBA')); that.append(a[:, :, :3]); a.tofile('%s/%03d.rgba' % (D, i))
    for ten, nhe, dot in (('du_cu', 0, 0), ('du_dot', 0, 1), ('nhe', 1, 1), ('nhe_khongdot', 1, 0)):
        open(T + 'l.ini', 'w').write('enabled = 1\nflow = 4\nperformance = 1\nheight_handheld = 540\nfolder = /mnt/c/port/tools/lsfg/the_sd/config/lsfg\nnhe = %d\ndot = %d\n' % (nhe, dot))
        e = subprocess.run([T + 'thu', T + 'l.ini', D, str(N), T + 'ra'], capture_output=True, text=True)
        if e.returncode: print(e.stderr[-2500:]); raise SystemExit('CHAY LOI ' + ten)
        if ia == 0: print(ten, '|', ' | '.join(l for l in e.stderr.splitlines() if 'GL' in l or 'nhe' in l))
        b = np.fromfile(T + 'ra', 'u1').reshape(-1, 4 + W * Hh * 4); G = [(b[j, 0], b[j, 4:].reshape(Hh, W, 4)[:, :, :3]) for j in range(len(b))]; KQ[ia, ten] = G
        q = [psnr(g, that[2 * j - 1]) for j, (rd, g) in enumerate(G) if rd and j > 3]; print('  anh %d %-13s PSNR khung sinh so khung giua that: tb %.2f thap nhat %.2f (%d khung)' % (ia, ten, np.mean(q), min(q), len(q)))
        if ia == 0 and ten in ('du_cu', 'nhe'): Image.fromarray(G[8][1]).save(T + ten + '.png'); Image.fromarray(that[15]).save(T + 'that.png')
    for x, y in (('du_cu', 'du_dot'), ('nhe', 'nhe_khongdot')):
        l = max(int(abs(a[1].astype(int) - b[1]).max()) for a, b in zip(KQ[ia, x], KQ[ia, y])); print('  %s so %s: lech lon nhat %d/255' % (x, y, l))
    j = 8; khong = psnr(that[14], that[15]); print('  (moc: lap lai khung truoc = %.2f dB)' % khong)
o = Image.new('RGB', (W, Hh)); w = W // 3
for i, n in enumerate(('that', 'du_cu', 'nhe')): o.paste(Image.open(T + n + '.png').crop((380, 60, 380 + w, 60 + Hh - 60)), (i * w, 30))
o.save('/mnt/c/port/work_x360/anh/thu_nhe_so.png'); print('THU XONG')

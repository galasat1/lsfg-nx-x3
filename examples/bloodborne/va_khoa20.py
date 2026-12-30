# va_khoa20.py (30/12/2026): khoa fps goc deu (BB_KHOA=20) + LSFG x3. Chay 1 lan tren Windows; sua nguon ve_gia, co .bak-20261230k
# Khoa dat trong bo cho khung cua game (truoc khi doc nut): theo LICH co dinh, khung tre thi khung sau cho it lai de bu (toi da 1/3 ky).
# Chi khoa khi dang trong man choi (>= 150 lenh ve/khung); menu, man nap va phim cat canh giu nhip cu. Khong dat BB_KHOA: y nhu B78.
import shutil, os
S = r'C:\port\AI_Workspace\work\bb\ve_gia' + '\\'
def sua(ten, cap):
    p = S + ten; s = open(p, encoding='utf-8', newline='').read()
    if 'va_khoa20' in s: print(ten, 'da va roi'); return
    for a, b in cap: assert s.count(a) == 1, (ten, s.count(a), a[:70]); s = s.replace(a, b)
    shutil.copy2(p, p + '.bak-20261230k'); open(p, 'w', encoding='utf-8', newline='').write(s); print(ten, 'OK')
C = r'''
/* va_khoa20.py: khoa fps goc deu theo lich */
extern unsigned bb_ve_khung __attribute__((weak));
static double bb_khoa_ky = -1.0, bb_khoa_cuoi, bb_khoa_lich; static int bb_khoa_bat;
static double bb_khoa_giay(void) { uint64_t t; __asm__ volatile("isb\n\tmrs %0, cntpct_el0" : "=r"(t)); return (double)t / 19200000.0; }
static float bb_khoa_dich(float ngan) {
    if (bb_khoa_ky < 0) { const char *e = getenv("BB_KHOA"); const double v = e ? atof(e) : 0; bb_khoa_ky = v >= 10 && v < 31 ? 1.0 / v : 0; fprintf(stderr, "[khoa] fps goc: %s %.1f\n", bb_khoa_ky > 0 ? "khoa" : "khong khoa", v); }
    if (bb_khoa_ky <= 0) return ngan;
    static int lien; const unsigned ve = &bb_ve_khung ? bb_ve_khung : 1000;
    lien = ve >= 150 ? (lien < 0 ? 1 : lien + 1) : (lien > 0 ? -1 : lien - 1);
    const int bat = lien >= 5 ? 1 : lien <= -5 ? 0 : bb_khoa_bat;
    if (bat != bb_khoa_bat) { bb_khoa_bat = bat; bb_khoa_lich = bb_khoa_cuoi; }
    if (!bat) return ngan;
    double no = bb_khoa_cuoi - bb_khoa_lich; if (no < 0) no = 0; if (no > bb_khoa_ky / 3) no = bb_khoa_ky / 3;
    bb_khoa_lich = bb_khoa_cuoi - no + bb_khoa_ky;
    const float t = (float)(bb_khoa_ky - no); return t > ngan ? t : ngan;
}
static void bb_khoa_dem(void) {
    if (bb_khoa_ky <= 0) return;
    static double dau, dai; static int n, tre, nang; const double t = bb_khoa_giay(), d = t - bb_khoa_cuoi; bb_khoa_cuoi = t;
    if (!bb_khoa_bat) { dau = 0; return; }
    if (!dau) { dau = t; dai = 0; n = tre = nang = 0; return; }
    ++n; if (d > dai) dai = d; if (d > bb_khoa_ky + 0.002) ++tre; if (d > bb_khoa_ky * 4 / 3) ++nang;
    if (t - dau >= 10) { fprintf(stderr, "[khoa] %.1f s: %.2f fps goc, khung tre %d/%d, tre hon 1 nhip %d, dai nhat %.1f ms\n", t - dau, n / (t - dau), tre, n, nang, dai * 1000); dau = 0; }
}

'''
runner = ('va("boot/bb_frame_rate.c",\n ("// The main loop\'s step (rbx: the pacer). This frame\'s values; the step the game takes.\\n", ' + repr(C) + ' + "// The main loop\'s step (rbx: the pacer). This frame\'s values; the step the game takes.\\n"),\n'
 ' ("    if (!bb_frame_unlocked) return 0x3d088889u; // 1/30\\n", "    bb_khoa_dem();\\n    if (!bb_frame_unlocked) return 0x3d088889u; // 1/30\\n"),\n'
 ' ("    const float target = shortest_frame();\\n", "    const float target = g_cutscene && g_cutscene_hold ? shortest_frame() : bb_khoa_dich(shortest_frame());\\n"),\n'
 ' ("|| !strcmp(line, \\"BB_PACER_SLEEP\\"))", "|| !strcmp(line, \\"BB_PACER_SLEEP\\") || !strcmp(line, \\"BB_KHOA\\"))"))  # va_khoa20\n')
m = '# sua100: lay mau phia may dung goc _start + soi them GXWorker'
sua('va_runner.py', [(m, runner + m)])
sua('ve_dk.cpp', [('const u64 nay = so_ve - vt; vt = so_ve; if (cho_man)', 'const u64 nay = so_ve - vt; vt = so_ve; bb_ve_khung = (unsigned)nay; if (cho_man)'),
 ('extern "C" void bb_nhip_khung(void);', 'extern "C" void bb_nhip_khung(void); extern "C" { unsigned bb_ve_khung; } /* va_khoa20.py */')])
sua('dk_lsfg_bb.cpp', [
 ('const double k = s_ema / NHIP + s_du; K = (uint32_t)std::clamp(std::floor(k), 1.0, 12.0); s_du = std::clamp(k - K, 0.0, 1.0);',
  'const double tho = s_ema / NHIP, k = tho + s_du; K = (uint32_t)std::clamp(std::floor(k), 1.0, 12.0); s_du = std::clamp(k - K, 0.0, 1.0);\n  if (std::fabs(tho - 3.0) < 0.08) { K = 3; s_du = 0; } /* va_khoa20: goc 20 deu -> dung 3 nhip, khong nhay 2-3-4 */'),
 ('qm.maxConcurrentComputeJobs = 512;', 'qm.maxConcurrentComputeJobs = 1024;')])

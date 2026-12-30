# va_nhip3.py: them cach doan thu 2 (lan xong truoc + chu ky xong) cho game nghen GPU (Code Veronica 24/12: goc 24,6 fps, cach 1 khong loi). Tu chon cach dang sai it hon.
import os
H = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
def va(f, *cap):
    p = os.path.join(H, f); s = open(p, encoding='utf-8', newline='').read(); n = '\r\n' if '\r\n' in s else '\n'
    open(p + '.bak-20261224c', 'w', encoding='utf-8', newline='').write(s); s = s.replace('\r\n', '\n')
    for a, b in cap:
        assert s.count(a) == 1, (f, a); s = s.replace(a, b)
    open(p, 'w', encoding='utf-8', newline='').write(s.replace('\n', n))
va('src/nhip.hpp', ('  double plan_t = 0;', '''  // hai cach doan luc GPU xong khung sinh: A = luc len ke hoach + tre; B = lan xong truoc + k chu ky. Dung cach dang sai it hon
  struct Ke { double t = -1, a = 0, b = 0; uint32_t so = 0; } ke[8];
  uint32_t so = 0, so_xong = 0; double tf_truoc = -1, ck = 0, sai_a = 0, sai_b = 0; uint32_t n_ck = 0, dung_b = 0, dung = 0;
  double plan_t = 0;'''))
va('src/nhip.cpp',
   ('  const double x = V(now + lag);\n', '''  Ke& k = ke[++so % 8];
  k.t = now; k.so = so; k.a = now + lag;
  k.b = (n_ck >= 4 && so > so_xong && so - so_xong < 6) ? tf_truoc + ck * double(so - so_xong) : k.a;
  if (k.b < now) k.b = k.a;
  const bool b = n_ck >= 8 && sai_b < 0.8 * sai_a;
  ++dung; if (b) ++dung_b;
  const double x = V(b ? k.b : k.a);
'''),
   ('      if (l > 0 && l < 0.2) { lag', '''      for (const Ke& k : ke) if (k.t == tplan) {
        sai_a += (std::fabs(tf - k.a) - sai_a) * 0.1; sai_b += (std::fabs(tf - k.b) - sai_b) * 0.1;
        const uint32_t m = k.so - so_xong; const double d = m ? (tf - tf_truoc) / m : 0;
        if (tf_truoc > 0 && m == 1 && d > 0.015 && d < 0.2) { ck = n_ck ? ck + (d - ck) * 0.15 : d; if (n_ck < 1000) ++n_ck; }
        tf_truoc = tf; so_xong = k.so;
      }
      if (l > 0 && l < 0.2) { lag'''))

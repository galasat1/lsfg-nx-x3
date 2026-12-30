# va_nhip2.py: hang doi sau (khung that truoc CHUA ve xong luc len ke hoach) -> du doan cho cua khung that truoc thay vi dung so cu (Cold Fear 24/12: lech 8 ms)
import os
H = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
def va(f, *cap):
    p = os.path.join(H, f); s = open(p, encoding='utf-8', newline='').read(); n = '\r\n' if '\r\n' in s else '\n'
    open(p + '.bak-20261224b', 'w', encoding='utf-8', newline='').write(s)
    s = s.replace('\r\n', '\n')
    for a, b in cap:
        assert s.count(a) == 1, (f, a); s = s.replace(a, b)
    open(p, 'w', encoding='utf-8', newline='').write(s.replace('\n', n))
va('src/nhip.hpp', ('  double plan_t = 0;', '  double done_plan = -1, pred_real_v = -1;      // ke hoach cua khung that xong gan nhat; cho du doan cua khung that thuoc ke hoach truoc\n  double plan_t = 0;'))
va('src/nhip.cpp',
   ('  plan_t = now; plan_count = count;\n', '  const double truoc = plan_t; plan_t = now; plan_count = count;\n'),
   ('  const double ready = std::ceil(x);\n', '''  // khung that cua ke hoach truoc con trong hang doi -> lay cho du doan cua no
  double goc = last_real_v;
  if (pred_real_v >= 0 && done_plan < truoc && now - truoc < 0.25) goc = std::max({pred_real_v, last_real_v + 1, std::ceil(V(now))});
  const double ready = std::max(std::ceil(x), goc + 1);
  pred_real_v = ready + count;
'''),
   ('std::max(1.0, g - last_real_v), N', 'std::max(1.0, g - goc), N'),
   ('  pend = 0; last_real_v = v;', '  pend = 0; last_real_v = v; done_plan = tplan;'))
s = open(os.path.join(H, 'src/nhip.cpp'), encoding='utf-8').read()

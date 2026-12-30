// Game nghen GPU: CPU chi duoc di tiep khi khung truoc-truoc da len man (swap chan theo vsync), GPU ve lien tuc g ms/khung.
// g++ -std=c++20 -I../src -I../include thu_nhip_gpu.cpp ../src/nhip.cpp -o /tmp/tg && /tmp/tg
#include "../src/nhip.hpp"
#include <cmath>
#include <cstdio>
#include <deque>
#include <random>
using namespace lsw_nhip;
struct Ev { int kind; double plan; float ts[3]; double tf; };
int main() {
  std::mt19937 rng(5);
  for (double g : {0.0335, 0.0406, 0.045, 0.052}) for (double jit : {0.0, 0.0015}) for (int sau : {1, 2}) {
    Model m; const double T = 1 / 60.0; double tv = 0.0123, t = 0.02, gpu = 0; std::normal_distribution<double> d(0, jit); std::deque<Ev> q;
    std::deque<double> hien; double slot = 0;   // luc khung that len man
    auto xa = [&](double den) { for (;;) { const double a = q.empty() ? 1e9 : q.front().tf; if (std::min(a, tv) > den) break;
        if (tv <= a) { m.Vsync(tv + 0.0002); tv += T; } else { Ev e = q.front(); q.pop_front(); m.Done(e.kind, e.plan, e.ts, 0, 1, e.tf); } } };
    auto len = [&](double x) { double s = 0.0123 + std::ceil((x - 0.0123) / T) * T; if (s < slot + T * 0.5) s = slot + T; if (s <= slot) s = slot + T; slot = s; return s; };
    for (int i = 0; i < 3000; ++i) {
      if (i == 1500) m.st = {};
      double now = t + 0.012 + std::fabs(d(rng));
      if ((int)hien.size() > sau) now = std::max(now, hien[hien.size() - 1 - sau] + 0.0005);
      t = now; xa(now); float ts[3] = {0.5f}; m.Plan(now, 1, ts);
      const double b = std::max(gpu, now); const double fg = b + g - 0.0004 + d(rng), fr = fg + 0.0004; gpu = fr;
      q.push_back({1, now, {m.ts_used[0]}, fg}); q.push_back({0, now, {m.ts_used[0]}, fr});
      len(fg); hien.push_back(len(fr)); if (hien.size() > 8) hien.pop_front();
    }
    std::printf("GPU %.1f ms nhieu %.1f hang %d: chu ky %.2f, lech moi %.2f ms, cu %.2f\n", g * 1e3, jit * 1e3, sau, m.st.period_sum / m.st.real,
      m.st.err_new / m.st.gen * m.T * 1e3, m.st.err_old / m.st.gen * m.T * 1e3);
  }
}

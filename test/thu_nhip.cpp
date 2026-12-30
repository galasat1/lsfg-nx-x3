// g++ -std=c++20 -I../src -I../include thu_nhip.cpp ../src/nhip.cpp -o /tmp/thu_nhip && /tmp/thu_nhip
// "sau" = anh doi trong hang bao lau truoc khi GPU ve (hang doi sau: khung that truoc chua xong luc len ke hoach)
#include "../src/nhip.hpp"
#include <cmath>
#include <cstdio>
#include <deque>
#include <random>
using namespace lsw_nhip;
struct Ev { int kind; double plan; float ts[3]; unsigned i, c; double tf; };
int main() {
  std::mt19937 rng(7);
  for (double sau : {0.0, 0.015, 0.030}) for (double fps : {30.0, 28.0, 25.0, 22.0, 20.0, 18.0, 15.0}) for (double jit : {0.0, 0.003}) for (unsigned c : {1u, 2u}) {
    if (c == 2 && fps > 20) continue;
    Model m; const double T = 1 / 59.97; double tv = 0.0123, t = 0.02, gpu = 0; std::normal_distribution<double> d(0, jit);
    const bool khoa = fps == 30.0 || fps == 20.0 || fps == 15.0;
    long k = 0; std::deque<Ev> q;
    auto xa = [&](double den) {
      for (;;) {
        const double a = q.empty() ? 1e9 : q.front().tf;
        if (std::min(a, tv) > den) break;
        if (tv <= a) { m.Vsync(tv + 0.0002); tv += T; }
        else { Ev e = q.front(); q.pop_front(); m.Done(e.kind, e.plan, e.ts, e.i, e.c, e.tf); }
      }
    };
    for (int i = 0; i < 3000; ++i) {
      if (i == 1500) m.st = {};
      double next = khoa ? 0.0123 + (++k) * std::round(60 / fps) * T + 0.004 : t + 1 / fps;
      t = next; const double now = t + std::fabs(d(rng));
      xa(now);
      float ts[3]; for (unsigned j = 0; j < c; ++j) ts[j] = float(j + 1) / (c + 1);
      m.Plan(now, c, ts);
      gpu = std::max(gpu, now + sau) + 0.018 + std::fabs(d(rng));
      Ev e{1, now, {m.ts_used[0], m.ts_used[1], m.ts_used[2]}, 0, c, 0};
      for (unsigned j = 0; j < c; ++j) { e.i = j; e.tf = gpu + j * 0.0005; q.push_back(e); }
      e.kind = 0; e.i = 0; e.tf = gpu + 0.002; q.push_back(e);
    }
    std::printf("sau %2.0f ms %4.0f fps nhieu %.0f ms x%u: chu ky %.2f nhip, lech moi %.2f ms, cu %.2f ms\n", sau * 1e3, fps, jit * 1e3, c + 1,
      m.st.period_sum / m.st.real, m.st.err_new / m.st.gen * m.T * 1e3, m.st.err_old / m.st.gen * m.T * 1e3);
  }
}

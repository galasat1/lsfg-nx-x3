// SPDX-License-Identifier: GPL-3.0-or-later
// nhip.cpp - tinh DUNG THOI DIEM noi suy theo luc anh hien tren man 60 Hz (Me 24/12/2026). Xem HUONG_DAN.md muc "Nhip".
// Goc 20 fps, x2: khung sinh hien o nhip 2, khung that o nhip 3 -> vi tri dung la 2/3, thuat toan cu luon ve 1/2 => giat.
// Khong giu khung lai nen KHONG them tre. Phan tinh (Model) khong dung libnx: thu tren PC bang test/thu_nhip.cpp.
#include "lsfg_switch.h"
#include "nhip.hpp"

#include <algorithm>
#include <cmath>

namespace lsw_nhip {
double Model::V(double t) const { return base + (t - phase) / T; }

void Model::Vsync(double t) {
  if (!locked) { locked = true; phase = t; base = 1000; last_vs = t; return; }
  const double k = std::round((t - phase) / T);
  if (k < 1) return;
  const double err = t - (phase + k * T);
  if (std::fabs(err) > 0.004) {  // may ngu / doi man: khoa lai
    if (++bad > 3) { base += k; phase = t; bad = 0; }
    return;
  }
  bad = 0;
  T = std::clamp(T + 0.05 * err / k, 1.0 / 60.6, 1.0 / 59.4);
  base += k;
  phase = phase + k * T + 0.3 * err;
  last_vs = t;
}

void Model::Plan(double now, uint32_t count, float* ts) {
  if (!count || count > 3) return;
  const double truoc = plan_t; plan_t = now; plan_count = count;
  for (uint32_t i = 0; i < count; ++i) ts_used[i] = ts[i];
  if (!locked || n_lag < 4 || last_real_v < 0) return;
  Ke& k = ke[++so % 8];
  k.t = now; k.so = so; k.a = now + lag;
  k.b = (n_ck >= 4 && so > so_xong && so - so_xong < 6) ? tf_truoc + ck * double(so - so_xong) : k.a;
  if (k.b < now) k.b = k.a;
  const bool b = n_ck >= 8 && sai_b < 0.8 * sai_a;
  ++dung; if (b) ++dung_b;
  const double x = V(b ? k.b : k.a);
  // khung that cua ke hoach truoc con trong hang doi -> lay cho du doan cua no
  double goc = last_real_v;
  if (pred_real_v >= 0 && done_plan < truoc && now - truoc < 0.25) goc = std::max({pred_real_v, last_real_v + 1, std::ceil(V(now))});
  const double ready = std::max(std::ceil(x), goc + 1);
  pred_real_v = ready + count;
  // sat ranh gioi nhip thi lay trung binh hai kha nang
  const double fr = ready - x;
  auto at = [&](double g, uint32_t i) { const double n = std::max(1.0, g - goc), N = n + count; return (n + i) / N; };
  for (uint32_t i = 0; i < count; ++i) {
    double t = at(ready, i);
    if (fr < 0.12) t = 0.5 * (t + at(ready + 1, i));
    else if (fr > 0.88) t = 0.5 * (t + at(ready - 1, i));
    t = std::round(t * 60.0) / 60.0;
    if (enabled) ts[i] = float(std::clamp(t, 0.1, 0.9));
    ts_used[i] = ts[i];
  }
}

// mot anh vua ve xong tren GPU luc tf (theo dung thu tu nop)
void Model::Done(int kind, double tplan, const float* used, uint32_t idx, uint32_t cnt, double tf) {
  if (!locked) return;
  double v = std::ceil(V(tf));
  if (last_v >= 0 && v < last_v + 1) v = last_v + 1;
  if (last_v >= 0 && v - last_v > 30) { last_real_v = -1; pend = 0; }
  last_v = v;
  if (kind == 2) return;  // anh lap lai / khong nhan: chi chiem cho tren man
  if (kind == 1) {
    if (idx == 0 && tplan > 0) {
      const double l = tf - tplan;
      for (const Ke& k : ke) if (k.t == tplan) {
        sai_a += (std::fabs(tf - k.a) - sai_a) * 0.1; sai_b += (std::fabs(tf - k.b) - sai_b) * 0.1;
        const uint32_t m = k.so - so_xong; const double d = m ? (tf - tf_truoc) / m : 0;
        if (tf_truoc > 0 && m == 1 && d > 0.015 && d < 0.2) { ck = n_ck ? ck + (d - ck) * 0.15 : d; if (n_ck < 1000) ++n_ck; }
        tf_truoc = tf; so_xong = k.so;
      }
      if (l > 0 && l < 0.2) { lag = n_lag ? lag + (l - lag) * 0.25 : l; if (n_lag < 1000) ++n_lag; }
    }
    if (pend < 3) { pend_v[pend] = v; pend_t[pend] = used[idx]; pend_u[pend] = float(idx + 1) / float(cnt + 1); ++pend; }
    return;
  }
  if (last_real_v >= 0) {
    const double N = v - last_real_v;
    if (N >= 1 && N < 12) {
      ++st.real; st.period_sum += N; ++st.hist[std::min(7, int(N))];
      for (uint32_t i = 0; i < pend; ++i) {
        const double ideal = (pend_v[i] - last_real_v) / N;
        st.err_new += std::fabs(pend_t[i] - ideal) * N; st.err_old += std::fabs(pend_u[i] - ideal) * N; ++st.gen;
      }
    }
  }
  pend = 0; last_real_v = v; done_plan = tplan;
}
}  // namespace lsw_nhip

// LSW_NHIP_TAT: port da tu thay cua so mac dinh (renut display_sync.cpp) -> chi giu ham rong
#if defined(__SWITCH__) && !defined(LSW_NHIP_TAT)
#include <switch.h>
#include <cstdio>
#include <cstring>
namespace {
lsw_nhip::Model g_m;
Mutex g_mu;
struct Anh { NvMultiFence f; double tplan; float ts[3]; uint8_t kind, idx, cnt; };
constexpr uint32_t O = 16;
Anh g_q[O]; uint32_t g_head, g_tail; CondVar g_cv;
uint8_t g_lab[O]; LswVe g_ve[O]; bool g_cove[O]; uint32_t g_lh, g_lt;  // nhan cho nop: 1 + idx = khung sinh, 0x80 = khung that
uint32_t g_cnt; int g_on; uint64_t g_drop;
double now_s() { return double(armTicksToNs(armGetSystemTick())) * 1e-9; }
ViDisplay g_vi; ViLayer g_lop; NWindow g_nw; bool g_co_vi;
Thread g_t1, g_t2; Event g_vs;
void VsLoop(void*) {
  int n = 0;
  for (;;) {
    if (R_FAILED(eventWait(&g_vs, 200000000ull))) continue;
    eventClear(&g_vs);
    const double t = now_s();
    mutexLock(&g_mu); g_m.Vsync(t); mutexUnlock(&g_mu);
    if (++n > 180) { svcSleepThread(200000000ll); eventClear(&g_vs); }  // da khoa pha: ~5 lan/giay la du
  }
}
void FenceLoop(void*) {
  for (;;) {
    mutexLock(&g_mu);
    while (g_head == g_tail) condvarWait(&g_cv, &g_mu);
    Anh a = g_q[g_head % O];
    mutexUnlock(&g_mu);
    if (a.f.num_fences) (void)nvMultiFenceWait(&a.f, 200000);
    const double tf = now_s();
    mutexLock(&g_mu); ++g_head; g_m.Done(a.kind, a.tplan, a.ts, a.idx, a.cnt, tf); mutexUnlock(&g_mu);
  }
}
}  // namespace

extern "C" {
// thay cua so mac dinh cua libnx: can ViDisplay de xin su kien vsync (mo display lan 2 bi tu choi)
NWindow* nwindowGetDefault(void) { return &g_nw; }
void __nx_win_init(void) {
  Result r = viInitialize(ViServiceType_Default);
  if (R_SUCCEEDED(r)) r = viOpenDefaultDisplay(&g_vi);
  if (R_SUCCEEDED(r)) r = viCreateLayer(&g_vi, &g_lop);
  if (R_SUCCEEDED(r)) r = viSetLayerScalingMode(&g_lop, ViScalingMode_FitToLayer);
  if (R_SUCCEEDED(r)) r = nwindowCreateFromLayer(&g_nw, &g_lop);
  if (R_FAILED(r)) diagAbortWithResult(MAKERESULT(Module_Libnx, LibnxError_BadGfxInit));
  nwindowSetDimensions(&g_nw, 1280, 720);
  g_co_vi = true;
}
void __nx_win_exit(void) {
  g_co_vi = false; g_on = 0;
  nwindowClose(&g_nw); viCloseLayer(&g_lop); viCloseDisplay(&g_vi); viExit();
}

int lsw_nhip_bat(void) {
  if (g_on) return g_on > 0;
  if (!g_co_vi || R_FAILED(viGetDisplayVsyncEvent(&g_vi, &g_vs))) { g_on = -1; return 0; }
  mutexInit(&g_mu); condvarInit(&g_cv);
  g_m.enabled = lsw_config()->nhip;
  if (R_FAILED(threadCreate(&g_t1, VsLoop, nullptr, nullptr, 0x4000, 0x26, -2)) || R_FAILED(threadStart(&g_t1)) ||
      R_FAILED(threadCreate(&g_t2, FenceLoop, nullptr, nullptr, 0x4000, 0x26, -2)) || R_FAILED(threadStart(&g_t2))) { g_on = -1; return 0; }
  g_on = 1;
  return 1;
}
void lsw_nhip_tinh(LswPlan* p) {
  if (g_on <= 0 || !p || !p->count) return;
  mutexLock(&g_mu); g_m.Plan(now_s(), p->count, p->timestamps); g_cnt = p->count; mutexUnlock(&g_mu);
}
void lsw_nhip_nhan(int sinh, uint32_t idx) {
  if (g_on <= 0) return;
  mutexLock(&g_mu);
  if (g_lt - g_lh < O) { g_cove[g_lt % O] = false; g_lab[g_lt++ % O] = sinh ? uint8_t(1 + idx) : 0x80; }
  mutexUnlock(&g_mu);
}
void lsw_nhip_chup(LswVe* v) {
  *v = {};
  if (g_on <= 0) return;
  mutexLock(&g_mu);
  v->tplan = g_m.plan_t; v->cnt = g_cnt;
  for (int i = 0; i < 3; ++i) v->ts[i] = g_m.ts_used[i];
  mutexUnlock(&g_mu);
}
void lsw_nhip_nhan_ve(int sinh, uint32_t idx, const LswVe* v) {
  if (g_on <= 0) return;
  mutexLock(&g_mu);
  if (g_lt - g_lh < O) { g_ve[g_lt % O] = *v; g_cove[g_lt % O] = true; g_lab[g_lt++ % O] = sinh ? uint8_t(1 + idx) : 0x80; }
  mutexUnlock(&g_mu);
}
void lsw_nhip_nop(const void* fence) {
  if (g_on <= 0) return;
  mutexLock(&g_mu);
  uint8_t l = 0;
  const LswVe* ve = nullptr;
  if (g_lh != g_lt) { if (g_cove[g_lh % O]) ve = &g_ve[g_lh % O]; l = g_lab[g_lh++ % O]; }
  if (g_tail - g_head < O) {
    Anh& a = g_q[g_tail % O];
    std::memset(&a, 0, sizeof a);
    if (fence) a.f = *static_cast<const NvMultiFence*>(fence);
    a.kind = l == 0 ? 2 : l == 0x80 ? 0 : 1; a.idx = a.kind == 1 ? uint8_t(l - 1) : 0; a.cnt = uint8_t(g_cnt); a.tplan = g_m.plan_t;
    for (int i = 0; i < 3; ++i) a.ts[i] = g_m.ts_used[i];
    if (ve) { a.tplan = ve->tplan; a.cnt = uint8_t(ve->cnt); for (int i = 0; i < 3; ++i) a.ts[i] = ve->ts[i]; }
    ++g_tail; condvarWakeOne(&g_cv);
  } else ++g_drop;
  mutexUnlock(&g_mu);
}
int lsw_nhip_bao(char* s, size_t n) {
  if (g_on <= 0) { std::snprintf(s, n, "nhip: khong bat duoc (%d)", g_on); return 0; }
  mutexLock(&g_mu);
  const lsw_nhip::Stats x = g_m.st; g_m.st = {}; const double T = g_m.T, lag = g_m.lag; const bool k = g_m.locked, e = g_m.enabled;
  mutexUnlock(&g_mu);
  const double g = x.gen ? double(x.gen) : 1.0;
  std::snprintf(s, n, "nhip%s: man %.2f Hz%s, tre GPU %.1f ms, chu ky that TB %.2f nhip [1:%u 2:%u 3:%u 4:%u 5+:%u] | lech vi tri khung sinh %.2f ms (cach cu %.2f ms)%s",
                e ? "" : " (TAT)", 1.0 / T, k ? "" : " CHUA KHOA", lag * 1e3, x.real ? x.period_sum / x.real : 0.0, x.hist[1], x.hist[2], x.hist[3], x.hist[4],
                x.hist[5] + x.hist[6] + x.hist[7], x.err_new / g * T * 1e3, x.err_old / g * T * 1e3, g_drop ? " BO" : "");
  return 1;
}
}
#else
extern "C" {
int lsw_nhip_bat(void) { return 0; }
void lsw_nhip_tinh(LswPlan*) {}
void lsw_nhip_nhan(int, uint32_t) {}
void lsw_nhip_nop(const void*) {}
void lsw_nhip_chup(LswVe* v) { *v = {}; }
void lsw_nhip_nhan_ve(int, uint32_t, const LswVe*) {}
int lsw_nhip_bao(char*, size_t) { return 0; }
}
#endif

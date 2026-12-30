/* dk_lsfg_bb.cpp -- LSFG cho Bloodborne (Me 28/12/2026), tu ports/des/dk_lsfg.cpp; thu vien lsfg_switch (GPL-3.0-or-later).
 * Game chep khung vao o rieng (dkl_begin / dkl_give); hang doi deko3d THU HAI + luong rieng lam LSFG va dua hinh.
 * Khac ban Demon's Souls: fps goc KHONG deu (15-20). Moi khung that: K = so nhip 60 Hz khung do chiem (doan theo EMA, cong don so du),
 * sinh N = min(multiplier - 1, K - 1) khung, vi tri i*K/(N+1) lam tron ve nhip -> thoi diem noi suy dung luc hien.
 * Bat: <port>/lsfg.ini enabled = 1, hoac cong tac thu BB_LSFG=2|3|4 (BB_LSFG_CAO=<chieu cao 360..720>, BB_LSFG_FLOW=2|4). Khong co: khong lam gi. */
#include "dk_lsfg_bb.h"
#include <lsfg_switch.h>
#include <switch.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <exception>
#define NOI(...) (std::fprintf(stderr, "[lsfg] " __VA_ARGS__), std::fputc('\n', stderr))
namespace {
constexpr uint32_t kScreens = 4, kSlots = 4, kChains = 3, kBlits = 10, kChainMem = 512u << 10, kBlitMem = 16u << 10;
constexpr uint32_t kInv = DkInvalidateFlags_Image | DkInvalidateFlags_L2Cache;
constexpr double NHIP = 1.0 / 60.0;
struct Slot { const DkImage *real = nullptr; DkFence ready{}, done{}; bool busy = false, fenced = false; double at = 0; };
struct Rec { DkCmdBuf cb = nullptr; uint32_t off = 0, size = 0; DkFence fence{}; bool used = false; };
DkDevice s_dev; DkQueue s_q; DkSwapchain s_sc; DkMemBlock s_screen_mem, s_cmd_mem, s_tg; DkImage s_screen[kScreens];
LswDk *s_gen; uint32_t s_w, s_h, s_n; Slot s_slot[kSlots]; Rec s_chain[kChains], s_blit[kBlits]; uint32_t s_chain_at, s_blit_at, s_draw, s_show;
Mutex s_mu; CondVar s_work, s_free; Thread s_thread; bool s_running, s_stop, s_broken, s_cut; uint64_t s_shown;
uint32_t s_c_real, s_c_gen, s_c_behind, s_c_cut; uint64_t s_c_at; double s_c_gpu; uint32_t s_c_gpun;
double s_truoc, s_ema, s_du; uint32_t s_tg_at; bool s_tg_co[kChains];
double now_s() { return double(armTicksToNs(armGetSystemTick())) * 1e-9; }

DkCmdBuf take(Rec *ring, uint32_t n, uint32_t &at) {
  Rec &r = ring[at]; at = (at + 1) % n; if (r.used) dkFenceWait(&r.fence, 2000000000ll);
  r.used = true; dkCmdBufClear(r.cb); dkCmdBufAddMemory(r.cb, s_cmd_mem, r.off, r.size); return r.cb;
}
void send(Rec *ring, uint32_t n, uint32_t at) { Rec &r = ring[(at + n - 1) % n]; dkQueueSubmitCommands(s_q, dkCmdBufFinishList(r.cb)); dkQueueSignalFence(s_q, &r.fence, false); }
void copy(DkCmdBuf c, const DkImage *from, uint32_t fw, uint32_t fh, const DkImage *to, uint32_t tw, uint32_t th) {
  DkImageView a, b; dkImageViewDefaults(&a, from); dkImageViewDefaults(&b, to);
  const DkImageRect ra = {0, 0, 0, fw, fh, 1}, rb = {0, 0, 0, tw, th, 1};
  dkCmdBufBlitImage(c, &a, &ra, &b, &rb, fw == tw && fh == th ? DkBlitFlag_FilterNearest : DkBlitFlag_FilterLinear, 0);
}
/* Moi luc chi giu mot anh man hinh: xin, chep, dua. nhip = so vsync anh nay giu tren man. */
void show(const DkImage *img, uint32_t w, uint32_t h, unsigned nhip) {
  const int i = dkQueueAcquireImage(s_q, s_sc); DkCmdBuf c = take(s_blit, kBlits, s_blit_at);
  dkCmdBufBarrier(c, DkBarrier_Full, kInv); copy(c, img, w, h, &s_screen[i], s_w, s_h); dkCmdBufBarrier(c, DkBarrier_Full, kInv);
  send(s_blit, kBlits, s_blit_at); dkSwapchainSetSwapInterval(s_sc, std::clamp(nhip, 1u, 4u)); dkQueuePresentImage(s_q, s_sc, i);
}
/* K nhip + N khung sinh cho khoang tu khung that truoc toi khung nay; tra N, vi[] = nhip thu may (1..K-1) */
uint32_t chia(double at, uint32_t &K, uint32_t vi[3], bool &moi) {
  const double d = s_truoc > 0 ? at - s_truoc : 0; s_truoc = at; moi = d <= 0 || d > 0.25;
  if (moi) { s_ema = 0; s_du = 0; K = 1; return 0; }
  s_ema = s_ema > 0 && d < 2 * s_ema ? s_ema + 0.15 * (d - s_ema) : d;
  const double tho = s_ema / NHIP, k = tho + s_du; K = (uint32_t)std::clamp(std::floor(k), 1.0, 12.0); s_du = std::clamp(k - K, 0.0, 1.0);
  if (std::fabs(tho - 3.0) < 0.08) { K = 3; s_du = 0; } /* va_khoa20: goc 20 deu -> dung 3 nhip, khong nhay 2-3-4 */
  const uint32_t cap = std::max(1u, lsw_generated_capacity()), N = std::min({cap, K - 1, 3u});
  for (uint32_t i = 0; i < N; ++i) vi[i] = std::clamp<uint32_t>((uint32_t)std::lround(double(i + 1) * K / (N + 1)), i ? vi[i - 1] + 1 : 1, K - (N - i));
  return N;
}
/* Chuoi LSFG tren khung that cua o; true = khung sinh dung duoc */
bool chain(const Slot &o, uint32_t K, uint32_t N, const uint32_t *vi, bool moi) {
  if (s_broken || !s_gen) return false;
  if (moi || s_cut) { lsw_dk_reset(s_gen); ++s_c_cut; } s_cut = false;
  float ts[3]; const uint32_t cap = lsw_dk_generated_count(s_gen);
  for (uint32_t i = 0; i < 3; ++i) ts[i] = i < N ? float(vi[i]) / float(K) : float(i + 1) / float(cap + 1);
  lsw_dk_timestamps(s_gen, ts, std::min(cap, 3u));
  const uint32_t o_ = s_chain_at; DkCmdBuf c = take(s_chain, kChains, s_chain_at);
  if (s_tg) { volatile uint64_t *p = (volatile uint64_t *)((char *)dkMemBlockGetCpuAddr(s_tg) + o_ * 64); if (s_tg_co[o_] && p[3] > p[1]) { const double ms = dkTimestampToNs(p[3] - p[1]) / 1e6; if (ms < 100) { s_c_gpu += ms; ++s_c_gpun; } } dkCmdBufReportCounter(c, DkCounter_Timestamp, dkMemBlockGetGpuAddr(s_tg) + o_ * 64); s_tg_co[o_] = true; }
  dkCmdBufBarrier(c, DkBarrier_Full, kInv); copy(c, o.real, s_w, s_h, lsw_dk_input(s_gen), lsw_dk_width(s_gen), lsw_dk_height(s_gen)); dkCmdBufBarrier(c, DkBarrier_Full, kInv);
  bool ok = true;
  try { lsw_dk_record(s_gen, c); } catch (const std::exception &e) { NOI("tat, chuoi hong: %s", e.what()); s_broken = true; ok = false; }
  dkCmdBufBarrier(c, DkBarrier_Full, kInv | DkInvalidateFlags_Shader | DkInvalidateFlags_Descriptors);
  if (s_tg) dkCmdBufReportCounter(c, DkCounter_Timestamp, dkMemBlockGetGpuAddr(s_tg) + o_ * 64 + 16);
  if (!ok) { dkCmdBufClear(c); dkCmdBufAddMemory(c, s_cmd_mem, s_chain[o_].off, kChainMem); s_tg_co[o_] = false; }
  send(s_chain, kChains, s_chain_at); return ok && lsw_dk_ready(s_gen);
}
void report() {
  const uint64_t t = armGetSystemTick(); if (!s_c_at) s_c_at = t; const double s = double(armTicksToNs(t - s_c_at)) * 1e-9; if (s < 10.0) return;
  NOI("%.1f s: that %.1f fps, sinh %u, khong kip %u, cat %u -> HIEN THI %.1f fps | chuoi GPU %.2f ms%s", s, s_c_real / s, s_c_gen, s_c_behind, s_c_cut, (s_c_real + s_c_gen) / s, s_c_gpun ? s_c_gpu / s_c_gpun : 0.0, dkQueueIsInErrorState(s_q) ? " ; HANG DOI GPU HONG" : "");
  s_c_real = s_c_gen = s_c_behind = s_c_cut = s_c_gpun = 0; s_c_gpu = 0; s_c_at = t;
}
void loop(void *) {
  for (;;) {
    mutexLock(&s_mu); while (!s_stop && !s_slot[s_show].busy) condvarWait(&s_work, &s_mu);
    if (!s_slot[s_show].busy) { mutexUnlock(&s_mu); return; }
    Slot &o = s_slot[s_show]; const bool behind = s_slot[(s_show + 1) % s_n].busy; mutexUnlock(&s_mu);
    dkQueueWaitFence(s_q, &o.ready);
    uint32_t K = 1, vi[3] = {}; bool moi = false; const uint32_t N = chia(o.at, K, vi, moi); const bool co = chain(o, K, N, vi, moi) && N && !behind;
    if (co) for (uint32_t i = 0; i < N; ++i) { show(lsw_dk_generated(s_gen, i), lsw_dk_width(s_gen), lsw_dk_height(s_gen), (i + 1 < N ? vi[i + 1] : K) - vi[i]); __atomic_add_fetch(&s_shown, 1, __ATOMIC_RELAXED); ++s_c_gen; }
    show(o.real, s_w, s_h, co ? vi[0] : 1); dkQueueSignalFence(s_q, &o.done, true); dkQueueFlush(s_q);
    ++s_c_real; if (behind) { ++s_c_behind; s_du = 0; }
    mutexLock(&s_mu); o.busy = false; o.fenced = true; s_show = (s_show + 1) % s_n; condvarWakeAll(&s_free); mutexUnlock(&s_mu); report();
  }
}
DkMemBlock block(uint32_t size, uint32_t flags) { DkMemBlockMaker m; dkMemBlockMakerDefaults(&m, s_dev, (size + DK_MEMBLOCK_ALIGNMENT - 1) & ~uint32_t(DK_MEMBLOCK_ALIGNMENT - 1)); m.flags = flags; return dkMemBlockCreate(&m); }
void teardown() {
  if (s_q) dkQueueWaitIdle(s_q); if (s_sc) dkSwapchainDestroy(s_sc); s_sc = nullptr;
  for (Rec &r : s_chain) { if (r.cb) dkCmdBufDestroy(r.cb); r = Rec{}; } for (Rec &r : s_blit) { if (r.cb) dkCmdBufDestroy(r.cb); r = Rec{}; }
  if (s_gen) lsw_dk_destroy(s_gen); s_gen = nullptr; if (s_q) dkQueueDestroy(s_q); s_q = nullptr;
  if (s_screen_mem) dkMemBlockDestroy(s_screen_mem); if (s_cmd_mem) dkMemBlockDestroy(s_cmd_mem); if (s_tg) dkMemBlockDestroy(s_tg); s_screen_mem = s_cmd_mem = s_tg = nullptr;
}
}  // namespace

int dkl_wanted(void) {
  static int on = -1;
  if (on < 0) {
    lsw_set_log([](int l, const char *m) { NOI("%s%s", l == 0 ? "LOI " : "", m); }); lsw_set_port_folder("sdmc:/switch/test-bloodborne");
    const char *ini = "sdmc:/switch/test-bloodborne/lsfg.ini", *thu = "sdmc:/switch/test-bloodborne/dev/lsfg_thu.ini";
    if (const char *e = std::getenv("BB_LSFG")) { if (*e == '0') { on = 0; return 0; } const char *h = std::getenv("BB_LSFG_CAO"), *fl = std::getenv("BB_LSFG_FLOW"); if (FILE *f = std::fopen(thu, "w")) { std::fprintf(f, "enabled = 1\nmode = fixed\nmultiplier = %d\nflow = %s\nperformance = 1\nheight_handheld = %s\n", std::atoi(e), fl ? fl : "4", h ? h : "540"); std::fclose(f); ini = thu; } }
    on = lsw_load_config(ini) == 0 && lsw_config()->enabled ? 1 : 0; NOI("%s (%s)", on ? "BAT" : "tat: khong co lsfg.ini hoac enabled = 0", ini);
  }
  return on;
}
int dkl_start(DkDevice dev, uint32_t w, uint32_t h, DkImage const *const *real, uint32_t n) {
  if (!dkl_wanted() || s_running || n < 2 || n > kSlots) return 0;
  s_dev = dev; s_w = w; s_h = h; s_n = n; char err[256] = {}; s_gen = lsw_dk_create(dev, w, h, err, sizeof err);
  if (!s_gen) { NOI("tat, choi nhu thuong: %s", err); return 0; }
  DkQueueMaker qm; dkQueueMakerDefaults(&qm, dev); qm.flags = DkQueueFlags_Graphics | DkQueueFlags_Compute | DkQueueFlags_HighPrio | DkQueueFlags_DisableZcull;
  qm.commandMemorySize = 256u << 10; qm.flushThreshold = 64u << 10; qm.perWarpScratchMemorySize = 64u << 10; qm.maxConcurrentComputeJobs = 1024; s_q = dkQueueCreate(&qm);
  DkImageLayoutMaker lm; dkImageLayoutMakerDefaults(&lm, dev); lm.flags = DkImageFlags_UsageRender | DkImageFlags_UsagePresent | DkImageFlags_Usage2DEngine; lm.format = DkImageFormat_RGBA8_Unorm; lm.dimensions[0] = w; lm.dimensions[1] = h;
  DkImageLayout l; dkImageLayoutInitialize(&l, &lm); const uint32_t align = dkImageLayoutGetAlignment(&l), size = uint32_t((dkImageLayoutGetSize(&l) + align - 1) / align * align);
  s_screen_mem = block(size * kScreens, DkMemBlockFlags_GpuCached | DkMemBlockFlags_Image); s_cmd_mem = block(kChains * kChainMem + kBlits * kBlitMem, DkMemBlockFlags_CpuUncached | DkMemBlockFlags_GpuCached); s_tg = block(4096, DkMemBlockFlags_CpuUncached | DkMemBlockFlags_GpuCached);
  if (s_q && s_screen_mem && s_cmd_mem) {
    DkImage const *list[kScreens]; for (uint32_t i = 0; i < kScreens; i++) { dkImageInitialize(&s_screen[i], &l, s_screen_mem, i * size); list[i] = &s_screen[i]; }
    DkSwapchainMaker sm; dkSwapchainMakerDefaults(&sm, dev, nwindowGetDefault(), list, kScreens); s_sc = dkSwapchainCreate(&sm);
  }
  bool ok = s_sc != nullptr; uint32_t off = 0;
  const auto make = [&](Rec &r, uint32_t bytes) { DkCmdBufMaker cm; dkCmdBufMakerDefaults(&cm, dev); r.cb = dkCmdBufCreate(&cm); r.off = off; r.size = bytes; off += bytes; ok = ok && r.cb; };
  for (Rec &r : s_chain) make(r, kChainMem); for (Rec &r : s_blit) make(r, kBlitMem);
  s_chain_at = s_blit_at = s_draw = s_show = 0; for (uint32_t i = 0; i < kSlots; i++) { s_slot[i] = Slot{}; if (i < n) s_slot[i].real = real[i]; }
  s_stop = false; s_cut = true; mutexInit(&s_mu); condvarInit(&s_work); condvarInit(&s_free); Result rc = 0;
  if (ok) { rc = threadCreate(&s_thread, loop, nullptr, nullptr, 0x20000, 42, -2); if (R_SUCCEEDED(rc)) { if (R_FAILED(svcSetThreadCoreMask(s_thread.handle, -1, 0xF))) svcSetThreadCoreMask(s_thread.handle, -1, 0x7); rc = threadStart(&s_thread); if (R_FAILED(rc)) threadClose(&s_thread); } }
  if (!ok || R_FAILED(rc)) { NOI("tat, khong du bo nho hoac luong (0x%x)", (unsigned)rc); teardown(); return 0; }
  s_running = true; NOI("san sang: khung sinh %ux%u toi da %u, man %ux%u, %u o", lsw_dk_width(s_gen), lsw_dk_height(s_gen), lsw_dk_generated_count(s_gen), w, h, n); return 1;
}
uint32_t dkl_begin(DkQueue game) {
  Slot &o = s_slot[s_draw]; mutexLock(&s_mu); while (o.busy) condvarWait(&s_free, &s_mu); const bool fenced = o.fenced; mutexUnlock(&s_mu);
  if (fenced) dkQueueWaitFence(game, &o.done); return s_draw;
}
void dkl_give(DkQueue game, uint32_t slot) {
  Slot &o = s_slot[slot]; dkQueueSignalFence(game, &o.ready, true); dkQueueFlush(game); o.at = now_s();
  mutexLock(&s_mu); o.busy = true; s_draw = (slot + 1) % s_n; condvarWakeAll(&s_work); mutexUnlock(&s_mu);
}
unsigned long long dkl_shown(void) { return __atomic_load_n(&s_shown, __ATOMIC_RELAXED); }

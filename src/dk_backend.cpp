// SPDX-License-Identifier: GPL-3.0-or-later
// Nhanh deko3d: FrameGen lay tu renut base (dk_framegen_gen.inc, tu dong tao) + C API.
#include "lsfg_switch.h"
#include "lsw_internal.hpp"
#include "lsfg_order.h"
#include "lsfg_light.h"

#include <deko3d.h>
#include <lsfg/backend/binding.hpp>
#include <lsfg/backend/cache_load.hpp>
#include <lsfg/backend/layout.hpp>
#include <lsfg/backend/schedule.hpp>
#include <lsfg/common/cache_format.hpp>
#include <lsfg/common/cache_store.hpp>
#include <lsfg/common/dksh.hpp>
#include <lsfg/common/error.hpp>
#include <lsfg/common/image_graph.hpp>
#include <lsfg/common/shader_set.hpp>
#include <switch.h>
#include <sys/stat.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <memory>
#include <span>
#include <stdexcept>
#include <string>
#include <vector>

#include "nhe_dksh.inc"
#include "dk_framegen_gen.inc"

struct LswDk {
  std::unique_ptr<lsw_dk::FrameGen> gen;
  bool ready = false;
};

extern "C" {

LswDk *lsw_dk_create(DkDevice dev, uint32_t display_w, uint32_t display_h, char *err, size_t err_len) {
  const LswConfig &c = lsw_cfg();
  if (!c.enabled) { if (err && err_len) std::snprintf(err, err_len, "LSFG tat trong lsfg.ini"); return nullptr; }
  try {
    uint32_t gh = lsw_dk::GeneratorMaxHeight();
    if (gh > display_h) gh = display_h;
    uint32_t gw = (uint32_t)((uint64_t)display_w * gh / std::max<uint32_t>(display_h, 1)) & ~1u;
    auto *g = new LswDk;
    g->gen = std::make_unique<lsw_dk::FrameGen>(dev, gw, gh, c.flow, c.performance,
                                                std::max<uint32_t>(1, lsw_generated_capacity()));
    REXLOG_INFO("[lsfg_switch] deko3d san sang {}x{}", gw, gh);
    return g;
  } catch (const std::exception &e) {
    if (err && err_len) std::snprintf(err, err_len, "%s", e.what());
    REXLOG_ERROR("[lsfg_switch] deko3d khong tao duoc: {}", e.what());
    return nullptr;
  }
}
void lsw_dk_destroy(LswDk *g) { delete g; }
uint32_t lsw_dk_width(const LswDk *g) { return g ? g->gen->width() : 0; }
uint32_t lsw_dk_height(const LswDk *g) { return g ? g->gen->height() : 0; }
const DkImage *lsw_dk_input(LswDk *g) { return g ? &g->gen->Input() : nullptr; }
void lsw_dk_record(LswDk *g, DkCmdBuf cmd) {
  if (!g) return;
  lsw_dk::FrameGen::Options opt;
  opt.waves = g->gen->HasWaves();
  const uint32_t phase = g->gen->Phase();
  g->gen->Begin(cmd);
  g->gen->Dispatches(cmd, phase, opt);
  g->gen->End(cmd);
  g->ready = g->gen->Advance();
}
void lsw_dk_timestamps(LswDk *g, const float *ts, uint32_t n) { if (g && ts) g->gen->Timestamps(ts, n); }
bool lsw_dk_ready(const LswDk *g) { return g && g->ready; }
const DkImage *lsw_dk_generated(LswDk *g, uint32_t i) {
  return (g && i < g->gen->GeneratedCount()) ? &g->gen->Generated(i) : nullptr;
}
uint32_t lsw_dk_generated_count(const LswDk *g) { return g ? g->gen->GeneratedCount() : 0; }
void lsw_dk_reset(LswDk *g) { if (g) { g->gen->Reset(); g->ready = false; } }

}  // extern "C"

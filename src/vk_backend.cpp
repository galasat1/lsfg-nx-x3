// SPDX-License-Identifier: GPL-3.0-or-later
// Nhanh Vulkan: lsfg_bridge cua NetherSX2_nx (lsfg-vk Horizon) + bo dieu nhip chung.
#include "lsfg_switch.h"
#include "lsw_internal.hpp"
#include "lsfg_bridge.h"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <ctime>

namespace {
double now_sec() {
  timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return double(ts.tv_sec) + double(ts.tv_nsec) * 1e-9;
}
}  // namespace

static std::atomic<uint64_t> g_lsw_extra{0};  // tong so khung LSFG da hien (cho bo dem FPS cua port)
// Thong ke cho log cua port (lsw_vk_stats)
static std::atomic<uint64_t> g_st_calls{0}, g_st_pass{0}, g_st_gen_ok{0}, g_st_fallback{0};

struct LswVk {
  LsfgNxRuntime *rt = nullptr;
  bool generated_last = false;
};

extern "C" {
uint64_t lsw_extra_presented(void) { return g_lsw_extra.load(std::memory_order_relaxed); }
void lsw_vk_stats(LswVkStats *s) {
  if (!s) return;
  s->calls = g_st_calls.load(std::memory_order_relaxed);
  s->passthrough = g_st_pass.load(std::memory_order_relaxed);
  s->generated_ok = g_st_gen_ok.load(std::memory_order_relaxed);
  s->extra_shown = g_lsw_extra.load(std::memory_order_relaxed);
  s->fallback = g_st_fallback.load(std::memory_order_relaxed);
}


LswVk *lsw_vk_create(const LswVkCreateInfo *in) {
  const LswConfig &c = lsw_cfg();
  if (!c.enabled || !in) return nullptr;
  FILE *f = std::fopen(c.dll_path, "rb");
  if (!f) { REXLOG_WARN("[lsfg_switch] khong thay {}", c.dll_path); return nullptr; }
  std::fclose(f);
  LsfgNxCreateInfo info{};
  info.instance = in->instance;
  info.physical_device = in->physical_device;
  info.device = in->device;
  info.queue = in->queue;
  info.queue_family_index = in->queue_family_index;
  info.get_instance_proc_addr = in->get_instance_proc_addr;
  info.swapchain = in->swapchain;
  info.extent = in->extent;
  info.swapchain_images = in->swapchain_images;
  info.swapchain_image_count = in->swapchain_image_count;
  info.shader_dll_path = c.dll_path;
  info.pipeline_cache_path = c.vk_pipeline_cache;
  info.flow_scale = c.flow >= 4 ? 0.25f : 0.5f;
  info.performance_mode = c.performance;
  info.max_generated_frames = std::max<uint32_t>(1, lsw_generated_capacity());
  info.allow_fp16 = false;  // Switch 1 (Maxwell): khong FP16
  LsfgNxRuntime *rt = lsfg_nx_create(&info);
  if (!rt) { REXLOG_ERROR("[lsfg_switch] lsfg_nx_create that bai"); return nullptr; }
  auto *v = new LswVk;
  v->rt = rt;
  REXLOG_INFO("[lsfg_switch] bo tinh nhip: {}", lsw_nhip_bat());
  REXLOG_INFO("[lsfg_switch] vulkan san sang {}x{}", in->extent.width, in->extent.height);
  return v;
}

// SHD_LSW_KHOA
void lsw_vk_set_queue_lock(LswLockFn lock, LswLockFn unlock, void *user) { lsfg_nx_set_queue_lock(lock, unlock, user); }
void lsw_vk_timing(uint64_t ns_out[4]) { lsfg_nx_timing(ns_out); }

void lsw_vk_destroy(LswVk *v) {
  if (!v) return;
  lsfg_nx_destroy(v->rt);
  delete v;
}

VkResult lsw_vk_present(LswVk *v, VkQueue queue, const VkPresentInfoKHR *info, PFN_vkQueuePresentKHR present_fn) {
  if (!v || !info || info->swapchainCount != 1) return present_fn(queue, info);
  g_st_calls.fetch_add(1, std::memory_order_relaxed);
  LswPlan plan = lsw_schedule(now_sec(), true, true);
  if (!plan.update_history || plan.passthrough) {
    v->generated_last = false;
    g_st_pass.fetch_add(1, std::memory_order_relaxed);
    return present_fn(queue, info);
  }
  lsw_nhip_tinh(&plan);
  if (plan.reset_history || !v->generated_last) lsfg_nx_reset_history(v->rt);
  uint32_t shown = 0;
  VkResult res = VK_SUCCESS;
  if (lsfg_nx_present(v->rt, queue, info, plan.timestamps, plan.count, &shown, &res)) {
    v->generated_last = plan.count > 0;
    g_lsw_extra.fetch_add(shown, std::memory_order_relaxed);
    g_st_gen_ok.fetch_add(1, std::memory_order_relaxed);
    return res;
  }
  v->generated_last = false;
  g_st_fallback.fetch_add(1, std::memory_order_relaxed);
  return present_fn(queue, info);
}

}  // extern "C"

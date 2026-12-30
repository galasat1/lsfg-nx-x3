// SPDX-License-Identifier: GPL-3.0-or-later
// lsfg_switch: cau hinh (ini), log, bo dieu nhip dung chung (SwitchLSFGScheduler cua NetherSX2_nx).
#include "lsfg_switch.h"
#include "lsw_internal.hpp"
#include "SwitchLSFGScheduler.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>

namespace {
LswConfig g_cfg;
bool g_cfg_init = false;
bool g_docked = false;
LswLogFn g_log = nullptr;
SwitchLSFGScheduler g_sched;
std::mutex g_mu;

void copy(char *dst, size_t n, const std::string &s) {
  std::snprintf(dst, n, "%s", s.c_str());
}
std::string trim(std::string s) {
  while (!s.empty() && std::isspace((unsigned char)s.back())) s.pop_back();
  size_t i = 0;
  while (i < s.size() && std::isspace((unsigned char)s[i])) ++i;
  return s.substr(i);
}
void defaults() {
  std::memset(&g_cfg, 0, sizeof(g_cfg));
  g_cfg.enabled = false;
  g_cfg.mode = LSW_MODE_FIXED;
  g_cfg.base_fps = 0;
  g_cfg.multiplier = 2;
  g_cfg.target_fps = 0;
  g_cfg.flow = 4;
  g_cfg.performance = true;
  g_cfg.nhip = true;  // LSW_NHIP
  g_cfg.nhe = g_cfg.dot = true;
  copy(g_cfg.shared_folder, sizeof g_cfg.shared_folder, "sdmc:/config/lsfg");
  g_cfg_init = true;
}
void derive() {
  std::string f = g_cfg.shared_folder;
  while (!f.empty() && (f.back() == '/' || f.back() == '\\')) f.pop_back();
  copy(g_cfg.shared_folder, sizeof g_cfg.shared_folder, f);
  if (!g_cfg.dll_path[0]) copy(g_cfg.dll_path, sizeof g_cfg.dll_path, f + "/Lossless.dll");
  if (!g_cfg.vk_pipeline_cache[0])
    copy(g_cfg.vk_pipeline_cache, sizeof g_cfg.vk_pipeline_cache, f + "/Cache/vk-pipeline-cache.bin");
  g_cfg.multiplier = std::clamp<uint32_t>(g_cfg.multiplier, 2, 4);
  if (g_cfg.target_fps) g_cfg.target_fps = std::clamp<uint32_t>(g_cfg.target_fps, 40, 60);  // Switch 1: 60 Hz
  g_cfg.flow = g_cfg.flow >= 3 ? 4u : 2u;  // Switch 1: 1/2 hoac 1/4
  if (g_cfg.base_fps != 20 && g_cfg.base_fps != 25 && g_cfg.base_fps != 30) g_cfg.base_fps = 0;
  SwitchLSFGSchedulerConfig sc;
  sc.mode = g_cfg.mode == LSW_MODE_ADAPTIVE ? SwitchLSFGMode::Adaptive : SwitchLSFGMode::Fixed;
  sc.multiplier = g_cfg.multiplier;
  sc.targetFps = g_cfg.target_fps;
  sc.displayRefreshHz = 60;
  g_sched.Configure(sc);
  g_sched.Reset();
}
bool truthy(const std::string &v) { return v == "1" || v == "on" || v == "true" || v == "yes"; }
}  // namespace

const LswConfig &lsw_cfg() {
  if (!g_cfg_init) { defaults(); derive(); }
  return g_cfg;
}
bool lsw_docked() { return g_docked; }
void lsw_logf_str(int level, const std::string &msg) {
  if (g_log) g_log(level, msg.c_str());
  else std::fprintf(stderr, "[lsfg_switch] %s\n", msg.c_str());
}

extern "C" {

int lsw_load_config(const char *ini_path) {
  std::lock_guard<std::mutex> lk(g_mu);
  std::string keep_port = g_cfg_init ? g_cfg.port_folder : "";
  defaults();
  copy(g_cfg.port_folder, sizeof g_cfg.port_folder, keep_port);
  const char *path = ini_path ? ini_path : "sdmc:/config/lsfg/lsfg.ini";
  FILE *f = std::fopen(path, "r");
  if (!f) { derive(); return -1; }
  char line[512];
  while (std::fgets(line, sizeof line, f)) {
    std::string s = trim(line);
    if (s.empty() || s[0] == '#' || s[0] == ';' || s[0] == '[') continue;
    size_t eq = s.find('=');
    if (eq == std::string::npos) continue;
    std::string k = trim(s.substr(0, eq)), v = trim(s.substr(eq + 1));
    for (auto &c : k) c = (char)std::tolower((unsigned char)c);
    if (k == "enabled") g_cfg.enabled = truthy(v);
    else if (k == "mode") g_cfg.mode = (v == "adaptive") ? LSW_MODE_ADAPTIVE : LSW_MODE_FIXED;
    else if (k == "base_fps") g_cfg.base_fps = (uint32_t)std::strtoul(v.c_str(), nullptr, 10);
    else if (k == "multiplier") g_cfg.multiplier = (uint32_t)std::strtoul(v.c_str(), nullptr, 10);
    else if (k == "target_fps") g_cfg.target_fps = (uint32_t)std::strtoul(v.c_str(), nullptr, 10);
    else if (k == "flow") g_cfg.flow = (uint32_t)std::strtoul(v.c_str(), nullptr, 10);
    else if (k == "performance") g_cfg.performance = truthy(v);
    else if (k == "nhip") g_cfg.nhip = truthy(v);
    else if (k == "nhe") g_cfg.nhe = truthy(v);
    else if (k == "dot") g_cfg.dot = truthy(v);
    else if (k == "height_handheld") g_cfg.height_handheld = std::atoi(v.c_str());
    else if (k == "height_docked") g_cfg.height_docked = std::atoi(v.c_str());
    else if (k == "folder") copy(g_cfg.shared_folder, sizeof g_cfg.shared_folder, v);
    else if (k == "dll") copy(g_cfg.dll_path, sizeof g_cfg.dll_path, v);
    else if (k == "vk_cache") copy(g_cfg.vk_pipeline_cache, sizeof g_cfg.vk_pipeline_cache, v);
  }
  std::fclose(f);
  derive();
  return 0;
}

const LswConfig *lsw_config(void) { return &lsw_cfg(); }
void lsw_set_port_folder(const char *folder) {
  lsw_cfg();
  copy(g_cfg.port_folder, sizeof g_cfg.port_folder, folder ? folder : "");
}
void lsw_set_docked(bool docked) { g_docked = docked; }
void lsw_set_log(LswLogFn fn) { g_log = fn; }

LswPlan lsw_schedule(double now_sec, bool active, bool new_real_frame) {
  lsw_cfg();
  SwitchLSFGFramePlan p = g_sched.Evaluate(now_sec, active && g_cfg.enabled, new_real_frame, 0u, false);
  LswPlan out{};
  out.count = std::min<uint32_t>(p.count, 3);
  for (uint32_t i = 0; i < 3; ++i) out.timestamps[i] = p.timestamps[i];
  out.reset_history = p.resetHistory;
  out.update_history = p.updateHistory;
  out.passthrough = p.highRatePassthrough;
  return out;
}
uint32_t lsw_generated_capacity(void) {
  lsw_cfg();
  SwitchLSFGSchedulerConfig sc;
  sc.mode = g_cfg.mode == LSW_MODE_ADAPTIVE ? SwitchLSFGMode::Adaptive : SwitchLSFGMode::Fixed;
  sc.multiplier = g_cfg.multiplier;
  sc.targetFps = g_cfg.target_fps;
  sc.displayRefreshHz = 60;
  return SwitchLSFGScheduler::RequiredGeneratedCapacity(sc);
}

}  // extern "C"

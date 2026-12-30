// Thu link: goi moi ham C cua lsfg_switch de bat thieu ky hieu. Khong chay tren may.
#include "lsfg_switch.h"
#include <cstdio>
#include <switch.h>

extern "C" void *eglGetProcAddress(const char *) { return nullptr; }  // EGL cua port
extern "C" PFN_vkVoidFunction vkGetInstanceProcAddr(VkInstance, const char *) { return nullptr; }  // loader NVK cua port

int main() {
  lsw_set_port_folder("sdmc:/switch/test");
  lsw_load_config(nullptr);
  LswPlan p = lsw_schedule(0.0, true, true);
  std::printf("cap %u count %u\n", lsw_generated_capacity(), p.count);
  char err[128];
  LswDk *dk = lsw_dk_create(nullptr, 1280, 720, err, sizeof err);
  if (dk) { lsw_dk_record(dk, nullptr); lsw_dk_generated(dk, 0); lsw_dk_input(dk); lsw_dk_reset(dk); lsw_dk_destroy(dk); }
  LswVk *vk = lsw_vk_create(nullptr);
  lsw_vk_present(vk, nullptr, nullptr, nullptr);
  lsw_vk_destroy(vk);
  LswGl *gl = lsw_gl_create(1280, 720, err, sizeof err);
  if (gl) { lsw_gl_input_texture(gl); lsw_gl_run(gl); lsw_gl_ready(gl); lsw_gl_generated_texture(gl, 0); lsw_gl_reset(gl); lsw_gl_destroy(gl); }
  return 0;
}

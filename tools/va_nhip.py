"""va_nhip.py - gan bo tinh nhip (src/nhip.cpp) vao lsfg_switch: header, common, GL, Vulkan, deko3d, CMake. Chay 1 lan (24/12/2026)."""
import os, shutil, sys
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
def va(p, cap):
    p = os.path.join(R, p); s = open(p, encoding='utf-8', newline='').read(); crlf = '\r\n' in s; s = s.replace('\r\n', '\n')
    if 'lsw_nhip' in s or 'LSW_NHIP' in s: print('da va', p); return
    for a, b in cap:
        assert s.count(a) == 1, (p, s.count(a), a[:70]); s = s.replace(a, b)
    shutil.copy(p, p + '.bak-20261224a'); open(p, 'w', encoding='utf-8', newline='').write(s.replace('\n', '\r\n') if crlf else s); print('OK', p)
va('include/lsfg_switch.h', [
 ('  char shared_folder[256];', '  bool nhip;               /* LSW_NHIP: nhip = 1 (mac dinh) ve khung sinh dung vi tri no hien tren man 60 Hz | 0 = chia deu kieu cu */\n  char shared_folder[256];'),
 ('uint32_t lsw_generated_capacity(void); /*', '''/* ---------------- Nhip (nhip.cpp, 24/12/2026) ----------------
 * bat 1 lan sau khi co cua so. Moi khung that: lsw_nhip_tinh(&plan) truoc khi chay chain (sua plan.timestamps);
 * ngay truoc MOI lan nop anh (swap / vkQueuePresentKHR): lsw_nhip_nhan(1, i) cho khung sinh i, lsw_nhip_nhan(0, 0) cho khung that;
 * trong wrap nwindowQueueBuffer cua port: lsw_nhip_nop(fence). Nhanh Vulkan tu lam 3 viec dau. bao = 1 dong log, xoa bo dem. */
int lsw_nhip_bat(void);
void lsw_nhip_tinh(LswPlan *p);
void lsw_nhip_nhan(int sinh, uint32_t idx);
void lsw_nhip_nop(const void *fence);
int lsw_nhip_bao(char *s, size_t n);
uint32_t lsw_generated_capacity(void); /*'''),
 ('unsigned lsw_gl_generated_texture(LswGl *g, uint32_t i);', 'unsigned lsw_gl_generated_texture(LswGl *g, uint32_t i);\nvoid lsw_gl_timestamps(LswGl *g, const float *ts, uint32_t n); /* goi truoc lsw_gl_run */'),
 ('bool lsw_dk_ready(const LswDk *g); ', 'void lsw_dk_timestamps(LswDk *g, const float *ts, uint32_t n); /* goi truoc lsw_dk_record */\nbool lsw_dk_ready(const LswDk *g); '),
])
va('src/common.cpp', [
 ('  g_cfg.performance = true;\n', '  g_cfg.performance = true;\n  g_cfg.nhip = true;  // LSW_NHIP\n'),
 ('    else if (k == "height_handheld")', '    else if (k == "nhip") g_cfg.nhip = truthy(v);\n    else if (k == "height_handheld")'),
])
va('src/gl_backend.cpp', [
 ('  F(void, glBindBufferRange,', '  F(void, glBufferSubData, GLenum, GLintptr, GLsizeiptr, const void *)  // LSW_NHIP\n  F(void, glBindBufferRange,'),
 ('L(glBufferData) L(glBindBufferRange)', 'L(glBufferData) L(glBufferSubData) L(glBindBufferRange)'),
 ('  void Reset() { frames_since_reset_ = 0; }\n', '''  void Reset() { frames_since_reset_ = 0; }
  void Timestamps(const float *ts, uint32_t n) {
    for (uint32_t i = 0; ubo_ && i < n && i + 1 < plan_.uniform_buffers && i < 3; ++i) {
      if (ts_[i] == ts[i]) continue;
      graph::ConstantBuffer cb = graph::constant_buffer(i + 1, config_);
      cb.timestamp = ts_[i] = ts[i];
      gl_.glBindBuffer(GL_UNIFORM_BUFFER, ubo_);
      gl_.glBufferSubData(GL_UNIFORM_BUFFER, GLintptr(i + 1) * backend::uniform_buffer_stride, sizeof cb, &cb);
      gl_.glBindBuffer(GL_UNIFORM_BUFFER, 0);
    }
  }
'''),
 ('  GLuint ubo_ = 0;\n', '  GLuint ubo_ = 0;\n  float ts_[3] = {};\n'),
 ('uint32_t lsw_gl_generated_count(', 'void lsw_gl_timestamps(LswGl *g, const float *ts, uint32_t n) { if (g && ts) g->gen->Timestamps(ts, n); }\nuint32_t lsw_gl_generated_count('),
])
va('src/vk_backend.cpp', [
 ('  v->rt = rt;\n', '  v->rt = rt;\n  REXLOG_INFO("[lsfg_switch] bo tinh nhip: {}", lsw_nhip_bat());\n'),
 ('  if (plan.reset_history || !v->generated_last)', '  lsw_nhip_tinh(&plan);\n  if (plan.reset_history || !v->generated_last)'),
])
va('third_party/bridge/lsfg_bridge.cpp', [
 ('#include "lsfg_bridge.h"\n', '#include "lsfg_bridge.h"\nextern "C" void lsw_nhip_nhan(int, unsigned);  // LSW_NHIP\n'),
 ('        const VkResult firstGenResult = presentGenerated(', '        lsw_nhip_nhan(1, 0);\n        const VkResult firstGenResult = presentGenerated('),
 ('            const VkResult genRes = presentGenerated(', '            lsw_nhip_nhan(1, g);\n            const VkResult genRes = presentGenerated('),
 ('        output.pImageIndices = &imageIndex;\n', '        output.pImageIndices = &imageIndex;\n        lsw_nhip_nhan(0, 0);\n'),
])
va('CMakeLists.txt', [('set(SRC src/common.cpp ', 'set(SRC src/common.cpp src/nhip.cpp ')])

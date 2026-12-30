#!/usr/bin/env python3
"""va_nhe.py [--tra] - LSFG "nhe" cho nhanh OpenGL cua lsfg_switch (30/12/2026).
Nguon y tuong + 2 header: renut_nx_ultimate_base port 902/1210 (KazekiKitten, GPL-3.0-or-later): 33/100 dispatch, cho theo dot (wave).
Them: bang lenh dung san tung phase (khong bind lai moi khung), xoa anh ve 0. ini: nhe = 1|0, dot = 1|0 (mac dinh 1)."""
import os, sys, shutil
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__))) + '/'
R = os.path.expanduser('~/hoc/renut_nx_ultimate_base/app/src/renut_engine/gpu/backend/')
DUOI = '.bak-20261230a'
F = ['src/gl_backend.cpp', 'src/common.cpp', 'include/lsfg_switch.h', 'CMakeLists.txt', 'third_party/renut/lsfg_order.h']
if '--tra' in sys.argv:
    for f in F: shutil.copy(H + f + DUOI, H + f)
    print('da tra'); sys.exit()
for f in F:
    if not os.path.exists(H + f + DUOI): shutil.copy(H + f, H + f + DUOI)
    else: shutil.copy(H + f + DUOI, H + f)          # luon va tu ban goc
def doi(f, *cap):
    s = open(H + f, encoding='utf-8', newline='').read(); crlf = '\r\n' in s; s = s.replace('\r\n', '\n')
    for a, b in cap:
        assert s.count(a) == 1, (f, s.count(a), a[:70]); s = s.replace(a, b)
    open(H + f, 'w', encoding='utf-8', newline='').write(s.replace('\n', '\r\n') if crlf else s)
shutil.copy(R + 'lsfg_order.h', H + 'third_party/renut/lsfg_order.h')
s = open(R + 'lsfg_light.h', encoding='utf-8').read()
a = '#include "renut_engine/gpu/backend/lsfg_order.h"'; assert s.count(a) == 1
open(H + 'third_party/renut/lsfg_light.h', 'w', encoding='utf-8').write(s.replace(a, '#include "lsfg_order.h"'))

doi('CMakeLists.txt', ('  target_sources(lsfg_switch PRIVATE src/gl_backend.cpp)\n',
    '  target_sources(lsfg_switch PRIVATE src/gl_backend.cpp)\n  target_include_directories(lsfg_switch PRIVATE "${TP}/renut")\n'))
s = open(H + 'include/lsfg_switch.h', encoding='utf-8').read(); i = s.index('} LswConfig;')
open(H + 'include/lsfg_switch.h', 'w', encoding='utf-8', newline='').write(s[:i] + '  bool nhe;                /* GL: chuoi nhe 33/100 dispatch (30/12) */\n  bool dot;                /* GL: chi cho giua cac dot (wave) */\n' + s[i:])
doi('src/common.cpp', ('  g_cfg.nhip = true;  // LSW_NHIP\n', '  g_cfg.nhip = true;  // LSW_NHIP\n  g_cfg.nhe = g_cfg.dot = true;\n'),
    ('    else if (k == "nhip") g_cfg.nhip = truthy(v);\n', '    else if (k == "nhip") g_cfg.nhip = truthy(v);\n    else if (k == "nhe") g_cfg.nhe = truthy(v);\n    else if (k == "dot") g_cfg.dot = truthy(v);\n'))

LIGHT = r'''
// Sinh khung cua ban nhe: tron hai khung that theo truong chuyen dong (renut port 1210), ghi vao anh generated nhu cu.
const char *const kNhe = R"(#version 430
layout(local_size_x = 8, local_size_y = 8) in;
layout(binding = 0, rgba8) uniform writeonly image2D ra;
layout(binding = 0) uniform sampler2D truoc;
layout(binding = 1) uniform sampler2D nay;
layout(binding = 2) uniform sampler2D dong;
layout(location = 0) uniform vec4 k;   // 1/co, he so dong * 1/co
layout(location = 1) uniform float t;
void main() {
  ivec2 o = ivec2(gl_GlobalInvocationID.xy);
  vec2 uv = (vec2(o) + 0.5) * k.xy;
  vec4 m = textureLod(dong, uv, 0.0) * k.zwzw * vec4(vec2(t), vec2(1.0 - t)) + uv.xyxy;
  imageStore(ra, o, vec4(textureLod(truoc, m.xy, 0.0).rgb * (1.0 - t) + textureLod(nay, m.zw, 0.0).rgb * t, 1.0));
}
)";
'''
RUN = r'''
  // Dung san lenh cua tung phase: thu tu theo dot, bo phan ban nhe khong can.
  void DungLenh() {
    namespace lt = renut::gpu::lsfg_light; namespace od = renut::gpu::lsfg_order;
    const LswConfig &c = lsw_cfg();
    lt::Plan nhe;
    if (c.nhe && generated_.size() == 1) {
      if (lt::MakePlan(cache_.graph, nhe)) {
        try { p_nhe_ = Compile(kNhe, 0); dong_ = nhe.motion; } catch (const std::exception &e) { p_nhe_ = 0; REXLOG_WARN("[lsfg_switch] ban nhe: {}", e.what()); }
      } else REXLOG_WARN("[lsfg_switch] ban nhe khong dung duoc: {}", nhe.why);
    }
    const od::Skip *bo = p_nhe_ ? &nhe.skip : nullptr;
    uint32_t cho = 0;
    lenh_.assign(schedule_.cycle, {});
    for (uint32_t ph = 0; ph < schedule_.cycle; ++ph) {
      std::vector<od::Step> b;
      const bool ok = c.dot && od::Waves(cache_.graph, ph, b, bo) && od::SameResult(cache_.graph, ph, b, true, bo);
      if (!ok) { b.clear(); for (uint32_t d = 0; d < cache_.graph.dispatches.size(); ++d) if (!od::Skipped(bo, d)) b.push_back({d, true, true}); }
      cho = std::max(cho, od::Waits(b));
      for (const auto &s : b) {
        backend::DispatchBinding g;
        if (auto e = backend::bind(cache_, plan_, layout_, s.dispatch, ph, g); !::lsfg::succeeded(e)) Fail("bind loi");
        Lenh l; l.prog = programs_.at(g.pass); l.gx = g.groups_x; l.gy = g.groups_y; l.cho = s.wait;
        for (uint32_t i = 0; i < g.texture_count; ++i)
          l.tex.push_back({g.textures[i].slot, textures_.at(g.textures[i].image), samplers_.at(std::min<uint32_t>(g.textures[i].sampler, uint32_t(samplers_.size() - 1)))});
        for (uint32_t i = 0; i < g.storage_count; ++i)
          l.anh.push_back({g.storages[i].slot, textures_.at(g.storages[i].image), formats_.at(g.storages[i].image)});
        l.ubo_o = g.uniform_slot != backend::no_slot && ubo_ ? int(g.uniform_slot) : -1; l.ubo = g.uniform_buffer;
        lenh_[ph].push_back(std::move(l));
      }
    }
    REXLOG_INFO("[lsfg_switch] GL {}: {} dispatch, {} lan cho", p_nhe_ ? "ban nhe" : "ban du", lenh_[0].size() + (p_nhe_ ? 1 : 0), cho + 1);
  }
  // Chay chain cho phase hien tai roi Advance.
  bool Run() {
    gl_.glMemoryBarrier(GL_BARRIERS);
    GLuint prog = 0, tx[32] = {}, sp[32] = {}; uint32_t o = ~0u;
    const auto dat = [&](uint32_t s, GLuint t, GLuint m) {
      if (s >= 32 || tx[s] != t) { if (o != s) gl_.glActiveTexture(GL_TEXTURE0 + (o = s)); gl_.glBindTexture(GL_TEXTURE_2D, t); if (s < 32) tx[s] = t; }
      if (s >= 32 || sp[s] != m) { gl_.glBindSampler(s, m); if (s < 32) sp[s] = m; }
    };
    for (const Lenh &l : lenh_[phase_ % lenh_.size()]) {
      if (l.cho) gl_.glMemoryBarrier(GL_BARRIERS);
      if (prog != l.prog) gl_.glUseProgram(prog = l.prog);
      for (const auto &t : l.tex) dat(t.o, t.t, t.s);
      for (const auto &a : l.anh) gl_.glBindImageTexture(a.o, a.t, 0, 0, 0, GL_READ_WRITE, a.f);
      if (l.ubo_o >= 0)
        gl_.glBindBufferRange(GL_UNIFORM_BUFFER, GLuint(l.ubo_o), ubo_, GLintptr(l.ubo) * backend::uniform_buffer_stride, backend::uniform_buffer_stride);
      gl_.glDispatchCompute(l.gx, l.gy, 1);
    }
    gl_.glMemoryBarrier(GL_BARRIERS);
    if (p_nhe_) {
      const uint32_t moi = phase_ % graph::history_image_count;
      const GLuint canh = samplers_.at(std::min<uint32_t>(uint32_t(graph::Sampler::edge), uint32_t(samplers_.size() - 1)));
      const float he = graph::constant_buffer(1, config_).resolution_inverse_scale * 2.0f;   // chuoi goc: 2 * he so * t
      gl_.glUseProgram(p_nhe_);
      dat(0, textures_.at(1 - moi), canh); dat(1, textures_.at(moi), canh); dat(2, textures_.at(dong_), canh);
      gl_.glBindImageTexture(0, generated_[0], 0, 0, 0, GL_READ_WRITE, GL_RGBA8);
      gl_.glUniform4f(0, 1.0f / float(w_), 1.0f / float(h_), he / float(w_), he / float(h_));
      gl_.glUniform1f(1, ts_[0] > 0 ? ts_[0] : 0.5f);
      gl_.glDispatchCompute((w_ + 7) / 8, (h_ + 7) / 8, 1);
      gl_.glMemoryBarrier(GL_BARRIERS | 0x00000400u /*FRAMEBUFFER*/);
    }
    gl_.glUseProgram(0);
    gl_.glActiveTexture(GL_TEXTURE0);
    phase_ = (phase_ + 1) % schedule_.cycle;
    ++frames_since_reset_;
    return Ready();
  }

 private:
  struct Tx { uint32_t o; GLuint t, s; }; struct Im { uint32_t o; GLuint t; GLenum f; };
  struct Lenh { GLuint prog = 0; uint32_t gx = 0, gy = 0, ubo = 0; int ubo_o = -1; bool cho = false; std::vector<Tx> tex; std::vector<Im> anh; };
  std::vector<std::vector<Lenh>> lenh_;
  GLuint p_nhe_ = 0; uint32_t dong_ = 0;
'''
p = H + 'src/gl_backend.cpp'; s = open(p, encoding='utf-8', newline='').read(); crlf = '\r\n' in s; s = s.replace('\r\n', '\n')
def r(a, b):
    global s; assert s.count(a) == 1, (s.count(a), a[:70]); s = s.replace(a, b)
r('#include "lsw_internal.hpp"\n', '#include "lsw_internal.hpp"\n#include "lsfg_light.h"\n')
r('#undef F\n  bool load() {', '  F(void, glUniform4f, GLint, float, float, float, float)\n  F(void, glUniform1f, GLint, float)\n  F(void, glTexSubImage2D, GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void *)\n#undef F\n  bool load() {')
r('L(glBindBufferRange)\n', 'L(glBindBufferRange) L(glUniform4f) L(glUniform1f) L(glTexSubImage2D)\n')
r('class GlGen {', LIGHT.lstrip('\n') + '\nclass GlGen {')
# anh ve 0: buoc dau cua ban nhe doc mot anh khong ai ghi. Khong dung PBO nao luc nay (bind 0).
r('    // anh: moi anh cua plan mot texture GL\n', '    // anh: moi anh cua plan mot texture GL\n    gl_.glBindBuffer(0x88EC /*PIXEL_UNPACK_BUFFER*/, 0);\n    std::vector<uint8_t> khong;\n')
r('      textures_.push_back(t);\n', '      khong.resize(std::max(khong.size(), size_t(im.extent.width + 8) * im.extent.height * 8), 0);\n      gl_.glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, GLsizei(im.extent.width), GLsizei(im.extent.height),\n                          FormatOf(im.format) == GL_R8 ? 0x1903u : 0x1908u, FormatOf(im.format) == GL_RGBA16F ? 0x140Bu : 0x1401u, khong.data());\n      textures_.push_back(t);\n')
r('    REXLOG_INFO("[lsfg_switch] GL san sang', '    DungLenh();\n    REXLOG_INFO("[lsfg_switch] GL san sang')
r('    for (GLuint p : programs_) gl_.glDeleteProgram(p);\n', '    for (GLuint p : programs_) gl_.glDeleteProgram(p);\n    if (p_nhe_) gl_.glDeleteProgram(p_nhe_);\n')
i = s.index('  // Chay ca chain cho phase hien tai (graph order'); j = s.index(' private:\n', i)
s = s[:i] + RUN.lstrip('\n') + s[j + len(' private:\n'):]
open(p, 'w', encoding='utf-8', newline='').write(s.replace('\n', '\r\n') if crlf else s)
print('VA XONG')

// SPDX-License-Identifier: GPL-3.0-or-later
// Nhanh OpenGL (Mesa tren Switch, can context GL >= 4.3 hoac GLES >= 3.1 co compute).
// Do thi / bindings / lich: doc tu cache Deko3D (cung chuan lsfg-deko3d); ma shader: GLSL 450 tu tools/gl_prep
// (Cache/GL/<Performance|Quality>/r<resource_id>.glsl). Ham GL nap qua eglGetProcAddress (khong phu thuoc header GL).
#include "lsfg_switch.h"
#include "lsw_internal.hpp"
#include "lsfg_light.h"

#include <lsfg/backend/binding.hpp>
#include <lsfg/backend/cache_load.hpp>
#include <lsfg/backend/layout.hpp>
#include <lsfg/backend/schedule.hpp>
#include <lsfg/common/cache_format.hpp>
#include <lsfg/common/cache_store.hpp>
#include <lsfg/common/error.hpp>
#include <lsfg/common/image_graph.hpp>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

extern "C" void *eglGetProcAddress(const char *name);

namespace {
namespace backend = ::lsfg::backend;
namespace graph = ::lsfg::graph;

typedef unsigned int GLuint, GLenum, GLbitfield;
typedef int GLint, GLsizei;
typedef unsigned char GLboolean;
typedef char GLchar;
typedef long GLintptr, GLsizeiptr;
enum : GLenum {
  GL_TEXTURE_2D = 0x0DE1, GL_RGBA8 = 0x8058, GL_R8 = 0x8229, GL_RGBA16F = 0x881A, GL_TEXTURE0 = 0x84C0,
  GL_COMPUTE_SHADER = 0x91B9, GL_COMPILE_STATUS = 0x8B81, GL_LINK_STATUS = 0x8B82, GL_INFO_LOG_LENGTH = 0x8B84,
  GL_UNIFORM_BUFFER = 0x8A11, GL_STATIC_DRAW = 0x88E4, GL_READ_WRITE = 0x88BA, GL_LINEAR = 0x2601,
  GL_LINEAR_MIPMAP_LINEAR = 0x2703, GL_TEXTURE_MIN_FILTER = 0x2801, GL_TEXTURE_MAG_FILTER = 0x2800,
  GL_TEXTURE_WRAP_S = 0x2802, GL_TEXTURE_WRAP_T = 0x2803, GL_CLAMP_TO_EDGE = 0x812F, GL_CLAMP_TO_BORDER = 0x812D,
  GL_TEXTURE_BORDER_COLOR = 0x1004,
};
constexpr GLbitfield GL_BARRIERS = 0x00000008u /*TEXTURE_FETCH*/ | 0x00000020u /*SHADER_IMAGE_ACCESS*/ |
                                   0x00000004u /*UNIFORM*/;

struct Gl {
#define F(ret, name, ...) ret (*name)(__VA_ARGS__) = nullptr;
  F(void, glGenTextures, GLsizei, GLuint *)
  F(void, glDeleteTextures, GLsizei, const GLuint *)
  F(void, glBindTexture, GLenum, GLuint)
  F(void, glActiveTexture, GLenum)
  F(void, glTexStorage2D, GLenum, GLsizei, GLenum, GLsizei, GLsizei)
  F(void, glGenSamplers, GLsizei, GLuint *)
  F(void, glDeleteSamplers, GLsizei, const GLuint *)
  F(void, glSamplerParameteri, GLuint, GLenum, GLint)
  F(void, glSamplerParameterfv, GLuint, GLenum, const float *)
  F(void, glBindSampler, GLuint, GLuint)
  F(void, glBindImageTexture, GLuint, GLuint, GLint, GLboolean, GLint, GLenum, GLenum)
  F(GLuint, glCreateShader, GLenum)
  F(void, glShaderSource, GLuint, GLsizei, const GLchar *const *, const GLint *)
  F(void, glCompileShader, GLuint)
  F(void, glGetShaderiv, GLuint, GLenum, GLint *)
  F(void, glGetShaderInfoLog, GLuint, GLsizei, GLsizei *, GLchar *)
  F(void, glDeleteShader, GLuint)
  F(GLuint, glCreateProgram, void)
  F(void, glAttachShader, GLuint, GLuint)
  F(void, glLinkProgram, GLuint)
  F(void, glGetProgramiv, GLuint, GLenum, GLint *)
  F(void, glGetProgramInfoLog, GLuint, GLsizei, GLsizei *, GLchar *)
  F(void, glDeleteProgram, GLuint)
  F(void, glUseProgram, GLuint)
  F(void, glDispatchCompute, GLuint, GLuint, GLuint)
  F(void, glMemoryBarrier, GLbitfield)
  F(void, glGenBuffers, GLsizei, GLuint *)
  F(void, glDeleteBuffers, GLsizei, const GLuint *)
  F(void, glBindBuffer, GLenum, GLuint)
  F(void, glBufferData, GLenum, GLsizeiptr, const void *, GLenum)
  F(void, glBufferSubData, GLenum, GLintptr, GLsizeiptr, const void *)  // LSW_NHIP
  F(void, glBindBufferRange, GLenum, GLuint, GLuint, GLintptr, GLsizeiptr)
  F(void, glUniform4f, GLint, float, float, float, float)
  F(void, glUniform1f, GLint, float)
  F(void, glTexSubImage2D, GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void *)
#undef F
  bool load() {
#define L(name) name = reinterpret_cast<decltype(name)>(eglGetProcAddress(#name)); if (!name) return false;
    L(glGenTextures) L(glDeleteTextures) L(glBindTexture) L(glActiveTexture) L(glTexStorage2D) L(glGenSamplers)
    L(glDeleteSamplers) L(glSamplerParameteri) L(glSamplerParameterfv) L(glBindSampler) L(glBindImageTexture)
    L(glCreateShader) L(glShaderSource) L(glCompileShader) L(glGetShaderiv) L(glGetShaderInfoLog) L(glDeleteShader)
    L(glCreateProgram) L(glAttachShader) L(glLinkProgram) L(glGetProgramiv) L(glGetProgramInfoLog) L(glDeleteProgram)
    L(glUseProgram) L(glDispatchCompute) L(glMemoryBarrier) L(glGenBuffers) L(glDeleteBuffers) L(glBindBuffer)
    L(glBufferData) L(glBufferSubData) L(glBindBufferRange) L(glUniform4f) L(glUniform1f) L(glTexSubImage2D)
#undef L
    return true;
  }
};

[[noreturn]] void Fail(const std::string &why) { throw std::runtime_error(why); }
std::string Name(::lsfg::ErrorCode c) { return std::string(::lsfg::error_name(c)); }
GLenum FormatOf(graph::Format f) {
  switch (f) {
    case graph::Format::rgba8: return GL_RGBA8;
    case graph::Format::r8: return GL_R8;
    case graph::Format::rgba16f: return GL_RGBA16F;
  }
  return GL_RGBA8;
}
std::string Root() {
  std::string s = lsw_cfg().shared_folder;
  return s;
}
std::string ReadText(const std::string &path) {
  // fopen, khong dung ifstream: PsyCross (port PS1) dinh nghia de ham read()/open() -> ifstream doc vo tan
  FILE *f = std::fopen(path.c_str(), "rb");
  if (!f) Fail("thieu " + path + " (chay tools/gl_prep tren PC)");
  std::string s; char buf[4096]; size_t n;
  while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) s.append(buf, n);
  std::fclose(f);
  return s;
}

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

class GlGen {
 public:
  GlGen(uint32_t width, uint32_t height) : w_(width), h_(height) {
    if (!gl_.load()) Fail("thieu ham GL (can GL 4.3 / GLES 3.1 co compute, context hien hanh)");
    const LswConfig &c = lsw_cfg();
    config_.performance = c.performance;
    config_.generated_frames = std::clamp(lsw_generated_capacity(), 1u, graph::max_generated_frames);
    config_.flow_numerator = 1;
    config_.flow_denominator = c.flow >= 3 ? 4u : 2u;
    const char *mode = c.performance ? "/Performance" : "/Quality";
    const std::string dk = Root() + "/Cache/Deko3D" + mode, gld = Root() + "/Cache/GL" + mode;
    if (auto e = ::lsfg::cache::read(dk.c_str(), cache_); !::lsfg::succeeded(e)) Fail("doc cache Deko3D loi (" + Name(e) + "): " + dk);
    if (auto e = graph::build(config_, cache_.graph); !::lsfg::succeeded(e)) Fail("khong dung duoc chain (" + Name(e) + ")");
    if (auto e = backend::schedule(cache_.graph, schedule_); !::lsfg::succeeded(e) || schedule_.cycle == 0) Fail("khong lap lich duoc");
    const backend::Request req{.config = config_, .precision = ::lsfg::cache::Precision::high,
                               .output = {width, height}, .memory_budget_bytes = 128ull << 20};
    backend::Rejection why;
    if (!backend::accept(cache_, req, plan_, why)) Fail(std::string("khong chay duoc o kich thuoc nay: ") + std::string(why.reason));
    if (auto e = backend::describe(cache_.graph, layout_); !::lsfg::succeeded(e)) Fail("layout loi");
    // chuong trinh compute: moi pass mot program, GLSL theo resource_id
    for (const auto &pass : cache_.passes) {
      std::string src = ReadText(gld + "/r" + std::to_string(pass.entry.resource_id) + ".glsl");
      // Mesa 20.1 (switch-mesa) chi co GLSL 4.30; shader khong dung gi rieng cua 4.50
      if (auto v = src.find("#version 450"); v != std::string::npos) src.replace(v, 12, "#version 430");
      programs_.push_back(Compile(src, pass.entry.resource_id));
    }
    // anh: moi anh cua plan mot texture GL
    gl_.glBindBuffer(0x88EC /*PIXEL_UNPACK_BUFFER*/, 0);
    std::vector<uint8_t> khong;
    for (const auto &im : plan_.images) {
      GLuint t = 0;
      gl_.glGenTextures(1, &t);
      gl_.glBindTexture(GL_TEXTURE_2D, t);
      gl_.glTexStorage2D(GL_TEXTURE_2D, 1, FormatOf(im.format), GLsizei(im.extent.width), GLsizei(im.extent.height));
      khong.resize(std::max(khong.size(), size_t(im.extent.width + 8) * im.extent.height * 8), 0);
      gl_.glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, GLsizei(im.extent.width), GLsizei(im.extent.height),
                          FormatOf(im.format) == GL_R8 ? 0x1903u : 0x1908u, FormatOf(im.format) == GL_RGBA16F ? 0x140Bu : 0x1401u, khong.data());
      textures_.push_back(t);
      formats_.push_back(FormatOf(im.format));
      if (im.role == graph::ImageRole::generated) generated_.push_back(t);
    }
    gl_.glBindTexture(GL_TEXTURE_2D, 0);
    // sampler giong DescribeSampler cua renut
    for (uint32_t i = 0; i < backend::sampler_descriptor_count; ++i) {
      GLuint s = 0;
      gl_.glGenSamplers(1, &s);
      gl_.glSamplerParameteri(s, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
      gl_.glSamplerParameteri(s, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
      const bool edge = i == uint32_t(graph::Sampler::edge) || i == backend::introduced_sampler;
      gl_.glSamplerParameteri(s, GL_TEXTURE_WRAP_S, edge ? GL_CLAMP_TO_EDGE : GL_CLAMP_TO_BORDER);
      gl_.glSamplerParameteri(s, GL_TEXTURE_WRAP_T, edge ? GL_CLAMP_TO_EDGE : GL_CLAMP_TO_BORDER);
      const float white[4] = {1, 1, 1, 1}, black[4] = {0, 0, 0, 0};
      gl_.glSamplerParameterfv(s, GL_TEXTURE_BORDER_COLOR, i == uint32_t(graph::Sampler::border_white) ? white : black);
      samplers_.push_back(s);
    }
    if (plan_.uniform_buffers) {
      std::vector<uint8_t> data(size_t(plan_.uniform_buffers) * backend::uniform_buffer_stride, 0);
      for (uint32_t i = 0; i < plan_.uniform_buffers; ++i) {
        const graph::ConstantBuffer cb = graph::constant_buffer(i, config_);
        std::memcpy(data.data() + i * backend::uniform_buffer_stride, &cb, sizeof(cb));
      }
      gl_.glGenBuffers(1, &ubo_);
      gl_.glBindBuffer(GL_UNIFORM_BUFFER, ubo_);
      gl_.glBufferData(GL_UNIFORM_BUFFER, GLsizeiptr(data.size()), data.data(), GL_STATIC_DRAW);
      gl_.glBindBuffer(GL_UNIFORM_BUFFER, 0);
    }
    DungLenh();
    REXLOG_INFO("[lsfg_switch] GL san sang {}x{}: {} pass, {} dispatch, cycle {}", width, height, cache_.passes.size(),
                cache_.graph.dispatches.size(), schedule_.cycle);
  }
  ~GlGen() {
    for (GLuint p : programs_) gl_.glDeleteProgram(p);
    if (p_nhe_) gl_.glDeleteProgram(p_nhe_);
    if (!textures_.empty()) gl_.glDeleteTextures(GLsizei(textures_.size()), textures_.data());
    if (!samplers_.empty()) gl_.glDeleteSamplers(GLsizei(samplers_.size()), samplers_.data());
    if (ubo_) gl_.glDeleteBuffers(1, &ubo_);
  }
  GLuint Input() const { return textures_.at(phase_ % graph::history_image_count); }
  GLuint Generated(uint32_t i) const { return i < generated_.size() ? generated_[i] : 0; }
  uint32_t GeneratedCount() const { return uint32_t(generated_.size()); }
  uint32_t width() const { return w_; }
  uint32_t height() const { return h_; }
  bool Ready() const { return frames_since_reset_ > schedule_.warmup_frames; }
  void Reset() { frames_since_reset_ = 0; }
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
  Gl gl_;
  uint32_t w_, h_;
  graph::Config config_;
  ::lsfg::cache::Loaded cache_;
  backend::Schedule schedule_;
  backend::Plan plan_;
  backend::DescriptorLayout layout_;
  std::vector<GLuint> programs_, textures_, samplers_, generated_;
  std::vector<GLenum> formats_;
  GLuint ubo_ = 0;
  float ts_[3] = {};
  uint32_t phase_ = 0, frames_since_reset_ = 0;

  GLuint Compile(const std::string &src, uint32_t id) {
    GLuint s = gl_.glCreateShader(GL_COMPUTE_SHADER);
    const char *p = src.c_str();
    gl_.glShaderSource(s, 1, &p, nullptr);
    gl_.glCompileShader(s);
    GLint ok = 0;
    gl_.glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if (!ok) {
      char log[1024] = {};
      gl_.glGetShaderInfoLog(s, sizeof log, nullptr, log);
      Fail("bien dich GLSL r" + std::to_string(id) + " loi: " + log);
    }
    GLuint prog = gl_.glCreateProgram();
    gl_.glAttachShader(prog, s);
    gl_.glLinkProgram(prog);
    gl_.glDeleteShader(s);
    gl_.glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) Fail("link GLSL r" + std::to_string(id) + " loi");
    return prog;
  }
};

uint32_t GeneratorHeight(uint32_t display_h) {
  const LswConfig &c = lsw_cfg();
  int lines = lsw_docked() ? c.height_docked : c.height_handheld;
  if (lines < 360 || lines > 1080) lines = 720;
  return std::min<uint32_t>(uint32_t(lines), display_h);
}
}  // namespace

struct LswGl {
  GlGen *gen = nullptr;
  bool ready = false;
};

extern "C" {
LswGl *lsw_gl_create(uint32_t display_w, uint32_t display_h, char *err, size_t err_len) {
  if (!lsw_cfg().enabled) { if (err && err_len) std::snprintf(err, err_len, "LSFG tat trong lsfg.ini"); return nullptr; }
  try {
    const uint32_t gh = GeneratorHeight(display_h);
    const uint32_t gw = uint32_t(uint64_t(display_w) * gh / std::max<uint32_t>(display_h, 1)) & ~1u;
    auto *g = new LswGl;
    g->gen = new GlGen(gw, gh);
    return g;
  } catch (const std::exception &e) {
    if (err && err_len) std::snprintf(err, err_len, "%s", e.what());
    REXLOG_ERROR("[lsfg_switch] GL khong tao duoc: {}", e.what());
    return nullptr;
  }
}
void lsw_gl_destroy(LswGl *g) { if (g) { delete g->gen; delete g; } }
uint32_t lsw_gl_width(const LswGl *g) { return g ? g->gen->width() : 0; }
uint32_t lsw_gl_height(const LswGl *g) { return g ? g->gen->height() : 0; }
unsigned lsw_gl_input_texture(LswGl *g) { return g ? g->gen->Input() : 0; }
void lsw_gl_run(LswGl *g) {
  if (!g) return;
  try { g->ready = g->gen->Run(); } catch (const std::exception &e) { g->ready = false; REXLOG_ERROR("[lsfg_switch] GL run: {}", e.what()); }
}
bool lsw_gl_ready(const LswGl *g) { return g && g->ready; }
unsigned lsw_gl_generated_texture(LswGl *g, uint32_t i) { return g ? g->gen->Generated(i) : 0; }
void lsw_gl_timestamps(LswGl *g, const float *ts, uint32_t n) { if (g && ts) g->gen->Timestamps(ts, n); }
uint32_t lsw_gl_generated_count(const LswGl *g) { return g ? g->gen->GeneratedCount() : 0; }
void lsw_gl_reset(LswGl *g) { if (g) { g->gen->Reset(); g->ready = false; } }
}

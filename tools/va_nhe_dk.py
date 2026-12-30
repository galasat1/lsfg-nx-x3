#!/usr/bin/env python3
"""va_nhe_dk.py [--tra] - LSFG ban nhe (33/100 dispatch) cho nhanh deko3d cua lsfg_switch. Chay SAU va_nhe.py. Tat: nhe = 0 trong lsfg.ini."""
import os, sys, shutil, subprocess
H = os.path.dirname(os.path.dirname(os.path.abspath(__file__))) + '/'; D = '.bak-20261230d'; F = ['src/dk_framegen_gen.inc', 'src/dk_backend.cpp']
if '--tra' in sys.argv:
    for f in F: shutil.copy(H + f + D, H + f)
    print('da tra'); sys.exit()
for f in F: shutil.copy(H + f, H + f + D) if not os.path.exists(H + f + D) else shutil.copy(H + f + D, H + f)
G = '''#version 460
layout(local_size_x = 8, local_size_y = 8) in;
layout(binding = 0, rgba8) uniform writeonly image2D ra;
layout(binding = 0) uniform sampler2D truoc;
layout(binding = 1) uniform sampler2D nay;
layout(binding = 2) uniform sampler2D dong;
layout(std140, binding = 0) uniform B { vec4 k; vec4 t; };
void main() {
  ivec2 o = ivec2(gl_GlobalInvocationID.xy);
  vec2 uv = (vec2(o) + 0.5) * k.xy;
  vec4 m = textureLod(dong, uv, 0.0) * k.zwzw * t.xxyy + uv.xyxy;
  imageStore(ra, o, vec4(textureLod(truoc, m.xy, 0.0).rgb * t.y + textureLod(nay, m.zw, 0.0).rgb * t.x, 1.0));
}
'''
open('/tmp/nhe.glsl', 'w').write(G); u = os.path.expanduser('~/tools/uam-fh1/uam')
subprocess.run([u, '-s', 'comp', '-o', '/tmp/nhe.dksh', '/tmp/nhe.glsl'], check=True); b = open('/tmp/nhe.dksh', 'rb').read(); print('dksh', len(b))
open(H + 'src/nhe_dksh.inc', 'w').write('// sinh boi tools/va_nhe_dk.py\nalignas(8) static const unsigned char kNheDksh[%d] = {%s};\n' % (len(b), ','.join(map(str, b))))
def doi(f, *cap):
    s = open(H + f, encoding='utf-8', newline='').read().replace('\r\n', '\n')
    for a, b in cap: assert s.count(a) == 1, (f, s.count(a), a[:80]); s = s.replace(a, b)
    open(H + f, 'w', encoding='utf-8', newline='').write(s)
doi('src/dk_backend.cpp', ('#include "lsfg_order.h"\n', '#include "lsfg_order.h"\n#include "lsfg_light.h"\n'), ('#include "dk_framegen_gen.inc"\n', '#include "nhe_dksh.inc"\n#include "dk_framegen_gen.inc"\n'))
doi('src/dk_framegen_gen.inc',
 ('    uint32_t waits_plain = 0, waits_waves = 0;\n', '    uint32_t waits_plain = 0, waits_waves = 0;\n    NapNhe();\n    const lsfg_order::Skip *bo = nhe_ ? &plan_nhe_.skip : nullptr;\n'),
 ('lsfg_order::Waves(cache_.graph, phase, waves_[phase])', 'lsfg_order::Waves(cache_.graph, phase, waves_[phase], bo)'),
 ('lsfg_order::SameResult(cache_.graph, phase, waves_[phase])', 'lsfg_order::SameResult(cache_.graph, phase, waves_[phase], true, bo)'),
 ('        waves_.clear();\n        break;\n', '        waves_.clear();\n        nhe_ = false;\n        break;\n'),
 ('    REXLOG_INFO("[lsfg] ready {}x{}', '    REXLOG_INFO("[lsfg_switch] deko3d {}: {} dispatch, {} lan cho", nhe_ ? "ban nhe" : "ban du", waves_.empty() ? cache_.graph.dispatches.size() : waves_[0].size() + (nhe_ ? 1 : 0), waits_waves + 1);\n    REXLOG_INFO("[lsfg] ready {}x{}'),
 ('waves_[phase].size() == cache_.graph.dispatches.size()) {', 'waves_[phase].size() == (nhe_ ? size_t(plan_nhe_.kept) : cache_.graph.dispatches.size())) {'),
 ('          ProfPassMark(cmd, cache_.graph.dispatches[step.dispatch].slot);\n      }\n      return;', '          ProfPassMark(cmd, cache_.graph.dispatches[step.dispatch].slot);\n      }\n      if (nhe_) VeNhe(cmd, phase);\n      return;'),
 ('  std::vector<std::vector<lsfg_order::Step>> waves_;', r'''  // Ban nhe (renut port 1210): lsfg_light.h
  bool nhe_ = false; renut::gpu::lsfg_light::Plan plan_nhe_; std::unique_ptr<Block> ma_nhe_, so_nhe_; DkShader sh_nhe_{}; uint32_t luot_nhe_ = 0;
  void NapNhe() {
    if (!lsw_cfg().nhe || generated_.size() != 1) return;
    if (!renut::gpu::lsfg_light::MakePlan(cache_.graph, plan_nhe_)) { REXLOG_WARN("[lsfg_switch] ban nhe khong dung duoc: {}", plan_nhe_.why); return; }
    for (uint32_t i : {0u, 1u, plan_nhe_.motion}) if (i >= layout_.images.size() || layout_.images[i].sampled == backend::no_descriptor) return;
    if (layout_.images[graph::history_image_count].storage == backend::no_descriptor) return;
    ::lsfg::dksh::FileHeader h;
    std::memcpy(&h, kNheDksh, sizeof h);
    ma_nhe_ = std::make_unique<Block>(device_, h.code_size + DK_SHADER_CODE_UNUSABLE_SIZE, DkMemBlockFlags_CpuUncached | DkMemBlockFlags_GpuCached | DkMemBlockFlags_Code);
    std::memcpy(ma_nhe_->cpu(), kNheDksh + h.control_size, h.code_size);
    DkShaderMaker m; dkShaderMakerDefaults(&m, ma_nhe_->block, 0); m.control = kNheDksh; dkShaderInitialize(&sh_nhe_, &m);
    so_nhe_ = std::make_unique<Block>(device_, 8 * DK_UNIFORM_BUF_ALIGNMENT, DkMemBlockFlags_CpuUncached | DkMemBlockFlags_GpuCached);
    nhe_ = dkShaderIsValid(&sh_nhe_);
  }
  void VeNhe(DkCmdBuf cmd, uint32_t phase) {
    dkCmdBufBarrier(cmd, DkBarrier_Primitives, DkInvalidateFlags_Image);
    const uint32_t moi = phase % graph::history_image_count, o = (luot_nhe_++ % 8) * DK_UNIFORM_BUF_ALIGNMENT;
    const float he = 2.0f * graph::constant_buffer(1, config_).resolution_inverse_scale, t = ts_[0] > 0 ? ts_[0] : 0.5f;
    const float so[8] = {1.0f / float(w_), 1.0f / float(h_), he / float(w_), he / float(h_), t, 1.0f - t, 0, 0};
    std::memcpy(static_cast<uint8_t *>(so_nhe_->cpu()) + o, so, sizeof so);
    const uint32_t canh = uint32_t(graph::Sampler::edge);
    const DkResHandle tx[3] = {dkMakeTextureHandle(layout_.images[1 - moi].sampled, canh), dkMakeTextureHandle(layout_.images[moi].sampled, canh), dkMakeTextureHandle(layout_.images[plan_nhe_.motion].sampled, canh)};
    const DkResHandle ra = dkMakeImageHandle(layout_.images[graph::history_image_count].storage);
    const DkShader *s = &sh_nhe_;
    dkCmdBufBindShaders(cmd, DkStageFlag_Compute, &s, 1);
    dkCmdBufBindTextures(cmd, DkStage_Compute, 0, tx, 3);
    dkCmdBufBindImages(cmd, DkStage_Compute, 0, &ra, 1);
    dkCmdBufBindUniformBuffer(cmd, DkStage_Compute, 0, so_nhe_->gpu() + o, DK_UNIFORM_BUF_ALIGNMENT);
    dkCmdBufDispatchCompute(cmd, (w_ + 7) / 8, (h_ + 7) / 8, 1);
  }
  std::vector<std::vector<lsfg_order::Step>> waves_;'''))
print('VA DK XONG')

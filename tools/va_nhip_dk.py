"""va_nhip_dk.py - phan deko3d cua va_nhip.py: 8 ban sao uniform, doi ban khi timestamp doi (khung dang chay tren GPU khong bi ghi de)."""
import os, shutil
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
def va(p, cap):
    p = os.path.join(R, p); s = open(p, encoding='utf-8', newline='').read(); crlf = '\r\n' in s; s = s.replace('\r\n', '\n')
    if 'Timestamps(' in s or 'lsw_dk_timestamps' in s: print('da va', p); return
    for a, b in cap:
        assert s.count(a) == 1, (p, s.count(a), a[:70]); s = s.replace(a, b)
    shutil.copy(p, p + '.bak-20261224a'); open(p, 'w', encoding='utf-8', newline='').write(s.replace('\n', '\r\n') if crlf else s); print('OK', p)
va('src/dk_framegen_gen.inc', [
 ('std::make_unique<Block>(device_, plan_.uniform_buffers * backend::uniform_buffer_stride,', 'std::make_unique<Block>(device_, 8 * plan_.uniform_buffers * backend::uniform_buffer_stride,'),
 ('''      for (uint32_t i = 0; i < plan_.uniform_buffers; ++i) {
        const graph::ConstantBuffer contents = graph::constant_buffer(i, config_);
        std::memcpy(u + i * backend::uniform_buffer_stride, &contents, sizeof(contents));
      }
''', '''      for (uint32_t i = 0; i < 8 * plan_.uniform_buffers; ++i) {
        const graph::ConstantBuffer contents = graph::constant_buffer(i % plan_.uniform_buffers, config_);
        std::memcpy(u + i * backend::uniform_buffer_stride, &contents, sizeof(contents));
      }
'''),
 ('''                                uniforms_->gpu() + binding.uniform_buffer * backend::uniform_buffer_stride,''',
  '''                                uniforms_->gpu() + (ubo_copy_ * plan_.uniform_buffers + binding.uniform_buffer) * backend::uniform_buffer_stride,'''),
 ('  std::unique_ptr<Block> code_, image_memory_, image_set_, sampler_set_, uniforms_;\n',
  '  std::unique_ptr<Block> code_, image_memory_, image_set_, sampler_set_, uniforms_;\n  uint32_t ubo_copy_ = 0;\n  float ts_[3] = {};\n'),
 ('  void Bind(uint32_t dispatch, uint32_t phase, backend::DispatchBinding &binding) {', '''  void NewCopy(const float *ts, uint32_t n) {
    bool doi = false;
    for (uint32_t i = 0; i < n && i < 3; ++i) if (ts_[i] != ts[i]) { ts_[i] = ts[i]; doi = true; }
    if (!doi || !uniforms_) return;
    ubo_copy_ = (ubo_copy_ + 1) % 8;
    auto *u = static_cast<uint8_t *>(uniforms_->cpu()) + ubo_copy_ * plan_.uniform_buffers * backend::uniform_buffer_stride;
    for (uint32_t i = 0; i < n && i < 3 && i + 1 < plan_.uniform_buffers; ++i) {
      graph::ConstantBuffer cb = graph::constant_buffer(i + 1, config_);
      cb.timestamp = ts_[i];
      std::memcpy(u + (i + 1) * backend::uniform_buffer_stride, &cb, sizeof(cb));
    }
  }
 public:
  void Timestamps(const float *ts, uint32_t n) { NewCopy(ts, n); }
 private:
  void Bind(uint32_t dispatch, uint32_t phase, backend::DispatchBinding &binding) {'''),
])
va('src/dk_backend.cpp', [('bool lsw_dk_ready(', 'void lsw_dk_timestamps(LswDk *g, const float *ts, uint32_t n) { if (g && ts) g->gen->Timestamps(ts, n); }\nbool lsw_dk_ready(')])

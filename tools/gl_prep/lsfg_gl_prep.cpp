// SPDX-License-Identifier: GPL-3.0-or-later
// lsfg_gl_prep: chay tren PC (WSL). Doc Lossless.dll cua nguoi choi, dich cac shader SPIR-V can dung sang GLSL 4.50
// (cung buoc translate cua lsfg-deko3d / NetherSX2_nx, chi bo buoc bien dich DKSH) va ghi:
//   <OUT>/<Performance|Quality>/r<resource_id>.glsl   (mot file moi pass)
//   <OUT>/<Performance|Quality>/index.txt             (resource_id local_size so_slot)
// Nhanh OpenGL cua lsfg_switch doc cac file nay, va doc do thi/bindings tu cache Deko3D cung thu muc goc.
// Dung: lsfg_gl_prep <Lossless.dll> <OUT>
#include <lsfg/common/error.hpp>
#include <lsfg/common/pe_resources.hpp>
#include <lsfg/common/shader_set.hpp>
#include <lsfg/common/spirv_module.hpp>
#include <lsfg/common/translate.hpp>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

using namespace lsfg;

static const pe::Resource *find_resource(const pe::ResourceTable &t, std::uint32_t id) {
  for (const auto &r : t.resources)
    if (r.id == id) return &r;
  return nullptr;
}

int main(int argc, char **argv) {
  if (argc != 3) { std::fprintf(stderr, "dung: %s <Lossless.dll> <OUT>\n", argv[0]); return 2; }
  std::ifstream f(argv[1], std::ios::binary);
  std::vector<std::uint8_t> image((std::istreambuf_iterator<char>(f)), {});
  if (image.size() < 1024) { std::fprintf(stderr, "khong doc duoc DLL\n"); return 1; }
  pe::ResourceTable table;
  if (!succeeded(pe::enumerate_resources(image, table))) { std::fprintf(stderr, "PE loi\n"); return 1; }
  shaders::ShaderSet set;
  if (!succeeded(shaders::identify(image, table.resources, set))) { std::fprintf(stderr, "khong nhan ra bo shader\n"); return 1; }
  for (const bool perf : {true, false}) {
    std::vector<shaders::ModuleRequest> req;
    if (!succeeded(shaders::required_modules(set, shaders::Precision::high, perf, req))) { std::fprintf(stderr, "required_modules loi\n"); return 1; }
    const std::filesystem::path dir = std::filesystem::path(argv[2]) / (perf ? "Performance" : "Quality");
    std::filesystem::create_directories(dir);
    std::ofstream idx(dir / "index.txt");
    translate::Options opt;
    size_t bytes = 0;
    for (const auto &r : req) {
      const pe::Resource *res = find_resource(table, r.resource_id);
      if (!res) { std::fprintf(stderr, "thieu resource %u\n", r.resource_id); return 1; }
      const auto data = pe::resource_data(image, *res);
      translate::Module m;
      const ErrorCode c = translate::to_glsl(data, opt, m);
      if (!succeeded(c)) { std::fprintf(stderr, "dich loi resource %u: %s\n", r.resource_id, std::string(error_name(c)).c_str()); return 1; }
      std::ofstream(dir / ("r" + std::to_string(r.resource_id) + ".glsl")) << m.glsl;
      idx << r.resource_id << ' ' << m.local_size_x << ' ' << m.local_size_y << ' ' << m.local_size_z << ' ' << m.slots.size() << '\n';
      bytes += m.glsl.size();
    }
    std::printf("%s: %zu shader, %zu byte GLSL\n", perf ? "Performance" : "Quality", req.size(), bytes);
  }
  return 0;
}

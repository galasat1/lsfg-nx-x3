#!/usr/bin/env python3
"""Tao src/dk_framegen_gen.inc tu lsfg_present.cpp cua renut base (chi lay FrameGen + helper, bo phan present cua Renut).
Chay trong WSL: python3 tao_dk_framegen.py <renut_base> <thu_muc_src>"""
import sys, re, os
base, out = sys.argv[1], sys.argv[2]
src = open(os.path.join(base, "app/src/renut_engine/gpu/backend/lsfg_present.cpp"), encoding="utf-8").read().split("\n")
start = next(i for i, l in enumerate(src) if l.startswith("namespace renut::gpu::lsfg_present {"))
job = next(i for i, l in enumerate(src) if l.startswith("struct Job {"))
end = job
while end > start and (src[end - 1].startswith("//") or src[end - 1].strip() == ""):
    end -= 1
body = "\n".join(src[start + 1:end])
def rep(old, new):
    global body
    n = body.count(old)
    assert n == 1, (old, n)
    body = body.replace(old, new)
rep("return rex::filesystem::GetExecutableFolder().generic_string();", "return std::string(lsw_cfg().port_folder);")
rep("std::string shared = REXCVAR_GET(renut_lsfg_folder);", "std::string shared = lsw_cfg().shared_folder;")
rep("const bool docked = banjo::renut_gpu::ConsoleModeDocked();", "const bool docked = lsw_docked();")
rep("int lines = docked ? REXCVAR_GET(renut_lsfg_height_docked) : REXCVAR_GET(renut_lsfg_height_handheld);",
    "int lines = docked ? lsw_cfg().height_docked : lsw_cfg().height_handheld;")
rep("lines = REXCVAR_GET(renut_lsfg_max_height);", "lines = 720;")
left = re.findall(r"REXCVAR_GET|banjo::|plume::|rex::", body)
assert not left, left
hdr = "// TU DONG TAO tu renut_nx_ultimate_base lsfg_present.cpp (GPL-3.0-or-later) boi tao_dk_framegen.py - dung sua tay.\n" \
      "// Chi giu FrameGen (chain LSFG tren deko3d) va helper; phan present/pacing cua Renut bi bo.\nnamespace lsw_dk {\nnamespace lsfg_order = ::renut::gpu::lsfg_order;\n"
os.makedirs(out, exist_ok=True)
open(os.path.join(out, "dk_framegen_gen.inc"), "w", encoding="utf-8").write(hdr + body + "\nvoid ProfPassMark(DkCmdBuf, uint32_t) {}\n}  // namespace (an danh)\n}  // namespace lsw_dk\n")
print("dong", end - start - 1)

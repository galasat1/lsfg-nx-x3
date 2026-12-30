p = "/mnt/c/port/tools/lsfg/lsfg_switch/tools/tao_dk_framegen.py"
s = open(p, encoding="utf-8").read()
old_h = '"// Chi giu FrameGen (chain LSFG tren deko3d) va helper; phan present/pacing cua Renut bi bo.\\nnamespace lsw_dk {\\n"'
new_h = '"// Chi giu FrameGen (chain LSFG tren deko3d) va helper; phan present/pacing cua Renut bi bo.\\nnamespace lsw_dk {\\nnamespace lsfg_order = ::renut::gpu::lsfg_order;\\n"'
assert s.count(old_h) == 1
s = s.replace(old_h, new_h)
old_t = '"\\n}  // namespace lsw_dk\\n"'
new_t = '"\\nvoid ProfPassMark(DkCmdBuf, uint32_t) {}\\n}  // namespace (an danh)\\n}  // namespace lsw_dk\\n"'
assert s.count(old_t) == 1
s = s.replace(old_t, new_t)
open(p, "w", encoding="utf-8").write(s)
print("ok")

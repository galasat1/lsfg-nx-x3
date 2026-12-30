"""nhip.cpp phai la OBJECT cua file chay (khong nam trong .a): no thay nwindowGetDefault/__nx_win_init cua libnx, nam trong .a thi trung ten."""
import os
p = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'CMakeLists.txt')
s = open(p, encoding='utf-8', newline='').read()
s = s.replace('set(SRC src/common.cpp src/nhip.cpp ', 'set(SRC src/common.cpp ')
if 'INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/src/nhip.cpp"' not in s:
    a = 'add_library(lsfg_switch STATIC ${SRC})'
    assert s.count(a) == 1
    s = s.replace(a, a + '\n# nhip.cpp vao thang file chay (thay cua so mac dinh cua libnx), khong nam trong .a\ntarget_sources(lsfg_switch INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/src/nhip.cpp")')
open(p, 'w', encoding='utf-8', newline='').write(s); print('OK')

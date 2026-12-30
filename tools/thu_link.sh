#!/bin/bash
export DEVKITPRO=/opt/devkitpro
T=/mnt/c/port/tools/lsfg/lsfg_switch/test
sed -i 's/\r$//' $T/main.cpp $T/CMakeLists.txt
rm -rf ~/lsw_test
cmake -S $T -B ~/lsw_test -G Ninja -DCMAKE_TOOLCHAIN_FILE=$DEVKITPRO/cmake/Switch.cmake -DCMAKE_BUILD_TYPE=Release > /tmp/t.log 2>&1 || { tail -15 /tmp/t.log; exit 1; }
cmake --build ~/lsw_test -j4 > /tmp/tb.log 2>&1
echo "rc=$?"
grep -E "undefined reference|error" /tmp/tb.log | sed 's/.*undefined reference to/undef/' | sort | uniq -c | head -20
ls -la ~/lsw_test/lsw_link_test* 2>/dev/null

#!/bin/bash
# Lay ma nguon goc vao third_party (tu ~/hoc), tao dk_framegen_gen.inc, build thu cho Switch.
set -e
export DEVKITPRO=/opt/devkitpro
L=/mnt/c/port/tools/lsfg/lsfg_switch
RB=~/hoc/renut_nx_ultimate_base
NS=~/hoc/NetherSX2_nx
cd $L && find . -name "*.cpp" -o -name "*.h" -o -name "*.hpp" -o -name "*.txt" -o -name "*.sh" -o -name "*.py" | xargs sed -i 's/\r$//'
rm -rf $L/third_party && mkdir -p $L/third_party/{scheduler,bridge,renut}
cp -r $RB/app/thirdparty/lsfg-deko3d $L/third_party/lsfg-deko3d
cp $RB/app/src/renut_engine/gpu/backend/lsfg_order.h $L/third_party/renut/
cp -r $NS/third_party/lsfg-vk $L/third_party/lsfg-vk
cp $NS/source/lsfg/SwitchLSFGScheduler.cpp $NS/source/lsfg/SwitchLSFGScheduler.h $L/third_party/scheduler/
cp $NS/source/lsfg/lsfg_bridge.cpp $NS/source/lsfg/lsfg_bridge.h $L/third_party/bridge/
echo "renut_nx_ultimate_base $(git -C $RB log -1 --format=%h) | NetherSX2_nx $(git -C $NS log -1 --format=%h)" > $L/third_party/NGUON.txt
python3 $L/tools/tao_dk_framegen.py $RB $L/src
B=~/lsfg_switch_build
rm -rf $B
set +e
cmake -S $L -B $B -G Ninja -DCMAKE_TOOLCHAIN_FILE=$DEVKITPRO/cmake/Switch.cmake -DCMAKE_BUILD_TYPE=Release > /tmp/lsw_cfg.log 2>&1 || { tail -20 /tmp/lsw_cfg.log; exit 1; }
cmake --build $B -j4 -- -k 0 > /tmp/lsw_build.log 2>&1
echo "rc=$?"
grep -E "error:" /tmp/lsw_build.log | sed 's#.*/lsfg_switch/##' | sort | uniq -c | sort -rn | head -30
tail -2 /tmp/lsw_build.log
ls -la $B/*.a 2>/dev/null

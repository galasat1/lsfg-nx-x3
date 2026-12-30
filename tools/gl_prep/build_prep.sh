#!/bin/bash
# Build lsfg_gl_prep (x86, WSL) roi tao cache GLSL tu Lossless.dll (doc DLL, KHONG gui di dau).
set -e
P=/mnt/c/port/tools/lsfg/lsfg_switch/tools/gl_prep
NS=~/hoc/NetherSX2_nx/third_party/lsfg-deko3d
SC=~/hoc/SPIRV-Cross
test -d $SC || git clone -q --depth 1 https://github.com/KhronosGroup/SPIRV-Cross.git $SC
sed -i 's/\r$//' $P/*.cpp $P/*.sh
B=~/lsfg_gl_prep_build; mkdir -p $B/include/lsfg/common
cat > $B/include/lsfg/common/version.hpp <<'EOF'
#pragma once
namespace lsfg::version {
inline constexpr const char *spirv_cross_revision = "host";
inline constexpr const char *uam_revision = "none";
inline constexpr const char *glsl_version = "450";
}
EOF
set +e
g++ -std=c++20 -O1 -w -fexceptions -I$NS/include -I$B/include -I$SC \
  $P/lsfg_gl_prep.cpp $NS/src/error.cpp $NS/src/pe_resources.cpp $NS/src/shader_set.cpp $NS/src/spirv_module.cpp \
  $NS/src/translate.cpp $NS/src/sha256.cpp \
  $SC/spirv_cfg.cpp $SC/spirv_cross.cpp $SC/spirv_cross_parsed_ir.cpp $SC/spirv_glsl.cpp $SC/spirv_parser.cpp \
  -o $B/lsfg_gl_prep 2> $B/err.log
echo "build rc=$?"; grep -E "error" $B/err.log | head -20
test -x $B/lsfg_gl_prep || exit 1
cp $B/lsfg_gl_prep $P/
OUT=/mnt/c/port/tools/lsfg/the_sd/config/lsfg/Cache/GL
rm -rf $OUT
$B/lsfg_gl_prep /mnt/c/port/tools/lsfg/the_sd/config/lsfg/Lossless.dll $OUT
ls $OUT/Performance | head -5; head -3 $OUT/Performance/index.txt
F=$(ls $OUT/Performance/*.glsl | head -1); echo "== $F"; head -40 $F

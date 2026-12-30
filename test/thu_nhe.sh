#!/bin/bash
cd /mnt/c/port/tools/lsfg/lsfg_switch
python3 tools/va_nhe.py || exit 1
for p in /usr/bin/python3 ~/venv_bb/bin/python ~/venv_cv/bin/python; do
  if $p -c 'import numpy, PIL' 2>/dev/null; then nice $p test/thu_nhe.py 2>&1 | tail -60; exit; fi
done
echo KHONG_CO_NUMPY

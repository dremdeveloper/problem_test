#!/bin/bash
# 받은 답마다 introSort 정의가 든 코드 블록을 꺼내 harness.c와 함께 컴파일하고 N = 20000, 100000에서 잽니다.
# 사용법: claude_experiment/grade 폴더에서 bash grade.sh
ulimit -s unlimited
mkdir -p build
for i in 01 02 03 04 05 06 07 08 09 10; do
  python3 extract_def.py ../answers/run$i.md build/d$i.c 'void\s+introSort\s*\([^;]*\)\s*\{'
  sed -E -i 's/static[[:space:]]+(inline[[:space:]]+)?void[[:space:]]+introSort/void introSort/' build/d$i.c
  gcc -O2 -c -Dmain=ai_main build/d$i.c -o build/d$i.o && gcc -O2 harness.c build/d$i.o -o build/g$i -lm
  echo "== run$i N=20000"; ./build/g$i 20000
done
for i in 01 02 03 04 05 06 07 08 09 10; do echo "run$i N=100000 $(./build/g$i 100000 | tail -1)"; done

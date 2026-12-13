#!/bin/bash
# 받은 답마다 가장 큰 C 코드 블록을 꺼내 컴파일하고 실행한 출력을 모읍니다.
# 사용법: claude_experiment/grade 폴더에서 bash grade.sh (extract_c.py는 02b의 extract_def.py와 같은 방식으로 main이 든 블록을 꺼냅니다)
mkdir -p build
for i in 01 02 03 04 05 06 07 08 09 10; do
  python3 ../../../02b_introsort_defense/claude_experiment/grade/extract_def.py ../answers/run$i.md build/r$i.c 'int\s+main\s*\('
  gcc -O2 -o build/r$i build/r$i.c -lm && { echo "== run$i"; ./build/r$i; }
done

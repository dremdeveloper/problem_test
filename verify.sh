#!/usr/bin/env bash
# 부록 문제의 풀이와 확인 도구를 실행하고, 계산 결과가 기록된 값과 같은지 봅니다.
# 걸린 시간은 실행 환경마다 다르므로 비교하지 않고 계산 결과만 비교합니다.
#
#   bash verify.sh          빠른 확인 (67개 항목, 약 25초)
#   bash verify.sh --long   오래 걸리는 항목까지 (81개 항목, 약 5분, 코어 4개 기준)
#
# make로 bin/ 아래에 프로그램을 먼저 만들어 둬야 합니다.

set -u
cd "$(dirname "$0")"
B=bin
W=work
mkdir -p "$W"
LONG=0
[ "${1:-}" = "--long" ] && LONG=1

pass=0
fail=0
failed_names=()

ok()  { pass=$((pass + 1)); printf '  통과  %s\n' "$1"; }
bad() { fail=$((fail + 1)); failed_names+=("$1"); printf '  실패  %s\n' "$1"; [ -n "${2:-}" ] && printf '%s\n' "$2" | tail -5 | sed 's/^/        /'; }

# expect 이름 "기대하는 문자열" 명령...
# 명령의 출력(표준 출력과 표준 오류)에 기대하는 문자열이 들어 있으면 통과입니다.
expect() {
    local name=$1 want=$2; shift 2
    local out
    out=$("$@" 2>&1)
    if grep -qF -- "$want" <<<"$out"; then ok "$name"; else bad "$name" "$out"; fi
}

# same 이름 정답파일 명령...
# 명령의 표준 출력이 정답 파일과 한 글자도 다르지 않으면 통과입니다.
same() {
    local name=$1 answer=$2; shift 2
    local out
    out=$("$@" 2>/dev/null)
    if diff -q <(printf '%s\n' "$out") "$answer" >/dev/null; then ok "$name"; else bad "$name" "$(diff <(printf '%s\n' "$out") "$answer" | head -5)"; fi
}

if [ ! -x "$B/01_check01" ]; then
    echo "bin/ 아래에 프로그램이 없습니다. 먼저 make를 실행하세요."
    exit 2
fi

echo "[01] 해시 충돌"
expect "몸풀기 31 해시: 32768개가 같은 해시" "32768개의 해시값이 모두 같음 (값 4207733696)" $B/01_warmup_hash31
expect "FNV-1a 다중 충돌: 32768개, 90자" "해시값 모두 같음: 예 (값 2271755995)" $B/01_fnv1a_multicollision
expect "FNV-1a 다중 충돌: 모두 다르고 소문자" "모두 서로 다름: 예, 모두 소문자: 예, 길이: 90자" $B/01_fnv1a_multicollision
expect "충돌 쌍 찾는 시도 횟수" "시도 1113476번" $B/01_fnv1a_multicollision
expect "삽입 순서 실험: 사전 순서는 충돌 없음" "사전 순서: 1048576개를 다 만들어도 충돌 없음" $B/01_order_experiment
expect "삽입 순서 실험: 섞은 순서" "섞은 순서: 39123번째" $B/01_order_experiment
$B/01_fnv1a_multicollision --print > $W/01_fnv.txt 2>/dev/null
$B/01_warmup_hash31 --print > $W/01_warmup.txt 2>/dev/null
expect "check01: 본문제 답 통과" "결과: 통과" $B/01_check01 $W/01_fnv.txt
expect "check01: 몸풀기 답 통과" "결과: 통과" $B/01_check01 --hash31 $W/01_warmup.txt
expect "check01: 몸풀기 답을 본문제로 내면 실패" "결과: 실패" $B/01_check01 $W/01_warmup.txt
head -n 30000 $W/01_warmup.txt > $W/01_short.txt
expect "check01: 3만 개만 내면 실패" "결과: 실패" $B/01_check01 --hash31 $W/01_short.txt
{ head -n 32767 $W/01_fnv.txt; head -n 1 $W/01_fnv.txt; } > $W/01_dup.txt
expect "check01: 같은 줄이 섞이면 실패" "결과: 실패" $B/01_check01 $W/01_dup.txt
sed '1s/^./z/' $W/01_fnv.txt > $W/01_changed.txt
expect "check01: 한 글자 바뀌면 실패" "결과: 실패" $B/01_check01 $W/01_changed.txt

echo "[02] 인트로 정렬"
expect "원고 퀵 정렬, 모두 같은 값" "200049997" $B/02_introsort_check
expect "인트로 정렬, 적대적 비교 함수" "1061802" $B/02_introsort_check
expect "harness02: 참고 풀이 통과" "결과: 통과" $B/02_check02
expect "harness02: 깊이 한도 1배도 통과" "결과: 통과" $B/02_check02_depth1
expect "harness02: 깊이 한도 4배는 실패" "결과: 실패" $B/02_check02_depth4
expect "중앙값 피벗 공격: 머서 킬러 수열" "25255919" $B/02_med3_attack

echo "[03] 동전 그리디 판별"
expect "몸풀기 7, 5, 1의 반례 10원" "몸풀기 판별기 10원, 피어슨 10원" $B/03_coin_check
expect "시험용 체계의 가장 작은 반례" "가장 작은 반례 1000000006원" $B/03_coin_check
expect "두 방법 스트레스 테스트 불일치 0" "두 방법 불일치 0개" $B/03_coin_check
same "in03 입력 1,008개 체계의 정답" 03_coin_greedy_check/check/ans03.txt $B/03_coin_answer < 03_coin_greedy_check/check/in03.txt

echo "[04] 회의실 그리디 반례"
expect "몸풀기 반례 두 개" "짧은 회의부터 1개, 최적 2개" $B/04_check_examples
expect "check04: 원고의 11개 회의는 반례" "결과: 반례" $B/04_check04 04_meeting_min_overlap/check/example_11.txt
expect "check04: 9개 회의는 다시 세는 규칙의 반례가 아님" "결과: 반례 아님" $B/04_check04 04_meeting_min_overlap/check/example_9_count_once.txt
expect "check04: 9개 회의는 처음 한 번만 세는 규칙의 반례" "처음 한 번만 세는 규칙: 동점 처리에 따라 3 ~ 3개 (반례)" $B/04_check04 04_meeting_min_overlap/check/example_9_count_once.txt
expect "check04: --closed로 보면 11개 회의는 반례가 아님" "결과: 반례 아님" $B/04_check04 --closed 04_meeting_min_overlap/check/example_11.txt
sed 's/^4 7$/3 7/' 04_meeting_min_overlap/check/example_11.txt > $W/04_changed.txt
expect "check04: 회의 하나를 바꾸면 반례가 아님" "결과: 반례 아님" $B/04_check04 $W/04_changed.txt

echo "[05] 스트레스 테스트 공장"
expect "이진 탐색 트리 반례를 노드 3개로 줄임" "줄인 반례 노드 3개" $B/05_factory
expect "동전 반례를 [21, 8, 7]로 줄임" "줄인 반례 [21, 8, 7]" $B/05_factory
expect "델타 디버깅 비교 56번" "델타 디버깅 비교 56번" $B/05_factory
expect "harness05: 카탈란 방법 통과" "결과: 통과" $B/05_check05_uniform
expect "harness05: 무작위 삽입은 실패" "결과: 실패" $B/05_check05_insert

echo "[06] 스택 정렬"
expect "N = 15 카탈란 수" "N = 15일 때 9694845개" $B/06_stack_sortable
expect "K = 2, 3 확장" "K = 2일 때 16384개, K = 3일 때 514229개" $B/06_stack_sortable
expect "칸 수 제한: N = 10까지 전수 조사와 일치" "N=10: 정렬 가능 16796개, 용량별 누적이 동적 계획법과 같음" $B/06_stack_capacity
expect "칸 수 제한: K = 4" "K= 4: 2391485" $B/06_stack_capacity

{ echo "# 스택 하나로 정렬할 수 있는 순열의 수 (칸 수 제한 없음), N = 1 ~ 8"
  $B/06_stack_sortable 2>/dev/null | awk -F' [|] ' '$1 ~ /^[0-9]+$/ {print $1, $2}'
  echo "# N = 15"
  $B/06_stack_sortable 2>/dev/null | sed -n 's/^점화식: N = 15일 때 \([0-9]*\)개.*/15 \1/p'
  echo "# N = 15에서 스택 칸 수가 K개일 때, K = 1 ~ 15"
  $B/06_stack_capacity 2>/dev/null | sed -n 's/^  K= *\([0-9]*\): \([0-9]*\)$/K\1 \2/p'
} > $W/06_ans.txt
if diff -q $W/06_ans.txt 06_stack_sortable/check/ans06.txt >/dev/null; then ok "ans06의 값이 모두 나옴"; else bad "ans06의 값이 모두 나옴" "$(diff $W/06_ans.txt 06_stack_sortable/check/ans06.txt | head -5)"; fi

echo "[07] 요세푸스"
expect "N = 10^18, K = 3" "774011304974515843번" $B/07_josephus
expect "빠른 점화식과 O(N) 점화식 대조" "모두 일치" $B/07_josephus
same "in07 입력 605줄의 정답" 07_josephus/check/ans07.txt $B/07_josephus_answer < 07_josephus/check/in07.txt

echo "[08] 퀵 정렬 평균 비교 횟수"
expect "N = 8 평균 2369/140" "8 | 2369/140 | 2369/140 | 2369/1120 | 2369/1120" $B/08_exact_average
{ echo "# 09장 quickSort( )가 N개의 서로 다른 수의 모든 순열에서 비교하는 횟수의 평균(기약분수)"
  $B/08_exact_average 2>/dev/null | awk -F' [|] ' '$1 ~ /^[0-9]+$/ {print $1, $2}'
} > $W/08_ans.txt
if diff -q $W/08_ans.txt 08_quicksort_exact_average/check/ans08.txt >/dev/null; then ok "ans08의 분수 8개가 모두 나옴"; else bad "ans08의 분수 8개가 모두 나옴" "$(diff $W/08_ans.txt 08_quicksort_exact_average/check/ans08.txt | head -5)"; fi
expect "N = 100만 식으로 계산한 비율" "식으로 계산한 비율 1.2435" $B/08_exact_average

echo "[09] 힙 만들기"
expect "상향식 비교가 2(N-1)을 넘은 N 없음" "상한을 넘은 N의 개수: 0" $B/09_heap_compare
expect "오름차순 100만 개 상향식 비교 합" "1999974" $B/09_heap_compare

echo "[10] 가장 높은 AVL 트리"
expect "높이 10까지 최소 노드 수 공식 일치" "h=10: 최소 노드 143, F(h+2)-1 = 143 일치" $B/10_tallest_avl
expect "check10: 레벨 순서 삽입 통과" "결과: 통과" $B/10_check10 10_tallest_avl/check/sample_level.txt
expect "check10: 오름차순 삽입은 실패" "결과: 실패" $B/10_check10 10_tallest_avl/check/sample_ascending.txt

echo "[11] 탐색 크기 재기"
expect "부분집합 합 N = 20, T = 60 호출 수" "50643" $B/11_subset_calls 20 60
expect "동적 계획법 N = 36, T = 250 호출 수" "호출 수: 6291760698" $B/11_subset_dp 36 250
same "in11 입력 10줄의 정답" 11b_search_tree_estimate/check/ans11.txt $B/11_subset_dp < 11b_search_tree_estimate/check/in11.txt
expect "커누스 추정이 한쪽으로 치우침(정확한 값 이상인 경로 0.1504%)" "정확한 값 이상을 낸 경로: 0.1504%" $B/11_subset_knuth_spread 36 250 1000000 6291760698
expect "첫 갈림길에서 가장 큰 하위 트리 49.3%" "49.3%" $B/11_subset_subtree 36 250 3
expect "N-Queen 13 호출 수" "73712" $B/11_nqueen_count_calls 13 13

echo "[12] 선형 탐사 가정"
expect "m = 100003(공약수 1): 성공 1.00, 실패 27.54" " 100003    1         1.00        27.54" $B/12_probe_gcd
expect "m = 100000(공약수 100): 성공 45.50" " 100000  100        45.50        41.95" $B/12_probe_gcd
expect "선형 탐사 α = 0.9, 20번 평균" "선형탐사 m=100000 α=0.90  20번: 평균   5.469" $B/12_probe_count
expect "체이닝 α = 0.9, 20번 평균" "체이닝 m=100000 α=0.90  20번: 평균   1.450" $B/12_probe_count

echo "[13] 8퍼즐 전체 상태"
$B/13_rank_bfs 2>/dev/null | awk '/거리별/{f=1; next} f && NF==2 {sub(":","",$1); print $1, $2}' > $W/13_dist.txt
if diff -q $W/13_dist.txt 13_8puzzle_all_states/check/ans13.txt >/dev/null; then ok "거리별 배치 수 32줄이 ans13과 같음"; else bad "거리별 배치 수 32줄이 ans13과 같음" "$(diff $W/13_dist.txt 13_8puzzle_all_states/check/ans13.txt | head -5)"; fi
expect "원형 큐 풀이: 1MB 안" "493952바이트" $B/13_circular_queue_bfs
expect "문자열 해시 풀이: 약 6.15MB" "6451712바이트" $B/13_string_hash_bfs

echo "[16] 다익스트라"
expect "한 변 100 도시: 힙과 배열 결과 같음" "4720" $B/16_dijkstra_compare 100 1
$B/16_path_answer 300 300 700 700 > $W/16_path.txt 2>/dev/null
expect "check16: 중간 경로 통과" "결과: 통과" $B/16_check16 $W/16_path.txt 300 300 700 700
sed '5d' $W/16_path.txt > $W/16_broken.txt
expect "check16: 한 줄 빠진 경로 실패" "결과: 실패" $B/16_check16 $W/16_broken.txt 300 300 700 700

echo "[17] 텍스트 비교"
EX=17_text_diff/solution
$B/17_line_diff $EX/example_old.txt $EX/example_new.txt > $W/17_ex.diff 2>/dev/null
expect "check17: 예제 통과" "결과: 통과" $B/17_check17 $EX/example_old.txt $EX/example_new.txt $W/17_ex.diff
{ sed 's/^/-/' $EX/example_old.txt; sed 's/^/+/' $EX/example_new.txt; } > $W/17_all.diff
expect "check17: 전부 지우고 전부 넣으면 실패" "결과: 실패" $B/17_check17 $EX/example_old.txt $EX/example_new.txt $W/17_all.diff
sed '2d' $W/17_ex.diff > $W/17_missing.diff
expect "check17: 한 줄 빠지면 실패" "결과: 실패" $B/17_check17 $EX/example_old.txt $EX/example_new.txt $W/17_missing.diff
$B/17_make_test_files 10000 100 $W/17_old1.txt $W/17_new1.txt >/dev/null 2>&1
$B/17_line_diff $W/17_old1.txt $W/17_new1.txt > $W/17_1.diff 2>$W/17_1.log
expect "17 1만 줄 공통 9932줄, 지움 68, 추가 64" "공통 9932, 지움 68, 추가 64" cat $W/17_1.log
expect "check17: 1만 줄 결과 통과" "결과: 통과" $B/17_check17 $W/17_old1.txt $W/17_new1.txt $W/17_1.diff 9932
expect "check17: 최장 공통 부분 수열 길이가 다르면 실패" "결과: 실패" $B/17_check17 $W/17_old1.txt $W/17_new1.txt $W/17_1.diff 9933

if [ $LONG = 1 ]; then
    echo "[오래 걸리는 항목]"
    expect "04 회의 9개 이하 모든 배치 탐색(약 20초)" "회의 9개: 이어진 배치 29752066가지, 다시 세는 규칙 반례 0가지, 처음 한 번만 세는 규칙 반례 36가지" $B/04_exhaustive_search 3 9
    expect "04 무작위 배치 100만 개 탐색" "다시 세는 규칙 반례 8개, 처음 한 번만 세는 규칙 반례 198개" $B/04_random_search
    expect "11 부분집합 합 N = 36, T = 250 호출 수(약 12초)" "6291760698" $B/11_subset_calls 36 250
    expect "12 키 모양 실험: 이어진 정수, m = 100000 실패 탐색" "m=100000 1부터 연속 성공       1.00  실패     40502.35" $B/12_probe_keys
    expect "12 키 모양 실험: 100의 배수, m = 100003 성공 탐색" "m=100003 100의 배수  성공       1.00  실패        27.57" $B/12_probe_keys
    $B/14_cube_bfs > $W/14_cube.txt 2>&1
    grep -A1 '^180도도 한 번' $W/14_cube.txt | sed -n 2p | awk '{for (i = 2; i <= NF; i++) print i - 2, $i}' > $W/14_htm.txt
    grep -A1 '^90도만 한 번' $W/14_cube.txt | sed -n 2p | awk '{for (i = 2; i <= NF; i++) print i - 2, $i}' > $W/14_qtm.txt
    if diff -q $W/14_htm.txt 14_2x2_cube/check/ans14_htm.txt >/dev/null; then ok "14 180도 포함 거리별 상태 수가 ans14_htm과 같음"; else bad "14 180도 포함 거리별 상태 수가 ans14_htm과 같음" "$(head -8 $W/14_cube.txt)"; fi
    if diff -q $W/14_qtm.txt 14_2x2_cube/check/ans14_qtm.txt >/dev/null; then ok "14 90도만 거리별 상태 수가 ans14_qtm과 같음"; else bad "14 90도만 거리별 상태 수가 ans14_qtm과 같음" "$(head -8 $W/14_cube.txt)"; fi
    expect "14 돌연변이 시험: R 방향을 뒤바꾸면 최장 거리 상태가 30000개" "거리별: 1 9 54 313 1689 8555 41662 194682 770083 1707068 920044 30000" $B/14_mutation_check
    $B/15_queens_speed "$(nproc)" 16 > $W/15_q.txt 2>&1
    expect "15 대칭, 스레드 결과가 기준과 같음(N = 1~12)" "과 기준이 다른 N: 0개" cat $W/15_q.txt
    expect "15 N = 14 해 개수" "N=14: 해 365596 |" cat $W/15_q.txt
    expect "15 N = 15 해 개수" "N=15: 해 2279184 |" cat $W/15_q.txt
    expect "15 N = 16 해 개수" "N=16: 해 14772512 |" cat $W/15_q.txt
    expect "16 한 변 1000 도시 모서리에서 모서리까지" "47006" $B/16_path_answer
    $B/17_make_test_files 100000 1000 $W/17_old.txt $W/17_new.txt >/dev/null 2>&1
    $B/17_line_diff $W/17_old.txt $W/17_new.txt > $W/17_big.diff 2>$W/17_big.log
    expect "17 10만 줄 비교 결과 통과(약 40초)" "결과: 통과" $B/17_check17 $W/17_old.txt $W/17_new.txt $W/17_big.diff
    expect "17 10만 줄 공통 99324줄, 지움 676, 추가 661" "공통 99324, 지움 676, 추가 661" cat $W/17_big.log
    expect "check17: 안내 문서의 값 99324와 비교해도 통과" "결과: 통과" $B/17_check17 $W/17_old.txt $W/17_new.txt $W/17_big.diff 99324
fi

echo
echo "통과 $pass, 실패 $fail"
if [ $fail -gt 0 ]; then
    printf '실패한 항목: %s\n' "${failed_names[@]}"
    exit 1
fi

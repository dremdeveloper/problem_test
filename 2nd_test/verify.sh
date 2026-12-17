#!/usr/bin/env bash
# 2차 검수본 검증. 시간은 비교하지 않고 계산 결과만 봅니다. 원고(appendix_final.md)의 수치와 확인 도구의 판정을 함께 확인합니다.
cd "$(dirname "$0")" && mkdir -p work
P=0; F=0
ok(){ if [ "$2" = 1 ]; then P=$((P+1)); echo "  통과  $1"; else F=$((F+1)); echo "  실패  $1"; fi; }
has(){ if grep -qF -- "$3" <<<"$2"; then ok "$1" 1; else ok "$1" 0; fi; }        # 이름, 출력, 들어 있어야 할 글
same(){ if diff -q "$2" "$3" >/dev/null; then ok "$1" 1; else ok "$1" 0; fi; }
fails(){ local n="$1"; shift; if "$@" >/dev/null 2>&1; then ok "$n" 0; else ok "$n" 1; fi; }
B=bin; W=work
echo "[01]"; o=$($B/01_collide $W/w.txt $W/f.txt)
has "15쌍을 찾는 데 1,296,479번" "$o" "시도 1296479번"; has "초깃값을 바꾸면 32,763가지" "$o" "서로 다른 해시값 32763개"
has "몸풀기 파일 통과" "$($B/01_check01 --hash31 $W/w.txt)" "결과: 통과"; o=$($B/01_check01 $W/f.txt); has "본문 파일 통과" "$o" "결과: 통과"; has "check01이 해시값 가짓수를 출력" "$o" "서로 다른 해시값: 1가지"
(sed -n 2p $W/f.txt; tail -n +2 $W/f.txt) > $W/dup.txt; fails "한 줄을 복제하면 실패" $B/01_check01 $W/dup.txt
sed '5s/^./z/' $W/f.txt > $W/chg.txt; fails "한 글자를 바꾸면 실패" $B/01_check01 $W/chg.txt
o=$($B/01_short_blocks); has "5글자 전수에서 서로 다른 해시값 11,881,196개" "$o" "서로 다른 해시값 11881196개"; has "4글자 전수에서 겹침 없음" "$o" "전체 456976개, 서로 다른 해시값 456976개"
has "길이가 다른 쌍은 초깃값을 바꾸면 갈라짐" "$(python3 01_hash_flooding/solution/seed_pair.py)" "초깃값 1: 842274756 4281935398"
echo "[02]"; o=$($B/02_check02); has "깊이 28에 이르면 힙 정렬: 통과" "$o" "결과: 통과"
for v in 327063 282672 517179 619588 880397 745383 1061802; do has "정답 표 $v" "$o" "비교 ${v}회"; done
has "깊이 28을 넘을 때로 짜면 1,081,109회이고 통과" "$($B/02_gt)" "비교 1081109회 (N log₂N의 3.78배)"
for v in le floyd cut16 depth1; do has "구현 변형 $v 통과" "$($B/02_$v)" "결과: 통과"; done
for v in depth4 nolimit direct lose; do fails "틀린 구현 $v 실패" $B/02_$v; done
o=$($B/02_nolimit); for v in 518623 200049997 7783277 25255919 100030000; do has "A_1_3의 비교 횟수 $v" "$o" "비교 ${v}회"; done
echo "[03]"; $B/03_coin < 03_coin_greedy_check/check/in03.txt > $W/o3; same "in03.txt 1,012줄 일치" $W/o3 03_coin_greedy_check/check/ans03.txt
has "무작위 3만 체계 동적 계획법과 일치" "$($B/03_coin --stress 30000)" "불일치 0개"
[ "$($B/03_first < 03_coin_greedy_check/check/in03.txt | paste -d'|' - 03_coin_greedy_check/check/ans03.txt | awk -F'|' '$1!=$2' | wc -l)" = 712 ]; ok "첫 후보를 반환하는 실수는 712줄에서 틀림" $((1-$?))
$B/03_int32 < 03_coin_greedy_check/check/in03.txt > $W/o3; same "32비트 정수로도 모두 일치" $W/o3 03_coin_greedy_check/check/ans03.txt
echo "[04]"; has "회의 11개 반례" "$($B/04_check04 04_meeting_min_overlap/check/example_11.txt)" "결과: 반례"
(echo 11; echo "0 20 30 50 60 80 90 110 10 40 11 39 12 38 40 70 70 100 71 101 72 102" | xargs -n2) > $W/d11.txt; has "서로 다른 구간 11개 반례" "$($B/04_check04 $W/d11.txt)" "3 ~ 3개 (반례)"
fails "끝과 시작이 같을 때 겹친다고 보면 반례 아님" $B/04_check04 --closed 04_meeting_min_overlap/check/example_11.txt
o=$(python3 04_meeting_min_overlap/solution/search.py 2000); has "몸풀기 두 반례" "$o" "짧은 회의 먼저 1 최적 2 / 일찍 시작 먼저 1 최적 2"; has "한 번만 세는 규칙의 9개 반례" "$o" "처음 한 번만 세는 규칙: (3, 3)"
echo "[05]"; o=$($B/05_factory 1 200000); [ "$(grep -c '200000번 모두 일치' <<<"$o")" = 3 ]; ok "맞는 세 함수 20만 번 일치" $((1-$?)); [ "$(grep -c '아니요(1-최소)' <<<"$o")" = 3 ]; ok "틀린 세 함수의 반례가 1-최소까지 줄어듦" $((1-$?))
has "균등 생성기 통과" "$($B/05_check05_uniform)" "결과: 통과"; fails "삽입 생성기 실패" $B/05_check05_insert
o=$(python3 05_stress_test_factory/solution/minimal_sizes.py); has "크기가 다른 1-최소 (1, 4, 6)" "$o" "(1, 4, 6)"; has "크기가 다른 1-최소 (1, 3, 5, 6)" "$o" "(1, 3, 5, 6)"
echo "[06]"; o=$(python3 06_stack_sortable/solution/stack.py); [ "$(grep -c '어긋남 0, N 앞은 항상 1~k: True.*일치 True' <<<"$o")" = 8 ]; ok "N = 1~8 전수 대조" $((1-$?)); has "N = 15, K = 1~15" "$o" "[1, 16384, 514229, 2391485, 5057369, 7319744, 8704089, 9358677, 9603089, 9675125, 9691625, 9694469, 9694817, 9694844, 9694845]"
o=$(python3 06_stack_sortable/solution/false_proof.py); has "틀린 주장의 반례: N = 4에서 2개" "$o" "N=4: 이웃한 세 수 검사는 통과하지만 정렬할 수 없는 순열 2개"; has "N = 8에서 8,746개" "$o" "8746개"
echo "[07]"; $B/07_josephus < 07_josephus/check/in07.txt > $W/o7; same "in07.txt 611줄 일치" $W/o7 07_josephus/check/ans07.txt; o=$($B/07_josephus --stress); has "원형 리스트, O(N) 점화식과 3만 쌍 일치" "$o" "불일치 0"; has "K = 3 반복 103번" "$o" "774011304974515843, 반복 103번"; has "K = 1,000 반복 36,097번" "$o" "반복 36097번"
($B/07_nok1 < 07_josephus/check/in07.txt > $W/o7) 2>/dev/null; if diff -q $W/o7 07_josephus/check/ans07.txt >/dev/null; then ok "K = 1을 빠뜨린 코드가 잡힘" 0; else ok "K = 1을 빠뜨린 코드가 잡힘" 1; fi
echo "[08]"; o=$($B/08_average); [ "$(grep -c '점화식 일치, 닫힌식 일치' <<<"$o")" = 8 ]; ok "분수 8개: 전수, 점화식, 닫힌식 일치" $((1-$?)); grep '^N=[1-8] ' <<<"$o" | sed -E 's/^N=([0-9]) .* = ([0-9]+\/[0-9]+),.*/\1 \2/' > $W/o8; same "ans08.txt와 일치" $W/o8 08_quicksort_exact_average/check/ans08.txt; has "100만에서 식의 비율 1.24" "$o" "1.2435"
echo "[09]"; o=$($B/09_heap); has "힙 성질 확인, 2(N-1) 상한" "$o" "힙 성질·원소 보존 실패 0, N=1~5000 오름차순 상향식이 2(N-1)을 넘은 N 0개"; has "오름차순 100만 17.95" "$o" "삽입 17.9514"; has "올라간 단계 평균 1.28" "$($B/09_levels)" "평균 1.28"
echo "[10]"; o=$(python3 10_tallest_avl/solution/tallest.py $W/o10.txt); has "레벨 순서: 회전 0, 높이 6" "$o" "(0, 0, 6, True)"; has "전위 순서: 회전 18, 첫 회전 3번째, 높이 5" "$o" "(18, 3, 5, True)"
has "check10 통과" "$($B/10_check10 $W/o10.txt)" "결과: 통과"; tr ' ' '\n' < $W/o10.txt | awk 'NF{print $1+100}' > $W/o10b.txt; fails "101~120을 넣으면 실패" $B/10_check10 $W/o10b.txt
o=$($B/10_count_orders); has "회전 없는 순서 253,808,640가지" "$o" "회전 없는 순서 253808640, 부모가 먼저이기만 한 순서 101015343000"; has "노드 7개는 전수와 같음" "$o" "전수 12"
echo "[11]"; $B/11_subset < 11_search_tree_estimate/check/in11.txt > $W/o11; same "in11.txt 10줄 일치" $W/o11 11_search_tree_estimate/check/ans11.txt; has "끝까지 돌린 값(30, 200)" "$($B/11_subset --run 30 200)" "244740290 7026242"; has "가지치기를 옮기면 9번이 8번" "$($B/11_subset --move 4 5)" "9번(해 2), 부르기 직전 검사 8번(해 2)"; has "첫 선택 49.3%" "$($B/11_subset --first 36 250)" "첫 선택 1: 49.3%"
echo "[12]"; o=$($B/12_probe); has "100의 배수, m = 100,000" "$o" "성공 45.500 실패표본 41.956 실패가중 41.949 자리균등 41.950 다음에 들어올 키 10000개 91.000"; has "이어진 정수의 다음 키는 1번" "$o" "40501.450 다음에 들어올 키 10000개 1.000"; has "100의 배수, m = 100,003" "$o" "자리균등 27.549 다음에 들어올 키 10001개 1.000"; has "최대공약수 50이면 23.00" "$($B/12_probe --gcd)" "최대공약수 50: 성공 23.00"
echo "[13]"; $B/13_puzzle > $W/o13; same "ans13.txt 32행 일치" $W/o13 13_8puzzle_all_states/check/ans13.txt; o=$($B/13_puzzle --info); has "493,952바이트" "$o" "493952바이트"; has "번호 왕복, 홀짝성, 되돌리기" "$o" "번호 왕복 실패 0, 홀짝성과 방문이 다른 배치 0, 되돌리기 실패 0"; has "행 경계 실수: 방문 수는 같고 최장 28" "$($B/13_wrap --info)" "방문 181440, 최장 28"
echo "[14]"; $B/14_cube htm > $W/h; $B/14_cube qtm > $W/q; same "HTM 거리표" $W/h 14_2x2_cube/check/ans14_htm.txt; same "QTM 거리표" $W/q 14_2x2_cube/check/ans14_qtm.txt; has "스티커 모델 등 네 검사" "$($B/14_cube --check)" "번호 왕복 실패 0, 회전 뒤 역회전 실패 0, 같은 회전 4번 실패 0, 스티커 모델과 다른 회전 0/300000"
o=$($B/14_cube --mutants); [ "$(grep -c '| 걸림 |$' <<<"$o")" = 7 ]; ok "돌연변이 7가지 모두 스티커 모델에 걸림" $((1-$?)); has "반시계 정의는 거리표를 통과" "$o" "| R을 반시계 방향으로 정의 | 통과 | 3674160 통과 | 11 (2644) | 통과 | 통과 | 걸림 |"
echo "[15]"; for n in 1 2 3 4 5 6 7 8 9 10 11 12 13 14; do $B/15_queens $n; done > $W/q15; awk '{split($3,a,"/"); if(a[1]!=a[2]||a[2]!=a[3]) b=1; sub("N=","",$1); print $1, a[1]} END{exit b}' $W/q15 > $W/q15n; ok "N = 1~14 기준, 대칭, 스레드 일치" $((1-$?)); head -14 15_nqueen_speed/check/ans15.txt > $W/a15; same "ans15.txt와 일치" $W/q15n $W/a15
has "N = 13 방문 수" "$(cat $W/q15)" "방문 4674890 -> 2531729 (54.16%)"; has "가운데 열 실수는 5개 N" "$($B/15_queens --mistake)" "11(3030, 정답 2680) -> 5개"
echo "[16]"; $B/16_engine path $W/p16 > /dev/null; has "표준 도시 47,006" "$($B/16_check16 $W/p16)" "최단 시간 47006"; $B/16_engine path $W/p16b 250 250 750 750 1000 50 >/dev/null; has "도로 50~100 도시의 (250,250)~(750,750) 61,727" "$($B/16_check16 $W/p16b 250 250 750 750 1000 50)" "최단 시간 61727"; sed 1000d $W/p16 > $W/p16c; fails "교차로 하나를 빼면 실패" $B/16_check16 $W/p16c
o=$($B/16_engine astar); has "A* 96.8%" "$o" "확정 820393 | x1.0: 96.8%, 시간 23669"; has "A* 38.9%, 1.5배 65,022" "$o" "x1.0: 38.9%, 시간 61727 | x1.5: 0.1%, 시간 65022"
echo "[17]"; $B/17_make_test_files 10000 100 $W/o1 $W/n1; $B/17_diff $W/o1 $W/n1 > $W/d1 2>/dev/null; has "1만 줄: 공통 9,932" "$($B/17_check17 $W/o1 $W/n1 $W/d1)" "같음 9932, 지움 68, 추가 64"
$B/17_hashonly $W/o1 $W/n1 > $W/d1h 2>/dev/null; fails "해시값만 비교하면 실패" $B/17_check17 $W/o1 $W/n1 $W/d1h; $B/17_greedy $W/o1 $W/n1 > $W/d1g 2>/dev/null; fails "최소가 아닌 변경은 실패" $B/17_check17 $W/o1 $W/n1 $W/d1g
o=$(python3 17_text_diff/solution/stress.py $B/17_diff $B/17_check17); has "작은 파일 1,000쌍" "$o" "실패 0"; [ "$(grep -c '(True, True)' <<<"$o")" = 7 ]; ok "특수 입력 7가지" $((1-$?)); has "6줄 예의 가운데 지점" "$(python3 17_text_diff/solution/trace6.py)" "합 [2, 3, 4, 3, 3, 2, 2]"
if [ "$1" = --long ]; then echo "[오래 걸리는 확인]"
has "04 무작위 6만 벌: 2벌, 69벌" "$(python3 04_meeting_min_overlap/solution/search.py 60000)" "모든 동률에서 실패 2벌, 어떤 동률에서만 실패 69벌"
has "08 값의 종류 1,000가지면 20.67배" "$($B/08_duplicates)" "식의 20.67배"
has "10 실제 삽입으로 센 높이 5: 2,160" "$($B/10_count_by_insert)" "모양 128가지로 나누면 2160"
has "11 끝까지 돌린 6,291,760,698번" "$($B/11_subset --run 36 250)" "6291760698 187385984"; has "11 가지치기를 옮기면 74.8%" "$($B/11_subset --move 36 250)" "4704403351번(해 187385984), 74.8%"
o=$($B/11_subset --est 36 250 100000; $B/11_subset --est 36 250 1000000); has "11 추정 10만" "$o" "평균 26.17% 중앙값 6.79%"; has "11 추정 100만" "$o" "평균 32.27% 중앙값 20.60%"
o=$($B/15_queens --par 17 2); has "15 N = 17 해와 방문 수" "$o" "해 95815104, 방문 4276033037"
$B/17_make_test_files 100000 1000 $W/o2 $W/n2; $B/17_diff $W/o2 $W/n2 > $W/d2 2>/dev/null; has "17 10만 줄" "$($B/17_check17 $W/o2 $W/n2 $W/d2)" "같음 99324, 지움 676, 추가 661"
fi
echo; echo "통과 $P, 실패 $F"; [ $F = 0 ]

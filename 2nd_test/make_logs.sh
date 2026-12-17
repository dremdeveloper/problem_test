#!/usr/bin/env bash
# 문제별 실행 로그를 NN_폴더/claude_experiment/grade/results.txt에 다시 씁니다(약 5분).
cd "$(dirname "$0")" && mkdir -p work
B=bin; W=work; CUR=
start(){ CUR=$1/claude_experiment/grade/results.txt; printf '# %s 실행 로그\n# 환경: %s, %s, %s코어\n' "$1" "$(gcc --version | head -1)" "$(sed -n 's/^model name.*: //p' /proc/cpuinfo | head -1)" "$(nproc)" > "$CUR"; }
run(){ printf '\n$ %s\n' "$*" >> "$CUR"; bash -c "$*" 2>&1 | grep -v 'Floating point' >> "$CUR"; printf '(종료 코드 %s)\n' "${PIPESTATUS[0]}" >> "$CUR"; }
start 01_hash_flooding; run $B/01_collide $W/w.txt $W/f.txt; run $B/01_check01 --hash31 $W/w.txt; run $B/01_check01 $W/f.txt; run "(sed -n 2p $W/f.txt; tail -n +2 $W/f.txt) > $W/dup.txt; $B/01_check01 $W/dup.txt"; run "sed '5s/^./z/' $W/f.txt > $W/chg.txt; $B/01_check01 $W/chg.txt"; run $B/01_short_blocks; run $B/01_collide $W/w5.txt $W/f5.txt 5; run python3 01_hash_flooding/solution/seed_pair.py
start 02_introsort_defense; for v in check02 gt le floyd cut16 depth1 depth4 nolimit direct lose; do run $B/02_$v; done; run $B/02_check02 100000
start 03_coin_greedy_check; run "$B/03_coin < 03_coin_greedy_check/check/in03.txt | diff -q - 03_coin_greedy_check/check/ans03.txt && echo 1012줄 일치"; run $B/03_coin --stress 30000; run "printf '1 1\n3 7 5 1\n5 999999997 999999937 500000003 7 1\n3 1000000000 999999999 1\n' | $B/03_coin"; run "$B/03_first < 03_coin_greedy_check/check/in03.txt | paste -d'|' - 03_coin_greedy_check/check/ans03.txt | awk -F'|' '\$1!=\$2' | wc -l"; run "$B/03_int32 < 03_coin_greedy_check/check/in03.txt | diff -q - 03_coin_greedy_check/check/ans03.txt && echo 32비트로도 일치"
start 04_meeting_min_overlap; run python3 04_meeting_min_overlap/solution/search.py 60000; run $B/04_check04 04_meeting_min_overlap/check/example_11.txt; run $B/04_check04 --closed 04_meeting_min_overlap/check/example_11.txt; run $B/04_check04 04_meeting_min_overlap/check/example_9_count_once.txt; run $B/04_check04 $W/d11.txt
start 05_stress_test_factory; for s in 1 2 3; do run $B/05_factory $s 200000; done; run $B/05_check05_uniform; run $B/05_check05_insert; run python3 05_stress_test_factory/solution/minimal_sizes.py
start 06_stack_sortable; run python3 06_stack_sortable/solution/stack.py; run python3 06_stack_sortable/solution/false_proof.py
start 07_josephus; run "$B/07_josephus < 07_josephus/check/in07.txt | diff -q - 07_josephus/check/ans07.txt && echo 611줄 일치"; run $B/07_josephus --stress; run "$B/07_nok1 < 07_josephus/check/in07.txt > /dev/null"
start 08_quicksort_exact_average; run $B/08_average; run $B/08_duplicates
start 09_heap_insert_vs_build; run $B/09_heap; run $B/09_levels
start 10_tallest_avl; run python3 10_tallest_avl/solution/tallest.py $W/o10.txt; run $B/10_check10 $W/o10.txt; run $B/10_check10 $W/o10b.txt; run $B/10_count_orders; run $B/10_count_by_insert
start 11_search_tree_estimate; run "$B/11_subset < 11_search_tree_estimate/check/in11.txt"; run $B/11_subset --run 36 250; run $B/11_subset --move 4 5; run $B/11_subset --move 36 250; run $B/11_subset --first 36 250; run $B/11_subset --est 36 250 100000; run $B/11_subset --est 36 250 1000000; run $B/11_subset --queen 14 100000
start 12_probing_key_patterns; run $B/12_probe; run $B/12_probe --load; run $B/12_probe --gcd; run $B/12_probe --mix
start 13_8puzzle_all_states; run $B/13_puzzle; run $B/13_puzzle --info; run $B/13_wrap --info; run "$B/13_wrap | head -4"
start 14_2x2_cube; run $B/14_cube htm; run $B/14_cube qtm; run $B/14_cube --check; run $B/14_cube --mutants
start 15_nqueen_speed; for n in 1 2 3 4 5 6 7 8 9 10 11 12 13 14; do run $B/15_queens $n; done; run $B/15_queens --mistake; run $B/15_queens --time 14 10; run $B/15_queens --par 17 1; run $B/15_queens --par 17 2
start 16_dijkstra_1m; run $B/16_engine path $W/p16; run $B/16_check16 $W/p16; run $B/16_engine path $W/p16b 250 250 750 750 1000 50; run $B/16_check16 $W/p16b 250 250 750 750 1000 50; run $B/16_engine stats; run $B/16_engine astar
start 17_text_diff; run python3 17_text_diff/solution/stress.py $B/17_diff $B/17_check17; run python3 17_text_diff/solution/trace6.py; run "$B/17_make_test_files 100000 1000"; for s in "10000 100" "100000 1000"; do run "$B/17_make_test_files $s $W/o $W/n; python3 -c \"import resource,subprocess,time;t=time.time();subprocess.run(['$B/17_diff','$W/o','$W/n'],stdout=open('$W/d','wb'));print('%.2f초, 최대 상주 메모리 %d바이트'%(time.time()-t,resource.getrusage(resource.RUSAGE_CHILDREN).ru_maxrss*1024))\"; $B/17_check17 $W/o $W/n $W/d"; done; run "$B/17_make_test_files 10000 100 $W/o $W/n; $B/17_hashonly $W/o $W/n > $W/d; $B/17_check17 $W/o $W/n $W/d"; run "$B/17_greedy $W/o $W/n > $W/d; $B/17_check17 $W/o $W/n $W/d"
echo 로그 17개를 썼습니다

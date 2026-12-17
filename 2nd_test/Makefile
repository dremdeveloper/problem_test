# 부록 「AI와 함께 한 걸음 더」 2차 검수본의 풀이와 확인 도구를 빌드합니다.
#   make            모든 프로그램을 bin/에 빌드
#   make verify     빠른 검증
#   make verify-long  오래 걸리는 검증까지
#   make logs       문제별 실행 로그(claude_experiment/grade/results.txt)를 다시 만듦
#   make clean
# make가 없으면 문제 폴더의 README.md에 적힌 gcc 명령으로 하나씩 빌드하세요.
CC     ?= gcc
CFLAGS ?= -O2 -std=gnu11 -Wall -Wextra -Wno-misleading-indentation -Wno-stringop-overflow
LDLIBS  = -lm
B = bin
P = $(addprefix $(B)/, 01_collide 01_short_blocks 01_check01 02_check02 02_gt 02_le 02_floyd 02_cut16 02_depth1 02_depth4 02_nolimit 02_direct 02_lose \
  03_coin 03_first 03_int32 04_check04 05_factory 05_check05_uniform 05_check05_insert 07_josephus 07_nok1 08_average 08_duplicates 09_heap 09_levels \
  10_check10 10_count_orders 10_count_by_insert 11_subset 12_probe 13_puzzle 13_wrap 14_cube 15_queens 16_engine 16_gen16 16_check16 \
  17_diff 17_hashonly 17_greedy 17_make_test_files 17_check17)
all: $(P)
$(B):
	mkdir -p $(B)
$(B)/01_collide: 01_hash_flooding/solution/collide.c | $(B) ; $(CC) $(CFLAGS) -o $@ $<
$(B)/01_short_blocks: 01_hash_flooding/solution/short_blocks.c | $(B) ; $(CC) $(CFLAGS) -o $@ $<
$(B)/01_check01: 01_hash_flooding/check/check01.c | $(B) ; $(CC) $(CFLAGS) -o $@ $<
# 02: 기본은 원고의 정의(깊이 28에 이르면 힙 정렬, partition은 <)
S2 = 02_introsort_defense/check/harness02.c 02_introsort_defense/solution/introsort.c
$(B)/02_check02:  $(S2) | $(B) ; $(CC) $(CFLAGS) -DSTRICT=1 -DLT -o $@ $(S2) $(LDLIBS)
$(B)/02_gt:       $(S2) | $(B) ; $(CC) $(CFLAGS) -DSTRICT=0 -DLT -o $@ $(S2) $(LDLIBS)
$(B)/02_le:       $(S2) | $(B) ; $(CC) $(CFLAGS) -DSTRICT=1 -o $@ $(S2) $(LDLIBS)
$(B)/02_floyd:    $(S2) | $(B) ; $(CC) $(CFLAGS) -DSTRICT=1 -DLT -DFLOYD -o $@ $(S2) $(LDLIBS)
$(B)/02_cut16:    $(S2) | $(B) ; $(CC) $(CFLAGS) -DSTRICT=1 -DLT -DHEAPCUT=16 -o $@ $(S2) $(LDLIBS)
$(B)/02_depth1:   $(S2) | $(B) ; $(CC) $(CFLAGS) -DSTRICT=1 -DLT -DDEPTH=1 -o $@ $(S2) $(LDLIBS)
$(B)/02_depth4:   $(S2) | $(B) ; $(CC) $(CFLAGS) -DSTRICT=1 -DLT -DDEPTH=4 -o $@ $(S2) $(LDLIBS)
$(B)/02_nolimit:  $(S2) | $(B) ; $(CC) $(CFLAGS) -DLT -DNOLIMIT -o $@ $(S2) $(LDLIBS)
$(B)/02_direct:   $(S2) | $(B) ; $(CC) $(CFLAGS) -DSTRICT=1 -DDIRECT -o $@ $(S2) $(LDLIBS)
$(B)/02_lose:     $(S2) | $(B) ; $(CC) $(CFLAGS) -DSTRICT=1 -DLT -DLOSE -o $@ $(S2) $(LDLIBS)
$(B)/03_coin:  03_coin_greedy_check/solution/coin.c | $(B) ; $(CC) $(CFLAGS) -o $@ $<
$(B)/03_first: 03_coin_greedy_check/solution/coin.c | $(B) ; $(CC) $(CFLAGS) -DFIRST -o $@ $<
$(B)/03_int32: 03_coin_greedy_check/solution/coin.c | $(B) ; $(CC) $(CFLAGS) -DINT32 -o $@ $<
$(B)/04_check04: 04_meeting_min_overlap/check/check04.c | $(B) ; $(CC) $(CFLAGS) -o $@ $<
$(B)/05_factory: 05_stress_test_factory/solution/factory.c | $(B) ; $(CC) $(CFLAGS) -o $@ $<
$(B)/05_check05_uniform: 05_stress_test_factory/check/harness05.c 05_stress_test_factory/solution/factory.c | $(B) ; $(CC) $(CFLAGS) -DLIB -o $@ $^ $(LDLIBS)
$(B)/05_check05_insert: 05_stress_test_factory/check/harness05.c 05_stress_test_factory/solution/insert_tree.c | $(B) ; $(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)
$(B)/07_josephus: 07_josephus/solution/josephus.c | $(B) ; $(CC) $(CFLAGS) -o $@ $<
$(B)/07_nok1: 07_josephus/solution/josephus.c | $(B) ; $(CC) $(CFLAGS) -DNOK1 -o $@ $<
$(B)/08_%: 08_quicksort_exact_average/solution/%.c | $(B) ; $(CC) $(CFLAGS) -o $@ $< $(LDLIBS)
$(B)/09_%: 09_heap_insert_vs_build/solution/%.c | $(B) ; $(CC) $(CFLAGS) -o $@ $<
$(B)/10_check10: 10_tallest_avl/check/check10.c 10_tallest_avl/check/avl_book.h | $(B) ; $(CC) $(CFLAGS) -o $@ $<
$(B)/10_%: 10_tallest_avl/solution/%.c 10_tallest_avl/check/avl_book.h | $(B) ; $(CC) $(CFLAGS) -o $@ $<
$(B)/11_subset: 11_search_tree_estimate/solution/subset.c | $(B) ; $(CC) $(CFLAGS) -o $@ $<
$(B)/12_probe: 12_probing_key_patterns/solution/probe.c | $(B) ; $(CC) $(CFLAGS) -o $@ $< $(LDLIBS)
$(B)/13_puzzle: 13_8puzzle_all_states/solution/puzzle.c | $(B) ; $(CC) $(CFLAGS) -o $@ $<
$(B)/13_wrap: 13_8puzzle_all_states/solution/puzzle.c | $(B) ; $(CC) $(CFLAGS) -DWRAP -o $@ $<
$(B)/14_cube: 14_2x2_cube/solution/cube.c | $(B) ; $(CC) $(CFLAGS) -o $@ $<
$(B)/15_queens: 15_nqueen_speed/solution/queens.c | $(B) ; $(CC) $(CFLAGS) -pthread -o $@ $<
$(B)/16_engine: 16_dijkstra_1m/solution/engine.c 16_dijkstra_1m/check/city16.h | $(B) ; $(CC) $(CFLAGS) -o $@ $<
$(B)/16_%: 16_dijkstra_1m/check/%.c 16_dijkstra_1m/check/city16.h | $(B) ; $(CC) $(CFLAGS) -o $@ $<
$(B)/17_diff: 17_text_diff/solution/diff.c | $(B) ; $(CC) $(CFLAGS) -o $@ $<
$(B)/17_hashonly: 17_text_diff/solution/diff.c | $(B) ; $(CC) $(CFLAGS) -DHASHONLY -o $@ $<
$(B)/17_greedy: 17_text_diff/solution/diff.c | $(B) ; $(CC) $(CFLAGS) -DGREEDY -o $@ $<
$(B)/17_%: 17_text_diff/check/%.c | $(B) ; $(CC) $(CFLAGS) -o $@ $<
verify: all ; bash verify.sh
verify-long: all ; bash verify.sh --long
logs: all ; bash make_logs.sh
clean: ; rm -rf $(B) work
.PHONY: all verify verify-long logs clean

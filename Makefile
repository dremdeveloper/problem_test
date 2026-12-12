# 부록 「AI와 함께 한 걸음 더」 최종본의 풀이와 확인 도구를 한 번에 빌드합니다.
# 최종본에서 쓰는 문제 폴더는 README의 "최종본" 표에 있습니다.
#   make          모든 프로그램을 bin/ 폴더에 빌드
#   make verify   빌드한 뒤 빠른 검증(67개 항목, 약 25초)
#   make verify-long  오래 걸리는 검증까지(81개 항목, 약 5분)
#   make clean    bin/ 폴더 지우기
# gcc 13(리눅스)에서 확인했습니다. 다른 컴파일러에서도 C99 이상이면 대부분 그대로 됩니다.

CC      ?= gcc
CFLAGS  ?= -O2 -std=gnu11 -Wall -Wextra
LDLIBS  = -lm
B       = bin

PROGRAMS = \
  $(B)/01_warmup_hash31 $(B)/01_fnv1a_multicollision $(B)/01_order_experiment $(B)/01_check01 \
  $(B)/02_book_quicksort $(B)/02_med3_attack $(B)/02_introsort_check $(B)/02_check02 $(B)/02_check02_depth1 $(B)/02_check02_depth4 \
  $(B)/03_coin_check $(B)/03_coin_answer \
  $(B)/04_check_examples $(B)/04_exhaustive_search $(B)/04_random_search $(B)/04_check04 \
  $(B)/05_shape_frequency $(B)/05_factory $(B)/05_check05_uniform $(B)/05_check05_insert \
  $(B)/06_stack_sortable $(B)/06_stack_capacity \
  $(B)/07_josephus $(B)/07_josephus_answer \
  $(B)/08_exact_average \
  $(B)/09_heap_compare \
  $(B)/10_tallest_avl $(B)/10_check10 \
  $(B)/11_subset_calls $(B)/11_subset_dp $(B)/11_subset_knuth $(B)/11_subset_knuth_spread $(B)/11_subset_subtree \
  $(B)/11_nqueen_knuth_estimate $(B)/11_nqueen_count_calls \
  $(B)/12_probe_count $(B)/12_probe_keys $(B)/12_probe_gcd \
  $(B)/13_rank_bfs $(B)/13_string_hash_bfs $(B)/13_circular_queue_bfs \
  $(B)/14_cube_bfs $(B)/14_mutation_check \
  $(B)/15_queens_speed \
  $(B)/16_dijkstra_compare $(B)/16_gen16 $(B)/16_check16 $(B)/16_path_answer \
  $(B)/17_line_diff $(B)/17_make_test_files $(B)/17_check17

all: $(PROGRAMS)

$(B):
	mkdir -p $(B)

$(B)/01_check01: 01_hash_flooding/check/check01.c | $(B)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)
$(B)/01_%: 01_hash_flooding/solution/%.c | $(B)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

$(B)/02_book_quicksort: 02_quicksort_killer/solution/book_quicksort.c | $(B)
	$(CC) -O0 -std=gnu11 -o $@ $< $(LDLIBS)
$(B)/02_med3_attack: 02_quicksort_killer/solution/med3_attack.c | $(B)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)
$(B)/02_introsort_check: 02b_introsort_defense/solution/introsort_check.c | $(B)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)
$(B)/02_check02: 02b_introsort_defense/check/harness02.c 02b_introsort_defense/solution/introsort_reference.c | $(B)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)
$(B)/02_check02_depth1: 02b_introsort_defense/check/harness02.c 02b_introsort_defense/solution/introsort_reference.c | $(B)
	$(CC) $(CFLAGS) -DDEPTH_FACTOR=1 -o $@ $^ $(LDLIBS)
$(B)/02_check02_depth4: 02b_introsort_defense/check/harness02.c 02b_introsort_defense/solution/introsort_reference.c | $(B)
	$(CC) $(CFLAGS) -DDEPTH_FACTOR=4 -o $@ $^ $(LDLIBS)

$(B)/03_%: 03_coin_greedy_check/solution/%.c | $(B)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

$(B)/04_check04: 04_meeting_min_overlap/check/check04.c | $(B)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)
$(B)/04_%: 04_meeting_min_overlap/solution/%.c 04_meeting_min_overlap/solution/greedy_rules.h | $(B)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

$(B)/05_check05_uniform: 05_stress_test_factory/check/harness05.c 05_stress_test_factory/solution/uniform_tree_ref.c | $(B)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)
$(B)/05_check05_insert: 05_stress_test_factory/check/harness05.c 05_stress_test_factory/solution/insert_tree_ref.c | $(B)
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)
$(B)/05_%: 05_stress_test_factory/solution/%.c 05_stress_test_factory/solution/random_tree.h | $(B)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

$(B)/06_stack_capacity: 06b_stack_capacity/solution/stack_capacity.c | $(B)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)
$(B)/06_%: 06_stack_sortable/solution/%.c | $(B)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)
$(B)/07_%: 07_josephus/solution/%.c | $(B)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)
$(B)/08_%: 08_quicksort_exact_average/solution/%.c | $(B)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)
$(B)/09_%: 09_heap_insert_vs_build/solution/%.c | $(B)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

$(B)/10_tallest_avl: 10_tallest_avl/solution/tallest_avl.c 10_tallest_avl/solution/avl_book.h | $(B)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)
$(B)/10_check10: 10_tallest_avl/check/check10.c 10_tallest_avl/check/avl_book.h | $(B)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

$(B)/11_nqueen_count_calls: 11b_search_tree_estimate/solution/count_calls.c | $(B)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)
$(B)/11_nqueen_knuth_estimate: 11b_search_tree_estimate/solution/knuth_estimate.c | $(B)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)
$(B)/11_%: 11b_search_tree_estimate/solution/%.c 11b_search_tree_estimate/solution/knuth_common.h | $(B)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)
$(B)/12_probe_count: 12_linear_probing/solution/probe_count.c | $(B)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)
$(B)/12_%: 12b_probing_key_patterns/solution/%.c | $(B)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)
$(B)/13_%: 13_8puzzle_all_states/solution/%.c 13_8puzzle_all_states/solution/puzzle_common.h | $(B)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)
$(B)/14_%: 14_2x2_cube/solution/%.c 14_2x2_cube/solution/cube_common.h | $(B)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)
$(B)/15_queens_speed: 15_nqueen_speed/solution/queens_speed.c | $(B)
	$(CC) $(CFLAGS) -pthread -o $@ $< $(LDLIBS)

$(B)/16_dijkstra_compare: 16_dijkstra_1m/solution/dijkstra_compare.c | $(B)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)
$(B)/16_path_answer: 16_dijkstra_1m/solution/path_answer.c 16_dijkstra_1m/check/city16.h | $(B)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)
$(B)/16_%: 16_dijkstra_1m/check/%.c 16_dijkstra_1m/check/city16.h | $(B)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

$(B)/17_check17: 17_text_diff/check/check17.c | $(B)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)
$(B)/17_make_test_files: 17_text_diff/solution/make_test_files.c | $(B)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)
$(B)/17_%: 17_text_diff/solution/%.c | $(B)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

verify: all
	bash verify.sh

verify-long: all
	bash verify.sh --long

clean:
	rm -rf $(B) work

.PHONY: all verify verify-long clean

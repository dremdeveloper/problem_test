# 실제 검증 로그

## 01_hash_flooding
COMPILE: 0
hash31: 32768 distinct blocks, seeds 0 and 987654 verified
FNV-1a: 32768 strings, length 90, attempts 997002, hash 1450718844, elapsed 0.042805 s
wall=0.04 sec peak_RSS=12800 KiB

PASS execution


## 02_quicksort_killer
COMPILE: 0
adaptive comparisons 100030000
fixed permutation comparisons 100030000, sorted OK
library qsort adversarial comparisons 267233 (implementation-dependent)
wall=0.69 sec peak_RSS=768 KiB

PASS execution


## 02b_introsort_defense
COMPILE: 0
case 1 calls 330254 sorted 1 limit 1
case 2 calls 951162 sorted 1 limit 1
case 3 calls 876610 sorted 1 limit 1
case 4 calls 20003 sorted 1 limit 1
case 5 calls 736367 sorted 1 limit 1
case 6 calls 794176 sorted 1 limit 1
case 7 calls 1051860 sorted 1 limit 1
wall=0.03 sec peak_RSS=768 KiB

PASS execution


## 03_coin_greedy_check
warmup 10
large 1000000006 seconds 0.0002130430000022443
cross-check systems 9401
wall=2.11 sec peak_RSS=95512 KiB

PASS execution


## 04_meeting_min_overlap
meetings [(0, 2), (3, 5), (6, 8), (9, 11), (1, 4), (1, 4), (1, 4), (4, 7), (7, 10), (7, 10), (7, 10)] optimal 4 all greedy tie outcomes {3}
wall=1.51 sec peak_RSS=95508 KiB

PASS execution


## 05_stress_test_factory
shape 3 5 [9946, 9952, 9995, 10052, 10055]
shape 4 14 [3484, 3512, 3537, 3542, 3547, 3549, 3554, 3562, 3578, 3596, 3602, 3641, 3645, 3651]
10000 cross-checks each OK
shrunk counterexample [(4, 4)]
tree shrunk (10, (5, None, (12, None, None)), None)
PASS execution


## 06_stack_sortable
1 1
2 2
3 5
4 14
5 42
6 132
7 429
8 1430
15 9694845 9694845
wall=1.74 sec peak_RSS=95384 KiB

PASS execution


## 06b_stack_capacity
COMPILE: 0
1 1
2 16384
3 514229
4 2391485
5 5057369
6 7319744
7 8704089
8 9358677
9 9603089
10 9675125
11 9691625
12 9694469
13 9694817
14 9694844
15 9694845
wall=0.00 sec peak_RSS=512 KiB

PASS execution


## 07_josephus
COMPILE: 0
1 1
2 1
3 3
4 1
5 3
6 5
7 7
8 1
9 3
10 5
11 7
12 9
13 11
14 13
15 15
16 1
17 3
18 5
19 7
20 9
21 11
22 13
23 15
24 17
25 19
26 21
27 23
28 25
29 27
30 29
31 31
32 1
large 774011304974515843 seconds 0.00000600
wall=0.00 sec peak_RSS=512 KiB

PASS execution


## 08_quicksort_exact_average
1 0 0
2 1 1
3 8/3 8/3
4 29/6 29/6
5 37/5 37/5
6 103/10 103/10
7 472/35 472/35
8 2369/140 2369/140
wall=1.51 sec peak_RSS=95384 KiB

PASS execution


## 09_heap_insert_vs_build
COMPILE: 0
random insert 2281575 2.281575
random build 1881314 1.881314
ascending insert 17951445 17.951445
ascending build 1999974 1.999974
wall=0.17 sec peak_RSS=8320 KiB

PASS execution


## 10_tallest_avl
1 1 0
2 2 0
3 4 0
4 7 0
5 12 0
6 20 0
insertion order [13, 8, 18, 5, 11, 16, 20, 3, 7, 10, 12, 15, 17, 19, 2, 4, 6, 9, 14, 1]
7 33 0
8 54 0
9 88 0
10 143 0
wall=1.29 sec peak_RSS=95508 KiB

PASS execution


## 11_nqueen_no_formula
COMPILE: 0
1 1
2 0
3 0
4 2
5 10
6 4
7 40
8 92
9 352
10 724
11 2680
12 14200
13 73712
14 365596
No known general closed form; counts do not prove nonexistence.
wall=0.34 sec peak_RSS=512 KiB

PASS execution


## 11b_search_tree_estimate
COMPILE: 0
prediction calls 7836583921 time 387.27 sec (book-loop calibration only)
14 calls 27358553 solutions 365596 bitmask cpu 0.154
15 calls 171129072 solutions 2279184 bitmask cpu 0.954
16 calls 1141190303 solutions 14772512 bitmask cpu 6.434
17 calls 8017021932 solutions 95815104 bitmask cpu 43.333
wall=53.04 sec peak_RSS=512 KiB

PASS execution


## 12_linear_probing
COMPILE: 0
0.50 linear 1.498950 formula 1.500000 chaining 1.248175 error 0.001050
0.70 linear 2.153167 formula 2.166667 chaining 1.347404 error 0.013500
0.90 linear 5.433435 formula 5.500000 chaining 1.448901 error 0.066565
0.95 linear 9.798962 formula 10.500000 chaining 1.474990 error 0.701038
wall=0.03 sec peak_RSS=1280 KiB

PASS execution


## 12b_probing_key_patterns
100000 random successful 5.4188 unsuccessful exact bucket mean 44.82617
100000 consecutive successful 1.0 unsuccessful exact bucket mean 40501.45
100000 multiple100 successful 45.5 unsuccessful exact bucket mean 41.95
100003 random successful 5.458456478744917 unsuccessful exact bucket mean 47.08547743567693
100003 consecutive successful 1.0 unsuccessful exact bucket mean 40502.03499895003
100003 multiple100 successful 1.0 unsuccessful exact bucket mean 27.54923352299431
wall=2.55 sec peak_RSS=113804 KiB

PASS execution


## 13_8puzzle_all_states
states 181440 max 31 distance bytes 362880
0 1
1 2
2 4
3 8
4 16
5 20
6 39
7 62
8 116
9 152
10 286
11 396
12 748
13 1024
14 1893
15 2512
16 4485
17 5638
18 9529
19 10878
20 16993
21 17110
22 23952
23 20224
24 24047
25 15578
26 14560
27 6274
28 3910
29 760
30 221
31 2
6 4 7 8 5 0 3 2 1
8 6 7 2 5 4 3 0 1
wall=0.05 sec peak_RSS=896 KiB
exit=0


## 14_2x2_cube
COMPILE: 0
HTM states 3674160 max 11 farthest 2644 distance bytes 3674160 queue bytes 14696640
0 1
1 9
2 54
3 321
4 1847
5 9992
6 50136
7 227536
8 870072
9 1887748
10 623800
11 2644
QTM states 3674160 max 14 farthest 276 distance bytes 3674160 queue bytes 14696640
0 1
1 6
2 27
3 120
4 534
5 2256
6 8969
7 33058
8 114149
9 360508
10 930588
11 1350852
12 782536
13 90280
14 276
wall=0.62 sec peak_RSS=18560 KiB

PASS execution


## 15_nqueen_speed
COMPILE: 0
base 95815104 44.159441 sec
parallel 95815104 7.610826 sec speedup 5.802 threads 4
wall=51.83 sec peak_RSS=768 KiB

PASS execution


## 16_dijkstra_1m
COMPILE: 0
10000 array 4667 0.111238 heap 4667 0.00171928 path 207
100000 array timeout 2.00183 heap 15710 0.0251091 path 709
1000000 array timeout 2.01179 heap 46679 0.264991 path 2085
wall=4.65 sec peak_RSS=84848 KiB

PASS execution


## 17_text_diff
COMPILE: 0
lines 100000,100000 LCS 98000 deleted 2000 added 2000 replay OK
1000 small LCS cross-checks OK
wall=0.05 sec peak_RSS=24500 KiB

PASS execution


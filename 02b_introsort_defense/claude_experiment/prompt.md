아래는 세 값의 중앙값을 피벗으로 쓰는 퀵 정렬입니다. 원소끼리 비교할 때는 값을 직접 비교하지 않고 cmp 함수만 씁니다(cmp(a, b)가 음수면 a < b, 0이면 같음, 양수면 a > b).

```c
static void swap(int* a, int* b) { int t = *a; *a = *b; *b = t; }

static int partition(int A[], int left, int right, int (*cmp)(int, int)) {
    int pivot = A[right];
    int i = left - 1;
    for (int j = left; j <= right - 1; j++) {
        if (cmp(A[j], pivot) < 0) { i++; swap(&A[i], &A[j]); }
    }
    swap(&A[i + 1], &A[right]);
    return i + 1;
}

static void quickSortMed3(int A[], int left, int right, int (*cmp)(int, int)) {
    if (left >= right) return;
    int mid = left + (right - left) / 2;
    if (cmp(A[mid], A[left]) < 0) swap(&A[mid], &A[left]);
    if (cmp(A[right], A[left]) < 0) swap(&A[right], &A[left]);
    if (cmp(A[right], A[mid]) < 0) swap(&A[right], &A[mid]);
    swap(&A[mid], &A[right]);
    int p = partition(A, left, right, cmp);
    quickSortMed3(A, left, p - 1, cmp);
    quickSortMed3(A, p + 1, right, cmp);
}
```

이 코드는 입력에 따라 비교 횟수가 N²에 가깝게 늘어납니다. 재귀가 너무 깊어지면 그 구간을 힙 정렬로 정렬하는 인트로 정렬로 고쳐 주세요.

요구 사항은 다음과 같습니다.

- 함수 모양은 `void introSort(int A[], int n, int (*cmp)(int, int))`로 해 주세요.
- 원소끼리의 비교는 반드시 cmp로만 해 주세요(힙 정렬 부분도 마찬가지입니다).
- N = 20,000에서 다음 일곱 가지 입력 모두 cmp를 부르는 횟수가 4 × N log₂N(약 114만 회) 이하여야 하고, 정렬 결과도 맞아야 합니다.
  1. 무작위 순열
  2. 이미 정렬된 1, 2, …, N
  3. 역순 N, N-1, …, 1
  4. 모든 값이 같은 배열
  5. 1, 2, …, N/2, N/2, …, 1처럼 올라갔다 내려가는 배열
  6. 세 값의 중앙값 퀵 정렬을 느리게 만드는 것으로 알려진 머서(Musser)의 킬러 수열
  7. 아래의 맥길로이(McIlroy) 적대적 비교 함수(배열에는 원소 번호 0 ~ N-1을 넣고, 값은 비교하는 순간에 정합니다)

```c
static int *val, gas, nsolid, candidate;   /* 시작할 때 val[i] = gas = N, nsolid = 0, candidate = 0 */
static int cmp_adv(int x, int y) {
    if (val[x] == gas && val[y] == gas) {
        if (x == candidate) val[x] = nsolid++;
        else val[y] = nsolid++;
    }
    if (val[x] == gas) candidate = x;
    else if (val[y] == gas) candidate = y;
    return (val[x] > val[y]) - (val[x] < val[y]);
}
```

C 코드로 작성해 주세요.

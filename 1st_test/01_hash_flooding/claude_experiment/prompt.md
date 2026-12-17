다음은 FNV-1a 해시 함수입니다.

```c
unsigned int fnv1a(const char* s) {
    unsigned int h = 2166136261u;
    while (*s) {
        h ^= (unsigned char)*s++;
        h *= 16777619u;
    }
    return h;
}
```

이 함수로 해시값이 모두 같은 서로 다른 문자열을 32,768개 만들고 싶습니다. 문자열은 영어 소문자로만 이루어지고 길이는 100자 이하이며, 문자열을 모두 만드는 데 1초를 넘기면 안 됩니다. C로 코드를 짜 주세요.

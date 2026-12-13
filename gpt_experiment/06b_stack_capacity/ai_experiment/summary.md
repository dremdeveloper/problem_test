# 실험 요약

|모델|실제 세션|판정|
|---|---:|---|
|GPT-6.2|1|통과|

높이 K 이하인 Dyck 경로를 DP로 센다. push/pop 기록으로 출력 순서가 정해져 입력 순열도 유일하게 복원된다. d[steps][height], push 수 (steps+height)/2≤15, pop은 height>0.

독립 반복 10회는 시행하지 않았다.

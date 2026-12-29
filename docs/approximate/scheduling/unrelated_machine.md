---
title: Unrelated-Machine Scheduling Heuristics (無関連機械スケジューリングヒューリスティック)
documentation_of: ../../../src/approximate/scheduling/unrelated_machine.hpp
---

`processing_time[job][machine]` で表す無関連（unrelated / heterogeneous）機械へジョブを割り当てる。ジョブ数を $N$、機械数を $M$ とする。

## 結果型

```cpp
template<class Time>
struct UnrelatedMachineSchedule {
    vector<size_t> machine_of_job;
    vector<vector<size_t>> jobs_on_machine;
    vector<Time> start_time, completion_time, machine_load;
    Time makespan;
};
```

各機械は `jobs_on_machine[m]` の順に、空き時間なしで処理する。メンバの参照は $O(1)$、全結果の列挙は $O(N + M)$。

## `unrelated_machine_schedule`

```cpp
enum class UnrelatedMachineRule { min_min, max_min, sufferage };
unrelated_machine_schedule(processing_time, rule);
```

未割当ての各ジョブについて現在の機械負荷を含めた最早完了時刻を計算し、`rule` に従って 1 ジョブを割り当てることを繰り返す共通 API である。完了時刻が同じなら機械番号が、優先度が同じならジョブ番号が小さいものを選ぶ。
時間計算量は $O(N^2 M)$、追加空間計算量は $O(N + M)$。3 つの列挙子以外の値の `rule` には `std::invalid_argument` を送出する。

### 完了時刻の再利用

`Time` が組み込みの算術型で $M \ge 8$ の場合、ジョブごとに最早と 2 番目の完了時刻、それぞれの機械番号を記録する。負荷が増えるのは直前に選んだ機械だけなので、他の機械での完了時刻は変わらない。

- Min-min と Max-min では、最早の機械の負荷が増えたときだけ、その機械での完了時刻を再計算する。以前の 2 番目の候補は他の全候補の下界として使える。完了時刻、機械番号の順に比較して最早であると確定できない場合は全機械を調べ直す。
- Sufferage では 2 番目の機械の負荷が増えた場合も全機械を調べ直し、差を更新する。候補が変わらないジョブは前回の差を使う。

初回を含めてジョブごとに全機械を走査した回数の総和を $R$ とすると、時間計算量は $O(N^2+RM)$ である。毎回すべての未割当てジョブを再計算する場合の上界は従来と同じである。機械が 8 台未満の場合と独自の時刻型では毎回直接走査する。組み込みの算術型では、機械数にかかわらず Min-min と Max-min で不要な完了時刻差の計算を省く。

## `min_min_schedule`

```cpp
min_min_schedule(processing_time);
```

各ジョブの最早完了時刻のうち、最小のものを持つジョブを割り当てる Min-min 法。時間計算量は $O(N^2 M)$、追加空間計算量は $O(N + M)$。

## `max_min_schedule`

```cpp
max_min_schedule(processing_time);
```

各ジョブの最早完了時刻のうち、最大のものを持つジョブを割り当てる Max-min 法。時間計算量は $O(N^2 M)$、追加空間計算量は $O(N + M)$。

## `sufferage_schedule`

```cpp
sufferage_schedule(processing_time);
```

2 番目に早い完了時刻と最早完了時刻の差が最大のジョブを割り当てる Sufferage 法。表現可能な完了時刻が 1 つだけなら差を無限大として扱う。同じ差なら最早完了時刻が小さいジョブ、さらに同じなら番号が小さいジョブを優先する。時間計算量は $O(N^2 M)$、追加空間計算量は $O(N + M)$。

## 注意点

- いずれも、一般の無関連機械の makespan に対する近似比は保証しない。
- 空のジョブ行列には、機械数 0 の空のスケジュールを返す。ジョブがある場合は機械が 1 台以上必要である。
- 長方形でない行列、負または有限でない処理時間に対しては `std::invalid_argument` を送出する。あるジョブの候補完了時刻がすべて `Time` からあふれる場合は `std::overflow_error` を送出する。

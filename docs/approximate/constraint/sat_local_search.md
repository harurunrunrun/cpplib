---
title: GSAT / WalkSAT / ProbSAT (SAT局所探索)
documentation_of: ../../../src/approximate/constraint/sat_local_search.hpp
---

`approximate::constraint` 名前空間で、CNF-SAT に対する確率的局所探索を提供する。乱数生成器を参照で明示的に受け取り、1 回の再始動あたりの反転（flip）回数の上限と再始動回数を指定する。同じ型・状態の乱数生成器を使えば結果は再現できる。

以下、変数数を $V$、節数を $C$、全リテラル数を $L$、再始動回数を $R$、1 回の再始動あたりのステップ数を $S$、選んだ節に含まれる相異なる変数の個数を $K$ とする。

## `SatSearchResult`

最良の代入 `assignment`、その充足節数 `satisfied_clauses`、反転の総数 `steps`、開始した初期化の回数 `restarts` を持つ。`found` は返した代入が全ての節を満たす場合に限り `true` になる。

## `is_valid_sat_search_result` / `validate_sat_search_result`

代入、充足節数、`found` の整合性を再計算して検査する。前者は `bool` を返し、後者は不整合なら `std::invalid_argument` を送出する。

- 時間計算量: $O(V+L)$
- 追加空間計算量: $O(1)$

## `gsat`

```cpp
auto result = gsat(formula, rng, steps_per_restart, restart_limit);
```

各ステップで全ての反転を評価し、充足節数が最大になるものを選ぶ。同数なら変数番号が最小のものを選ぶ。各節の真リテラル数から全変数の反転による充足節数の増減を 1 回の走査でまとめて求める。

- 時間計算量: $O(V+L+R(V+L+S(V+L)))$
- 追加空間計算量: $O(V+L)$

## `walksat`

```cpp
auto result = walksat(formula, rng, steps_per_restart, restart_limit,
                      probability = 0.5);
```

未充足節を一様に選ぶ。確率 `probability` で節内の相異なる変数から一様に選び、それ以外では break 数（反転で新たに偽になる節の数）が最小の変数（同数なら変数番号が最小）を選ぶ。

## `probsat`

```cpp
auto result = probsat(formula, rng, steps_per_restart, restart_limit,
                      base = 2.3);
```

未充足節の変数 $x$ を、$b^{-(\operatorname{break}(x)-\min\operatorname{break})}$ に比例する確率で選んで反転する（$b$ は `base`）。最小の break 数を持つ変数の重みを 1 に正規化することで、全ての重みが同時にアンダーフローするのを防ぐ。

## WalkSAT と ProbSAT の計算量

反転回数の上限 $RS$ が 32 以上で、通算 5 回目の反転に進むときに索引を構築する。変数ごとに出現する節と正負別の出現回数を記録し、反転時にはその変数を含む節だけ真のリテラル数を更新する。未充足節の位置を Fenwick 木で管理し、乱数で選んだ順位に対応する節を入力順に求める。1 回の反転で多数の節の充足状態が変わる場合は、木の個別更新を打ち切り、全体を線形時間で構築し直す。再始動時には出現情報を再利用し、真のリテラル数と木を作り直す。

選んだ節の長さを $M$、変数 $x$ を含む節数を $d(x)$、候補変数に対する $d(x)$ の合計を $D$、反転する変数を $y$、反転で充足状態が変わる節数を $U$ とする。

- 初期化・索引構築・各再始動はそれぞれ $O(V+C+L)$ 時間。
- 索引の構築前は 1 ステップ $O(V+KL+M\log(M+1))$ 時間。
- 索引の構築後は 1 ステップ $O(M\log(M+1)+D+\log(C+1)+\min(C,U\log(C+1)))$ 時間。WalkSAT で一様に変数を選ぶ場合は $D$ を $d(y)$ に置き換えられる。最良解を更新するときは別途 $O(V)$ 時間で代入をコピーする。
- 追加空間は索引の構築前が $O(V+C+M)$、構築後が $O(V+C+L)$。

## 注意点

- `walksat` の確率は $[0,1]$ の有限値、`probsat` の $b$ は 1 より大きい有限値でなければならず、違反時は `std::invalid_argument` を送出する。
- 空節があれば探索せずに失敗結果を返す。`restart_limit` が 0 なら全て 0 の代入を評価した結果だけを返す。
- カウンタがオーバーフローする直前には `std::overflow_error` を送出する。
- `found == false` は上限内で解が見つからなかったという意味であり、充足不能の証明ではない。

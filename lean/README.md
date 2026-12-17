# Lean 4 による証明（補助）

Python の記号計算（`scripts/symbolic_proof*.py`）と同じ方法を Lean 4 で書いたもの。証明の主役は Python の方で、こちらは別の手段での確認用。読みやすさは考えていない。

**状態:** Lean 4.19.0 で全体がコンパイルできる（2026-12-18）。`sorry` はない。
- 一般の定理（`Fam.period`、`Fam.lychrel`、記号計算の健全性）は Lean の標準の公理（propext, Classical.choice, Quot.sound）だけに依存する。
- 族ごとの定理は、`native_decide` を使うので `Lean.ofReduceBool` にも依存する（コンパイルしたコードでの計算を信頼する）。

## 中身

| ファイル | 内容 |
|---|---|
| `Lychrel/Basic.lean` | 数字の列（下位から）に対する逆順加算 `F`、反復 `iter`、回文の判定 `isPal`。同じ数字のランどうしを足す補題 |
| `Lychrel/Symbolic.lean` | テンプレート（固定の列と、長さ n + k のラン）のままの逆順加算 `symF`、回文でない判定 `npT`、等しさの判定 `eqT`。それぞれの健全性（すべての n で実際の計算と一致する）の証明 |
| `Lychrel/Family.lean` | 族 `Fam`。`check = true` から、すべての m ≥ m0 で `F^P(N(m)) = N(m+δ)` と途中に回文がないこと（`Fam.period`）、どの反復も回文でないこと（`Fam.lychrel`）を導く |
| `Lychrel/Data.lean` | 27個の族のデータ（`gen_data.py` が `families/` から書き出す） |
| `Lychrel/Main.lean` | 族ごとの定理。`check` は `native_decide` で計算する |

## 方法

- **m が大きいとき（m ≥ M0）:** m = n + M0 として、ランの長さを n + k のまま P ステップ逆順加算し、N(m+δ) のテンプレートと一致することを確かめる。健全性の定理により、これですべての n について成り立つ。
- **m が小さいとき（m0 ≤ m < M0）:** 実際の数で直接計算する。
- 2つを合わせて `Fam.period`、周期をくり返して `Fam.lychrel` を得る。

## 対象

- 9進の族 N(m)（論文の定理1）
- ダイヤル型（13進2つ、4進2つ）
- ランが2本の族（6・20・50・77・98・114・146・235・306・390・467進）

9進の周期語型（ランが長さ4の語のくり返し）は、まだ入っていない。語のランを扱う部品が要る。

## 使い方（Lean 4.19.0 が必要。Apptainer で使う方法は `lean.def` の先頭に書いた）

```sh
cd lean
lake build                       # Main.lean の native_decide を含めてすべて確かめる
python3 gen_data.py              # （リポジトリ直下で）families/ を変えたらデータを書き直す
```

`native_decide` は、Lean のカーネルではなくコンパイルしたコードで計算する。信頼の基盤にコンパイラが加わる。

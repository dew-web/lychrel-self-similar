-- gen_data.py が書き出した各族の定理（手で直さない）。
import Lychrel.Data

namespace Lychrel

theorem b9_check : b9.check = true := by native_decide
/-- 9進、ランが2本（論文の定理1）: m ≥ 2 の N(m) はすべて基数 9 のリクレル数 -/
theorem b9_lychrel : ∀ m, b9.m0 ≤ m → ∀ t, isPal (iter b9.B t (b9.N m)) = false :=
  b9.lychrel b9_check (by decide)

theorem b13d8_check : b13d8.check = true := by native_decide
/-- 13進、ダイヤル型 d=8: m ≥ 1 の N(m) はすべて基数 13 のリクレル数 -/
theorem b13d8_lychrel : ∀ m, b13d8.m0 ≤ m → ∀ t, isPal (iter b13d8.B t (b13d8.N m)) = false :=
  b13d8.lychrel b13d8_check (by decide)

theorem b13d4_check : b13d4.check = true := by native_decide
/-- 13進、ダイヤル型 d=4: m ≥ 1 の N(m) はすべて基数 13 のリクレル数 -/
theorem b13d4_lychrel : ∀ m, b13d4.m0 ≤ m → ∀ t, isPal (iter b13d4.B t (b13d4.N m)) = false :=
  b13d4.lychrel b13d4_check (by decide)

theorem b4d1_check : b4d1.check = true := by native_decide
/-- 4進、ダイヤル型 d=1: m ≥ 0 の N(m) はすべて基数 4 のリクレル数 -/
theorem b4d1_lychrel : ∀ m, b4d1.m0 ≤ m → ∀ t, isPal (iter b4d1.B t (b4d1.N m)) = false :=
  b4d1.lychrel b4d1_check (by decide)

theorem b4d2_check : b4d2.check = true := by native_decide
/-- 4進、ダイヤル型 d=2: m ≥ 0 の N(m) はすべて基数 4 のリクレル数 -/
theorem b4d2_lychrel : ∀ m, b4d2.m0 ≤ m → ∀ t, isPal (iter b4d2.B t (b4d2.N m)) = false :=
  b4d2.lychrel b4d2_check (by decide)

theorem b114p8x0_check : b114p8x0.check = true := by native_decide
/-- 114進、ランが2本、周期8（base114_period8.txt、1つ目）: m ≥ 1 の N(m) はすべて基数 114 のリクレル数 -/
theorem b114p8x0_lychrel : ∀ m, b114p8x0.m0 ≤ m → ∀ t, isPal (iter b114p8x0.B t (b114p8x0.N m)) = false :=
  b114p8x0.lychrel b114p8x0_check (by decide)

theorem b114p8x1_check : b114p8x1.check = true := by native_decide
/-- 114進、ランが2本、周期8（base114_period8.txt、2つ目）: m ≥ 1 の N(m) はすべて基数 114 のリクレル数 -/
theorem b114p8x1_lychrel : ∀ m, b114p8x1.m0 ≤ m → ∀ t, isPal (iter b114p8x1.B t (b114p8x1.N m)) = false :=
  b114p8x1.lychrel b114p8x1_check (by decide)

theorem b146p4q0_check : b146p4q0.check = true := by native_decide
/-- 146進、ランが2本、周期4（base146_period4.txt、par0=0）: m ≥ 1 の N(m) はすべて基数 146 のリクレル数 -/
theorem b146p4q0_lychrel : ∀ m, b146p4q0.m0 ≤ m → ∀ t, isPal (iter b146p4q0.B t (b146p4q0.N m)) = false :=
  b146p4q0.lychrel b146p4q0_check (by decide)

theorem b146p4q1_check : b146p4q1.check = true := by native_decide
/-- 146進、ランが2本、周期4（base146_period4.txt、par0=1）: m ≥ 1 の N(m) はすべて基数 146 のリクレル数 -/
theorem b146p4q1_lychrel : ∀ m, b146p4q1.m0 ≤ m → ∀ t, isPal (iter b146p4q1.B t (b146p4q1.N m)) = false :=
  b146p4q1.lychrel b146p4q1_check (by decide)

theorem b20p8q0_check : b20p8q0.check = true := by native_decide
/-- 20進、ランが2本、周期8（base20_period8.txt、par0=0）: m ≥ 1 の N(m) はすべて基数 20 のリクレル数 -/
theorem b20p8q0_lychrel : ∀ m, b20p8q0.m0 ≤ m → ∀ t, isPal (iter b20p8q0.B t (b20p8q0.N m)) = false :=
  b20p8q0.lychrel b20p8q0_check (by decide)

theorem b20p8q1_check : b20p8q1.check = true := by native_decide
/-- 20進、ランが2本、周期8（base20_period8.txt、par0=1）: m ≥ 1 の N(m) はすべて基数 20 のリクレル数 -/
theorem b20p8q1_lychrel : ∀ m, b20p8q1.m0 ≤ m → ∀ t, isPal (iter b20p8q1.B t (b20p8q1.N m)) = false :=
  b20p8q1.lychrel b20p8q1_check (by decide)

theorem b235p4q0_check : b235p4q0.check = true := by native_decide
/-- 235進、ランが2本、周期4（base235_period4.txt、par0=0）: m ≥ 0 の N(m) はすべて基数 235 のリクレル数 -/
theorem b235p4q0_lychrel : ∀ m, b235p4q0.m0 ≤ m → ∀ t, isPal (iter b235p4q0.B t (b235p4q0.N m)) = false :=
  b235p4q0.lychrel b235p4q0_check (by decide)

theorem b235p4q1_check : b235p4q1.check = true := by native_decide
/-- 235進、ランが2本、周期4（base235_period4.txt、par0=1）: m ≥ 1 の N(m) はすべて基数 235 のリクレル数 -/
theorem b235p4q1_lychrel : ∀ m, b235p4q1.m0 ≤ m → ∀ t, isPal (iter b235p4q1.B t (b235p4q1.N m)) = false :=
  b235p4q1.lychrel b235p4q1_check (by decide)

theorem b306p4q0_check : b306p4q0.check = true := by native_decide
/-- 306進、ランが2本、周期4（base306_period4.txt、par0=0）: m ≥ 1 の N(m) はすべて基数 306 のリクレル数 -/
theorem b306p4q0_lychrel : ∀ m, b306p4q0.m0 ≤ m → ∀ t, isPal (iter b306p4q0.B t (b306p4q0.N m)) = false :=
  b306p4q0.lychrel b306p4q0_check (by decide)

theorem b390p4q0_check : b390p4q0.check = true := by native_decide
/-- 390進、ランが2本、周期4（base390_period4.txt、par0=0）: m ≥ 1 の N(m) はすべて基数 390 のリクレル数 -/
theorem b390p4q0_lychrel : ∀ m, b390p4q0.m0 ≤ m → ∀ t, isPal (iter b390p4q0.B t (b390p4q0.N m)) = false :=
  b390p4q0.lychrel b390p4q0_check (by decide)

theorem b467p4q0_check : b467p4q0.check = true := by native_decide
/-- 467進、ランが2本、周期4（base467_period4.txt、par0=0）: m ≥ 1 の N(m) はすべて基数 467 のリクレル数 -/
theorem b467p4q0_lychrel : ∀ m, b467p4q0.m0 ≤ m → ∀ t, isPal (iter b467p4q0.B t (b467p4q0.N m)) = false :=
  b467p4q0.lychrel b467p4q0_check (by decide)

theorem b467p4q1_check : b467p4q1.check = true := by native_decide
/-- 467進、ランが2本、周期4（base467_period4.txt、par0=1）: m ≥ 0 の N(m) はすべて基数 467 のリクレル数 -/
theorem b467p4q1_lychrel : ∀ m, b467p4q1.m0 ≤ m → ∀ t, isPal (iter b467p4q1.B t (b467p4q1.N m)) = false :=
  b467p4q1.lychrel b467p4q1_check (by decide)

theorem b50p4q0_check : b50p4q0.check = true := by native_decide
/-- 50進、ランが2本、周期4（base50_period4.txt、par0=0）: m ≥ 1 の N(m) はすべて基数 50 のリクレル数 -/
theorem b50p4q0_lychrel : ∀ m, b50p4q0.m0 ≤ m → ∀ t, isPal (iter b50p4q0.B t (b50p4q0.N m)) = false :=
  b50p4q0.lychrel b50p4q0_check (by decide)

theorem b50p4q1_check : b50p4q1.check = true := by native_decide
/-- 50進、ランが2本、周期4（base50_period4.txt、par0=1）: m ≥ 1 の N(m) はすべて基数 50 のリクレル数 -/
theorem b50p4q1_lychrel : ∀ m, b50p4q1.m0 ≤ m → ∀ t, isPal (iter b50p4q1.B t (b50p4q1.N m)) = false :=
  b50p4q1.lychrel b50p4q1_check (by decide)

theorem b6p12x0_check : b6p12x0.check = true := by native_decide
/-- 6進、ランが2本、周期12（base6_period12.txt、1つ目）: m ≥ 2 の N(m) はすべて基数 6 のリクレル数 -/
theorem b6p12x0_lychrel : ∀ m, b6p12x0.m0 ≤ m → ∀ t, isPal (iter b6p12x0.B t (b6p12x0.N m)) = false :=
  b6p12x0.lychrel b6p12x0_check (by decide)

theorem b6p12x1_check : b6p12x1.check = true := by native_decide
/-- 6進、ランが2本、周期12（base6_period12.txt、2つ目）: m ≥ 2 の N(m) はすべて基数 6 のリクレル数 -/
theorem b6p12x1_lychrel : ∀ m, b6p12x1.m0 ≤ m → ∀ t, isPal (iter b6p12x1.B t (b6p12x1.N m)) = false :=
  b6p12x1.lychrel b6p12x1_check (by decide)

theorem b6p12x2_check : b6p12x2.check = true := by native_decide
/-- 6進、ランが2本、周期12（base6_period12.txt、3つ目）: m ≥ 1 の N(m) はすべて基数 6 のリクレル数 -/
theorem b6p12x2_lychrel : ∀ m, b6p12x2.m0 ≤ m → ∀ t, isPal (iter b6p12x2.B t (b6p12x2.N m)) = false :=
  b6p12x2.lychrel b6p12x2_check (by decide)

theorem b6p12x3_check : b6p12x3.check = true := by native_decide
/-- 6進、ランが2本、周期12（base6_period12.txt、4つ目）: m ≥ 1 の N(m) はすべて基数 6 のリクレル数 -/
theorem b6p12x3_lychrel : ∀ m, b6p12x3.m0 ≤ m → ∀ t, isPal (iter b6p12x3.B t (b6p12x3.N m)) = false :=
  b6p12x3.lychrel b6p12x3_check (by decide)

theorem b77p6q0_check : b77p6q0.check = true := by native_decide
/-- 77進、ランが2本、周期6（base77_period6.txt、par0=0）: m ≥ 1 の N(m) はすべて基数 77 のリクレル数 -/
theorem b77p6q0_lychrel : ∀ m, b77p6q0.m0 ≤ m → ∀ t, isPal (iter b77p6q0.B t (b77p6q0.N m)) = false :=
  b77p6q0.lychrel b77p6q0_check (by decide)

theorem b77p6q1_check : b77p6q1.check = true := by native_decide
/-- 77進、ランが2本、周期6（base77_period6.txt、par0=1）: m ≥ 1 の N(m) はすべて基数 77 のリクレル数 -/
theorem b77p6q1_lychrel : ∀ m, b77p6q1.m0 ≤ m → ∀ t, isPal (iter b77p6q1.B t (b77p6q1.N m)) = false :=
  b77p6q1.lychrel b77p6q1_check (by decide)

theorem b98p4q0_check : b98p4q0.check = true := by native_decide
/-- 98進、ランが2本、周期4（base98_period4.txt、par0=0）: m ≥ 1 の N(m) はすべて基数 98 のリクレル数 -/
theorem b98p4q0_lychrel : ∀ m, b98p4q0.m0 ≤ m → ∀ t, isPal (iter b98p4q0.B t (b98p4q0.N m)) = false :=
  b98p4q0.lychrel b98p4q0_check (by decide)

theorem b98p4q1_check : b98p4q1.check = true := by native_decide
/-- 98進、ランが2本、周期4（base98_period4.txt、par0=1）: m ≥ 1 の N(m) はすべて基数 98 のリクレル数 -/
theorem b98p4q1_lychrel : ∀ m, b98p4q1.m0 ≤ m → ∀ t, isPal (iter b98p4q1.B t (b98p4q1.N m)) = false :=
  b98p4q1.lychrel b98p4q1_check (by decide)

end Lychrel

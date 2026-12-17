/-
  族 N(m): 固定の文字列と、長さ m のランの並び（下位から）。
  check が true なら、すべての m ≥ m0 で F^P(N(m)) = N(m+δ) で途中に回文がなく、
  したがって N(m) はリクレル数（どの反復も回文でない）。
-/
import Lychrel.Symbolic

namespace Lychrel

inductive Part where
  | lit : List Nat → Part
  | run : Nat → Part
  deriving Repr

def evalP (m : Nat) : List Part → List Nat
  | [] => []
  | .lit l :: ps => l ++ evalP m ps
  | .run d :: ps => List.replicate m d ++ evalP m ps

def toT (k : Nat) : List Part → List Seg
  | [] => []
  | .lit l :: ps => .fix l :: toT k ps
  | .run d :: ps => .rep k d :: toT k ps

theorem evalT_toT (n k : Nat) : ∀ ps : List Part, evalT n (toT k ps) = evalP (n + k) ps
  | [] => rfl
  | .lit l :: ps => by simp [toT, evalP, evalT_toT n k ps]
  | .run d :: ps => by simp [toT, evalP, evalT_toT n k ps]

structure Fam where
  B : Nat
  P : Nat
  δ : Nat
  m0 : Nat
  M0 : Nat
  fuel : Nat
  parts : List Part

def Fam.N (fm : Fam) (m : Nat) : List Nat := evalP m fm.parts

def Fam.direct (fm : Fam) (m : Nat) : Bool :=
  iter fm.B fm.P (fm.N m) == fm.N (m + fm.δ) &&
  (List.range fm.P).all (fun t => !isPal (iter fm.B t (fm.N m)))

def Fam.symb (fm : Fam) : Bool :=
  match runT fm.B fm.fuel fm.P (toT fm.M0 fm.parts) with
  | none => false
  | some T => eqT fm.fuel T (toT (fm.M0 + fm.δ) fm.parts)

def Fam.check (fm : Fam) : Bool :=
  (List.range (fm.M0 - fm.m0)).all (fun i => fm.direct (fm.m0 + i)) && fm.symb

theorem Fam.period (fm : Fam) (h : fm.check = true) : ∀ m, fm.m0 ≤ m →
    iter fm.B fm.P (fm.N m) = fm.N (m + fm.δ) ∧
    ∀ t, t < fm.P → isPal (iter fm.B t (fm.N m)) = false := by
  intro m hm
  simp only [Fam.check, Bool.and_eq_true, List.all_eq_true, List.mem_range] at h
  obtain ⟨hsmall, hsym⟩ := h
  by_cases hlt : m < fm.M0
  · have hd := hsmall (m - fm.m0) (by omega)
    rw [show fm.m0 + (m - fm.m0) = m by omega] at hd
    simp only [Fam.direct, Bool.and_eq_true, beq_iff_eq, List.all_eq_true, List.mem_range,
      Bool.not_eq_true'] at hd
    exact ⟨hd.1, hd.2⟩
  · have hn : m = (m - fm.M0) + fm.M0 := by omega
    unfold Fam.symb at hsym
    split at hsym
    · simp at hsym
    · rename_i T hT
      have hr := runT_sound fm.B fm.fuel fm.P _ T hT (m - fm.M0)
      have he := eqT_sound fm.fuel T _ hsym (m - fm.M0)
      rw [evalT_toT] at hr he
      rw [← hn] at hr
      rw [show m - fm.M0 + (fm.M0 + fm.δ) = m + fm.δ by omega] at he
      refine ⟨?_, hr.2⟩
      rw [Fam.N, Fam.N, hr.1, he]

/-- 族のすべての m ≥ m0 はリクレル数: どの反復も回文でない -/
theorem Fam.lychrel (fm : Fam) (h : fm.check = true) (hP : 0 < fm.P) :
    ∀ m, fm.m0 ≤ m → ∀ t, isPal (iter fm.B t (fm.N m)) = false := by
  have hper := fm.period h
  have aux : ∀ q m, fm.m0 ≤ m → ∀ r, r < fm.P →
      isPal (iter fm.B (fm.P * q + r) (fm.N m)) = false := by
    intro q
    induction q with
    | zero => intro m hm r hr; simpa using (hper m hm).2 r hr
    | succ q ih =>
      intro m hm r hr
      have e : fm.P * (q + 1) + r = (fm.P * q + r) + fm.P := by rw [Nat.mul_succ]; omega
      rw [e, iter_add, (hper m hm).1]
      exact ih (m + fm.δ) (by omega) r hr
  intro m hm t
  have h1 := Nat.div_add_mod t fm.P
  have h2 := Nat.mod_lt t hP
  have := aux (t / fm.P) m hm (t % fm.P) h2
  rwa [h1] at this

end Lychrel

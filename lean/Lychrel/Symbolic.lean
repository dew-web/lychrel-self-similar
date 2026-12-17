/-
  記号計算: ランの長さが n + k（n は記号）のテンプレートのまま逆順加算し、
  その結果がすべての n で実際の F と一致すること（健全性）を示す。
-/
import Lychrel.Basic

namespace Lychrel

/-- テンプレートの部品。fix は固定の数字の列（下位から）、rep k d は数字 d が n + k 個 -/
inductive Seg where
  | fix : List Nat → Seg
  | rep : Nat → Nat → Seg
  deriving DecidableEq, Repr

def Seg.eval (n : Nat) : Seg → List Nat
  | .fix l => l
  | .rep k d => List.replicate (n + k) d

def evalT (n : Nat) : List Seg → List Nat
  | [] => []
  | s :: t => s.eval n ++ evalT n t

@[simp] theorem evalT_nil (n : Nat) : evalT n [] = [] := rfl
@[simp] theorem evalT_cons (n : Nat) (s : Seg) (t : List Seg) :
    evalT n (s :: t) = s.eval n ++ evalT n t := rfl
@[simp] theorem eval_fix (n : Nat) (l : List Nat) : (Seg.fix l).eval n = l := rfl
@[simp] theorem eval_rep (n k d : Nat) : (Seg.rep k d).eval n = List.replicate (n + k) d := rfl

theorem evalT_append (n : Nat) : ∀ t1 t2 : List Seg, evalT n (t1 ++ t2) = evalT n t1 ++ evalT n t2
  | [], _ => rfl
  | s :: t, t2 => by simp [evalT_append n t t2]

def Seg.rev : Seg → Seg
  | .fix l => .fix l.reverse
  | .rep k d => .rep k d

def revT : List Seg → List Seg
  | [] => []
  | s :: t => revT t ++ [s.rev]

theorem eval_rev (n : Nat) (s : Seg) : s.rev.eval n = (s.eval n).reverse := by
  cases s <;> simp [Seg.rev, rep_reverse]

theorem evalT_revT (n : Nat) : ∀ t : List Seg, evalT n (revT t) = (evalT n t).reverse
  | [] => rfl
  | s :: t => by simp [revT, evalT_append, evalT_revT n t, eval_rev]

/-! ## 2つのテンプレートの位置合わせ -/

/-- 2つのテンプレートを、すべての n で同じ長さになる部品の対の列に切り分ける -/
def align : Nat → List Seg → List Seg → Option (List (Seg × Seg))
  | 0, _, _ => none
  | _ + 1, [], [] => some []
  | f + 1, .fix [] :: t1, t2 => align f t1 t2
  | f + 1, t1, .fix [] :: t2 => align f t1 t2
  | f + 1, .fix (x :: l1) :: t1, .fix (y :: l2) :: t2 =>
      (align f (.fix l1 :: t1) (.fix l2 :: t2)).map ((.fix [x], .fix [y]) :: ·)
  | f + 1, .fix (x :: l1) :: t1, .rep (k + 1) d :: t2 =>
      (align f (.fix l1 :: t1) (.rep k d :: t2)).map ((.fix [x], .fix [d]) :: ·)
  | f + 1, .rep (k + 1) d :: t1, .fix (y :: l2) :: t2 =>
      (align f (.rep k d :: t1) (.fix l2 :: t2)).map ((.fix [d], .fix [y]) :: ·)
  | f + 1, .rep k1 a :: t1, .rep k2 b :: t2 =>
      if k1 = k2 then (align f t1 t2).map ((.rep k1 a, .rep k1 b) :: ·)
      else if k1 < k2 then
        (align f t1 (.fix (List.replicate (k2 - k1) b) :: t2)).map ((.rep k1 a, .rep k1 b) :: ·)
      else
        (align f (.fix (List.replicate (k1 - k2) a) :: t1) t2).map ((.rep k2 a, .rep k2 b) :: ·)
  | _ + 1, _, _ => none

def fsts (ps : List (Seg × Seg)) : List Seg := ps.map Prod.fst
def snds (ps : List (Seg × Seg)) : List Seg := ps.map Prod.snd

@[simp] theorem fsts_nil : fsts [] = [] := rfl
@[simp] theorem snds_nil : snds [] = [] := rfl
@[simp] theorem fsts_cons (p : Seg × Seg) (ps : List (Seg × Seg)) : fsts (p :: ps) = p.1 :: fsts ps := rfl
@[simp] theorem snds_cons (p : Seg × Seg) (ps : List (Seg × Seg)) : snds (p :: ps) = p.2 :: snds ps := rfl

theorem rep_split_lt (n k1 k2 b : Nat) (h : k1 < k2) :
    List.replicate (n + k2) b = List.replicate (n + k1) b ++ List.replicate (k2 - k1) b := by
  rw [← rep_add]; congr 1; omega

theorem align_sound (f : Nat) (t1 t2 : List Seg) : ∀ (ps : List (Seg × Seg)),
    align f t1 t2 = some ps → ∀ n,
      evalT n t1 = evalT n (fsts ps) ∧ evalT n t2 = evalT n (snds ps) := by
  induction f, t1, t2 using align.induct
  next x y => intro ps h; rw [align.eq_1] at h; simp at h
  next f => intro ps h n; rw [align.eq_2] at h; simp at h; subst h; simp
  next f t1 t2 ih => intro ps h n; rw [align.eq_3] at h; simpa using ih ps h n
  next f t1 t2 hne ih => intro ps h n; rw [align.eq_4 _ _ _ hne] at h; simpa using ih ps h n
  next f x l1 t1 y l2 t2 ih =>
    intro ps h n
    rw [align.eq_5] at h
    cases hA : align f (.fix l1 :: t1) (.fix l2 :: t2) with
    | none => rw [hA] at h; simp at h
    | some qs =>
      rw [hA] at h; simp at h; subst h
      obtain ⟨h1, h2⟩ := ih qs hA n
      simp only [evalT_cons, eval_fix] at h1 h2
      simp [h1, h2]
  next f x l1 t1 k d t2 ih =>
    intro ps h n
    rw [align.eq_6] at h
    cases hA : align f (.fix l1 :: t1) (.rep k d :: t2) with
    | none => rw [hA] at h; simp at h
    | some qs =>
      rw [hA] at h; simp at h; subst h
      obtain ⟨h1, h2⟩ := ih qs hA n
      simp only [evalT_cons, eval_fix, eval_rep] at h1 h2
      have e : List.replicate (n + (k + 1)) d = d :: List.replicate (n + k) d := rfl
      simp [e, h1, h2]
  next f k d t1 y l2 t2 ih =>
    intro ps h n
    rw [align.eq_7] at h
    cases hA : align f (.rep k d :: t1) (.fix l2 :: t2) with
    | none => rw [hA] at h; simp at h
    | some qs =>
      rw [hA] at h; simp at h; subst h
      obtain ⟨h1, h2⟩ := ih qs hA n
      simp only [evalT_cons, eval_fix, eval_rep] at h1 h2
      have e : List.replicate (n + (k + 1)) d = d :: List.replicate (n + k) d := rfl
      simp [e, h1, h2]
  next f a t1 k b t2 ih =>
    intro ps h n
    rw [align.eq_8] at h
    simp only [if_true] at h
    cases hA : align f t1 t2 with
    | none => rw [hA] at h; simp at h
    | some qs =>
      rw [hA] at h; simp at h; subst h
      obtain ⟨h1, h2⟩ := ih qs hA n
      simp [h1, h2]
  next f k1 a t1 k2 b t2 hne hlt ih =>
    intro ps h n
    rw [align.eq_8, if_neg hne, if_pos hlt] at h
    cases hA : align f t1 (.fix (List.replicate (k2 - k1) b) :: t2) with
    | none => rw [hA] at h; simp at h
    | some qs =>
      rw [hA] at h; simp at h; subst h
      obtain ⟨h1, h2⟩ := ih qs hA n
      simp only [evalT_cons, eval_fix] at h2
      refine ⟨by simp [h1], ?_⟩
      simp only [evalT_cons, eval_rep, snds_cons]
      rw [rep_split_lt n k1 k2 b hlt, List.append_assoc, h2]
  next f k1 a t1 k2 b t2 hne hnlt ih =>
    intro ps h n
    have hlt : k2 < k1 := by omega
    rw [align.eq_8, if_neg hne, if_neg hnlt] at h
    cases hA : align f (.fix (List.replicate (k1 - k2) a) :: t1) t2 with
    | none => rw [hA] at h; simp at h
    | some qs =>
      rw [hA] at h; simp at h; subst h
      obtain ⟨h1, h2⟩ := ih qs hA n
      simp only [evalT_cons, eval_fix] at h1
      refine ⟨?_, by simp [h2]⟩
      simp only [evalT_cons, eval_rep, fsts_cons]
      rw [rep_split_lt n k2 k1 a hlt, List.append_assoc, h1]
  next n x y h1 h2 h3 h4 h5 h6 h7 =>
    intro ps h
    rw [align.eq_9 _ _ _ h2 h3 h1 h4 h5 h6 h7] at h
    simp at h

/-! ## 部品の対ごとの足し算 -/

/-- 対の列を繰り上がり c から足す。対は「同じ長さの固定の列」か「同じ k のラン」でなければならない -/
def addPairs (B : Nat) : List (Seg × Seg) → Nat → Option (List Seg × Nat)
  | [], c => some ([], c)
  | (.fix l1, .fix l2) :: ps, c =>
      if l1.length = l2.length then
        (addPairs B ps (addAux B l1 l2 c).2).map
          (fun q => (.fix (addAux B l1 l2 c).1 :: q.1, q.2))
      else none
  | (.rep k1 a, .rep k2 b) :: ps, c =>
      if k1 = k2 then
        if (a + b + c) / B = c then
          (addPairs B ps c).map (fun q => (.rep k1 ((a + b + c) % B) :: q.1, q.2))
        else if 1 ≤ k1 ∧ (a + b + (a + b + c) / B) / B = (a + b + c) / B then
          (addPairs B ps ((a + b + c) / B)).map
            (fun q => (.fix [(a + b + c) % B] ::
                       .rep (k1 - 1) ((a + b + (a + b + c) / B) % B) :: q.1, q.2))
        else none
      else none
  | _ :: _, _ => none

theorem addPairs_sound (B : Nat) : ∀ (ps : List (Seg × Seg)) (c : Nat) (out : List Seg) (c' : Nat),
    addPairs B ps c = some (out, c') → ∀ n,
      addAux B (evalT n (fsts ps)) (evalT n (snds ps)) c = (evalT n out, c')
  | [], c, out, c', h, n => by
      simp [addPairs] at h; obtain ⟨h1, h2⟩ := h; subst h1; subst h2; simp
  | (.fix l1, .fix l2) :: ps, c, out, c', h, n => by
      simp only [addPairs] at h
      split at h
      · rename_i hl
        cases hA : addPairs B ps (addAux B l1 l2 c).2 with
        | none => simp [hA] at h
        | some q =>
          obtain ⟨o, c2⟩ := q
          simp [hA] at h; obtain ⟨h1, h2⟩ := h; subst h1; subst h2
          have := addPairs_sound B ps _ o c2 hA n
          simp only [fsts_cons, snds_cons, evalT_cons, eval_fix]
          rw [addAux_append B l1 l2 (evalT n (fsts ps)) (evalT n (snds ps)) c hl, this]
      · simp at h
  | (.rep k1 a, .rep k2 b) :: ps, c, out, c', h, n => by
      simp only [addPairs] at h
      split at h
      · rename_i hk; subst hk
        split at h
        · rename_i hc
          cases hA : addPairs B ps c with
          | none => simp [hA] at h
          | some q =>
            obtain ⟨o, c2⟩ := q
            simp [hA] at h; obtain ⟨h1, h2⟩ := h; subst h1; subst h2
            have := addPairs_sound B ps c o c2 hA n
            simp only [fsts_cons, snds_cons, evalT_cons, eval_rep]
            rw [addAux_append B (List.replicate (n + k1) a) (List.replicate (n + k1) b)
              (evalT n (fsts ps)) (evalT n (snds ps)) c (by simp), addAux_rep B a b c hc, this]
        · split at h
          · rename_i hc hk
            obtain ⟨hk1, hfix⟩ := hk
            cases hA : addPairs B ps ((a + b + c) / B) with
            | none => simp [hA] at h
            | some q =>
              obtain ⟨o, c2⟩ := q
              simp [hA] at h; obtain ⟨h1, h2⟩ := h; subst h1; subst h2
              have := addPairs_sound B ps _ o c2 hA n
              have e : n + k1 = (n + (k1 - 1)) + 1 := by omega
              simp only [fsts_cons, snds_cons, evalT_cons, eval_rep, eval_fix]
              rw [e, List.replicate_succ, List.replicate_succ, List.cons_append, List.cons_append,
                addAux_cons]
              rw [addAux_append B (List.replicate (n + (k1 - 1)) a) (List.replicate (n + (k1 - 1)) b)
                (evalT n (fsts ps)) (evalT n (snds ps)) _ (by simp), addAux_rep B a b _ hfix, this]
              simp
          · simp at h
      · simp at h
  | (.fix _, .rep _ _) :: _, _, _, _, h, _ => by simp [addPairs] at h
  | (.rep _ _, .fix _) :: _, _, _, _, h, _ => by simp [addPairs] at h

/-! ## テンプレートのままの逆順加算 -/

def symF (B f : Nat) (T : List Seg) : Option (List Seg) :=
  match align f T (revT T) with
  | none => none
  | some ps =>
    match addPairs B ps 0 with
    | none => none
    | some (out, c) => if c = 0 then some out else some (out ++ [.fix [c]])

theorem symF_sound (B f : Nat) (T T' : List Seg) (h : symF B f T = some T') (n : Nat) :
    F B (evalT n T) = evalT n T' := by
  unfold symF at h
  split at h
  · simp at h
  · rename_i ps hA
    split at h
    · simp at h
    · rename_i out c hP
      have hal := align_sound f T (revT T) ps hA n
      have hadd := addPairs_sound B ps 0 out c hP n
      rw [evalT_revT] at hal
      have key : addAux B (evalT n T) (evalT n T).reverse 0 = (evalT n out, c) := by
        rw [hal.2, hal.1]; exact hadd
      unfold F
      rw [key]
      split at h
      · rename_i hc; simp at h; subst h; simp [hc]
      · rename_i hc; simp at h; subst h; simp [hc, evalT_append]

/-! ## 等しさと、回文でないことの判定 -/

def pairEq : Seg × Seg → Bool
  | (.fix l1, .fix l2) => l1 == l2
  | (.rep k1 a, .rep k2 b) => k1 == k2 && a == b
  | _ => false

def eqT (f : Nat) (T1 T2 : List Seg) : Bool :=
  match align f T1 T2 with
  | none => false
  | some ps => ps.all pairEq

theorem pairs_eq (n : Nat) : ∀ ps : List (Seg × Seg), ps.all pairEq = true →
    evalT n (fsts ps) = evalT n (snds ps)
  | [], _ => rfl
  | (.fix l1, .fix l2) :: ps, h => by
      simp [pairEq] at h; simp [h.1, pairs_eq n ps (by simpa using h.2)]
  | (.rep k1 a, .rep k2 b) :: ps, h => by
      simp [pairEq] at h; obtain ⟨⟨h1, h2⟩, h3⟩ := h; subst h1; subst h2
      simp [pairs_eq n ps (by simpa using h3)]
  | (.fix _, .rep _ _) :: _, h => by simp [pairEq] at h
  | (.rep _ _, .fix _) :: _, h => by simp [pairEq] at h

theorem eqT_sound (f : Nat) (T1 T2 : List Seg) (h : eqT f T1 T2 = true) (n : Nat) :
    evalT n T1 = evalT n T2 := by
  unfold eqT at h
  split at h
  · simp at h
  · rename_i ps hA
    have := align_sound f T1 T2 ps hA n
    rw [this.1, this.2]; exact pairs_eq n ps h

def pairLen : Seg × Seg → Bool
  | (.fix l1, .fix l2) => l1.length == l2.length
  | (.rep k1 _, .rep k2 _) => k1 == k2
  | _ => false

def pairDiff : Seg × Seg → Bool
  | (.fix l1, .fix l2) => l1 != l2
  | (.rep k1 a, .rep _ b) => decide (1 ≤ k1) && a != b
  | _ => false

theorem pair_len_eq (n : Nat) (p : Seg × Seg) (h : pairLen p = true) :
    (p.1.eval n).length = (p.2.eval n).length := by
  rcases p with ⟨s1, s2⟩
  cases s1 <;> cases s2 <;> simp [pairLen] at h ⊢
  · exact h
  · subst h; rfl

theorem pair_diff_ne (n : Nat) (p : Seg × Seg) (hl : pairLen p = true) (h : pairDiff p = true) :
    p.1.eval n ≠ p.2.eval n := by
  rcases p with ⟨s1, s2⟩
  cases s1 <;> cases s2 <;> simp [pairLen, pairDiff] at hl h ⊢
  · exact h
  · obtain ⟨hk, hab⟩ := h
    exact fun _ => ⟨fun _ => by omega, hab⟩

theorem pairs_ne (n : Nat) : ∀ ps : List (Seg × Seg), ps.all pairLen = true → ps.any pairDiff = true →
    evalT n (fsts ps) ≠ evalT n (snds ps)
  | [], _, h => by simp at h
  | p :: ps, hl, hd => by
      simp only [List.all_cons, Bool.and_eq_true] at hl
      simp only [List.any_cons, Bool.or_eq_true] at hd
      simp only [fsts_cons, snds_cons, evalT_cons]
      intro he
      have hlen := pair_len_eq n p hl.1
      have := List.append_inj he hlen
      rcases hd with hd | hd
      · exact pair_diff_ne n p hl.1 hd this.1
      · exact pairs_ne n ps hl.2 hd this.2

def npT (f : Nat) (T : List Seg) : Bool :=
  match align f T (revT T) with
  | none => false
  | some ps => ps.all pairLen && ps.any pairDiff

theorem npT_sound (f : Nat) (T : List Seg) (h : npT f T = true) (n : Nat) :
    isPal (evalT n T) = false := by
  unfold npT at h
  split at h
  · simp at h
  · rename_i ps hA
    simp only [Bool.and_eq_true] at h
    have := align_sound f T (revT T) ps hA n
    rw [evalT_revT] at this
    apply isPal_false_of_ne
    rw [this.2, this.1]
    exact pairs_ne n ps h.1 h.2

/-! ## P ステップを記号のまま進める -/

def runT (B f : Nat) : Nat → List Seg → Option (List Seg)
  | 0, T => some T
  | P + 1, T =>
      if npT f T then
        match symF B f T with
        | none => none
        | some T' => runT B f P T'
      else none

theorem runT_sound (B f : Nat) : ∀ (P : Nat) (T T' : List Seg), runT B f P T = some T' → ∀ n,
    iter B P (evalT n T) = evalT n T' ∧ ∀ t, t < P → isPal (iter B t (evalT n T)) = false
  | 0, T, T', h, n => by
      simp [runT] at h; subst h; simp [iter]
  | P + 1, T, T', h, n => by
      simp only [runT] at h
      split at h
      · rename_i hnp
        split at h
        · simp at h
        · rename_i T1 hF
          have hstep := symF_sound B f T T1 hF n
          have ih := runT_sound B f P T1 T' h n
          refine ⟨?_, ?_⟩
          · simp only [iter]; rw [hstep]; exact ih.1
          · intro t ht
            cases t with
            | zero => simp [iter]; exact npT_sound f T hnp n
            | succ t =>
              simp only [iter]; rw [hstep]; exact ih.2 t (by omega)
      · simp at h

end Lychrel

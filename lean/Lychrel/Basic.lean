/-
  基礎: 数字の列（最下位から）に対する逆順加算 F と、その反復、回文の判定。
  数 x を基数 B の数字の列 d（d[0] が最下位）で表す。F は d と d.reverse を
  筆算で足す（繰り上がりは下位から上位へ）。最後に繰り上がりが残れば最上位に足す。
-/
namespace Lychrel

/-- 同じ長さの2つの数字の列を、繰り上がり c から始めて足す。（結果の数字, 最後の繰り上がり） -/
def addAux (B : Nat) : List Nat → List Nat → Nat → List Nat × Nat
  | a :: as, b :: bs, c =>
      ((a + b + c) % B :: (addAux B as bs ((a + b + c) / B)).1,
       (addAux B as bs ((a + b + c) / B)).2)
  | _, _, c => ([], c)

@[simp] theorem addAux_cons (B a b c : Nat) (as bs : List Nat) :
    addAux B (a :: as) (b :: bs) c =
      ((a + b + c) % B :: (addAux B as bs ((a + b + c) / B)).1,
       (addAux B as bs ((a + b + c) / B)).2) := rfl

@[simp] theorem addAux_nil (B c : Nat) (bs : List Nat) : addAux B [] bs c = ([], c) := by
  cases bs <;> rfl

theorem addAux_append (B : Nat) :
    ∀ (as bs as' bs' : List Nat) (c : Nat), as.length = bs.length →
      addAux B (as ++ as') (bs ++ bs') c =
        ((addAux B as bs c).1 ++ (addAux B as' bs' (addAux B as bs c).2).1,
         (addAux B as' bs' (addAux B as bs c).2).2)
  | [], [], as', bs', c, _ => by simp
  | a :: as, b :: bs, as', bs', c, h => by
      have h' : as.length = bs.length := by simpa using h
      simp [addAux_append B as bs as' bs' _ h']
  | [], _ :: _, _, _, _, h => by simp at h
  | _ :: _, [], _, _, _, h => by simp at h

theorem rep_add (d : Nat) : ∀ a b : Nat,
    List.replicate (a + b) d = List.replicate a d ++ List.replicate b d
  | 0, b => by simp
  | a + 1, b => by
      have e : a + 1 + b = (a + b) + 1 := by omega
      rw [e, List.replicate_succ, List.replicate_succ, rep_add d a b, List.cons_append]

theorem rep_snoc (d : Nat) : ∀ k : Nat, List.replicate k d ++ [d] = d :: List.replicate k d
  | 0 => rfl
  | k + 1 => by simp [List.replicate_succ, rep_snoc d k]

theorem rep_reverse (d : Nat) : ∀ k : Nat, (List.replicate k d).reverse = List.replicate k d
  | 0 => rfl
  | k + 1 => by simp [List.replicate_succ, rep_reverse d k, rep_snoc]

theorem rep_length (d k : Nat) : (List.replicate k d).length = k := by simp

/-- 列和 a + b のランに、繰り上がりの不動点 c で入ると、同じ数字のランが出て c が出る -/
theorem addAux_rep (B a b c : Nat) (h : (a + b + c) / B = c) : ∀ j : Nat,
    addAux B (List.replicate j a) (List.replicate j b) c = (List.replicate j ((a + b + c) % B), c)
  | 0 => by simp
  | j + 1 => by simp [List.replicate_succ, h, addAux_rep B a b c h j]

/-- 逆順加算 -/
def F (B : Nat) (d : List Nat) : List Nat :=
  if (addAux B d d.reverse 0).2 = 0 then (addAux B d d.reverse 0).1
  else (addAux B d d.reverse 0).1 ++ [(addAux B d d.reverse 0).2]

/-- F の t 回の反復 -/
def iter (B : Nat) : Nat → List Nat → List Nat
  | 0, d => d
  | t + 1, d => iter B t (F B d)

theorem iter_add (B : Nat) : ∀ (a b : Nat) (d : List Nat), iter B (a + b) d = iter B a (iter B b d)
  | _, 0, _ => rfl
  | a, b + 1, d => by
      show iter B ((a + b) + 1) d = iter B a (iter B (b + 1) d)
      simp only [iter]
      exact iter_add B a b (F B d)

/-- 回文か（数字の列として） -/
def isPal (d : List Nat) : Bool := d == d.reverse

theorem isPal_false_of_ne {d : List Nat} (h : d ≠ d.reverse) : isPal d = false := by
  simp [isPal, h]

end Lychrel

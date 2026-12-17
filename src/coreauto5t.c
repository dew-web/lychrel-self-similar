// coreauto5t.c — coreauto4t.c に「2層同時の深さ優先探索」を加えた版。
//   子の層を位相 t = 0, 1, … と組むとき、孫の層が受け取る値（lam, mu, ph）は子の位相 t の値だけで決まる。
//   そこで、孫の層としてありうる数字の対の集合 G（ビット集合）と、子で中心を閉じる場合の最初の層（j = 0）の
//   ありうる状態の集合 Gc を、子と同じ位相で並べて更新する。G と Gc がどちらも空になったら、その子の枝を打ち切る。
//   位相 P で、G に δ 層前の値と合う対があれば「子がある」。Gc に合うものがあれば「閉じられるかもしれない」。
//   どちらもなければ捨てる。4t では行き止まりの子を P 位相分作り終えてから先読みしていたが、ここでは途中で刈る。
//   完全性: 捨てるのは「通常の子も、閉じ込みの最初の層も作れない」状態だけ。
// 以下は coreauto4t.c の説明:
// coreauto4t.c — 中心の自動機械の高速版（coreauto2w / coreauto2t / coreauto3t の後継）。
//
// 問題: 端（outer）と、端のあとに続く周期的な列（tail。Seal–Brown 型なら 0/ω の列、周期語型なら長さ L の語）が
// 分かっているとき、中心の文字列（core）をうまく選んで、数全体が P ステップで「列が δ 対伸びた同じ形」に戻るようにできるか。
// 外側（列の側）から中心へ1層（鏡の位置の数字の対1つ）ずつ組む有限オートマトンで、到達状態を調べ尽くして判定する。
//
// 状態（層と層の境目）: 各位相 t の lam[t]（下側の繰り上がり。外から内へ流れる）、mu[t]（内側の層の上側の数字が
// 外へ出すべき繰り上がり）、ph[t]（桁あふれ位相で内側の層へ渡す数字）、lag（δ 層外側の位相0の「和」。下の 1.）。
//
// 高速化（coreauto2w に対して）:
//  1. 状態に数字の対ではなく列和を持つ。x + rev(x) は鏡の位置の2つの数字の和 s = a + b だけで決まり、数字の組は効かない。
//     だから層ごとに選ぶのは和（2B−1 通り）だけでよく、「位相 P の対 = δ 層外側の位相0の対」も和の一致だけ調べればよい
//     （数字の組は、見つかったあとで1周期計算すると一意に決まる）。例外は列と照合する最初の δ 層で、列の数字は端の解で
//     決まっているので数字の組まで一致させる。これらの層の lag は、出発位置と「組んだ層の数 nk」から決まるので覚えない。
//     効果: 1層あたりの分岐 B² → 2B−1、lag の値の数 B^{2δ} → (2B−1)^δ。和が同じ組の重複状態が消える（19進で約 6,000 分の1）。
//  2. 1層の先読み: 新しい状態は、次の層を1つでも作れるか、その場で中心を閉じられるときだけ表に入れる。
//     生成される状態の 96〜99.5% は行き止まりなので、表のメモリが数十〜百分の1になる（19進の層9で 88 分の1）。
//     捨てるのは「どこにも進めず、閉じることもできない」状態だけなので、探索の完全性（「中心なし」の判定）は保たれる。
//     同じ行き止まりを何度も調べないよう、スレッドごとに行き止まりの記憶（キー全体で照合する直接写像の表）を持つ。
//  3. 層ごとの幅優先探索を OpenMP で並列化する。各層の状態の展開（先読みと中心で閉じる判定を含む）は互いに独立。
//     新しい状態はスレッドごとの一時置き場にため、層の終わりに1か所で表へ入れて重複を除く。
//  4. 出発位置の対称性: 時間を j·P0 ずらすと（偶奇が同じなら）中心が列の OO[j·P0] 先から始まる同じ族になるので、
//     出発位置 s0 は同値な組の代表だけを試す。
//  5. キーは必要なビット数だけ詰める（既定 128 ビット = -DKW=2。足りなければ -DKW=4）。
//
// 計算量（1回の探索）: 状態数 |S| ≤ 2^{2P}·B^{n_ov}·(2B−1)^δ·(δ+1)、1状態の展開は O((2B−1)·2^{f}·P)
// （f は位相ごとの「内側からの繰り上がり」の仮定のうち、外へ出る繰り上がりに表れず刈れないものの数）。
// 先読みで1状態あたりの仕事は約2倍になるが、表に残る状態が数十分の1になる。
//
// usage:
//   coreauto4t cycfile m [s0]               周期語の列（outauto2cyc -cyc -w が書く cyc_*.txt）。ov を m 回くり返して周期にする
//   coreauto4t -run B ovbits cinbits outerfile   Seal–Brown 型（0/ω の列）。coreauto2w と同じ問題
// 環境変数: CORE_CAP_LOG（状態数の上限 2^n、既定 24、最大 31）、ALIVE=0（先読みを止める）、OMP_NUM_THREADS
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#ifdef _OPENMP
#include <omp.h>
#endif

#ifndef DB
#define DB 6          /* 数字1つのビット数。和の印 SUMF のために B <= (2^DB − 2)/2 */
#endif
#ifndef KW
#define KW 2          /* キーの 64 ビット語の数 */
#endif
#define DM ((1 << DB) - 1)
#define SENT DM
#define SUMF (DM - 1)
#define MAXP 64

static int B, P, OV[MAXP], PAR[MAXP + 1], OO[MAXP + 1], DELTA, PAR0, SBITS, ALIVE = 1, MAXDEPTH = 1 << 30, LOOK = 1;
static int P0, K, L, CUR_S0;
static int TA[MAXP][4096], TB[MAXP][4096], SCB[4096][MAXP], SCA[4096][MAXP], SPD[4096][MAXP];

typedef struct { int lam[MAXP], mu[MAXP], ph[MAXP]; int lag[32][2]; int nk; } st_t;
typedef struct { uint64_t w[KW]; } kkey;
static inline void setb(kkey *k, int *sh, uint64_t v, int nb) { for (int i = 0; i < nb; i++, (*sh)++) if ((v >> i) & 1) k->w[*sh >> 6] |= 1ull << (*sh & 63); }
static inline uint64_t getb(const kkey *k, int *sh, int nb) { uint64_t v = 0; for (int i = 0; i < nb; i++, (*sh)++) v |= ((k->w[*sh >> 6] >> (*sh & 63)) & 1ull) << i; return v; }
static inline int keq(const kkey *a, const kkey *b) { for (int i = 0; i < KW; i++) if (a->w[i] != b->w[i]) return 0; return 1; }
static inline uint64_t khash(const kkey *k) { uint64_t x = 0; for (int i = 0; i < KW; i++) x = (x ^ k->w[i]) * 0x9E3779B97F4A7C15ull + 0x632BE59BD9B4E019ull; return x ^ (x >> 31); }

static inline int lag_match(const int *e, int lo, int hi) {
    if (e[1] == SUMF) return lo + hi == e[0];
    if (e[1] == SENT) return 0;
    return lo == e[0] && hi == e[1];
}
static kkey pack(const st_t *s) {
    kkey k; memset(&k, 0, sizeof k); int sh = 0;
    for (int t = 0; t < P; t++) setb(&k, &sh, s->lam[t] & 1, 1);
    for (int t = 0; t < P; t++) setb(&k, &sh, s->mu[t] & 1, 1);
    for (int t = 0; t < P; t++) if (OV[t]) setb(&k, &sh, s->ph[t] & DM, DB);
    setb(&k, &sh, s->nk, 5);
    for (int i = DELTA - s->nk; i < DELTA; i++) setb(&k, &sh, s->lag[i][0], SBITS);
    return k;
}
static void unpack(const kkey *k, st_t *s) {
    memset(s, 0, sizeof *s); int sh = 0;
    for (int t = 0; t < P; t++) s->lam[t] = (int)getb(k, &sh, 1);
    for (int t = 0; t < P; t++) s->mu[t] = (int)getb(k, &sh, 1);
    for (int t = 0; t < P; t++) if (OV[t]) s->ph[t] = (int)getb(k, &sh, DB);
    s->nk = (int)getb(k, &sh, 5);
    for (int i = 0; i < DELTA - s->nk; i++) { int idx = ((CUR_S0 - DELTA + s->nk + i) % L + L) % L; s->lag[i][0] = TB[0][K + idx]; s->lag[i][1] = TA[0][K + idx]; }
    for (int i = DELTA - s->nk; i < DELTA; i++) { s->lag[i][0] = (int)getb(k, &sh, SBITS); s->lag[i][1] = SUMF; }
}

// ---- 状態の表（開番地法）。並列部分では読むだけ、追加は層の終わりに1スレッドで行う ----
typedef struct { kkey key; int32_t parent; uint8_t s0; } entry;
static entry *E; static int64_t NE, ECAP; static int32_t *H; static uint64_t HCAP; static int cap_hit;
static int64_t find_only(const kkey *key) {
    uint64_t h = khash(key) & (HCAP - 1);
    while (H[h] >= 0) { if (keq(&E[H[h]].key, key)) return H[h]; h = (h + 1) & (HCAP - 1); }
    return -1;
}
static int64_t insert(const kkey *key, int32_t parent, int s0) {
    uint64_t h = khash(key) & (HCAP - 1);
    while (H[h] >= 0) { if (keq(&E[H[h]].key, key)) return -2; h = (h + 1) & (HCAP - 1); }
    if (NE >= ECAP) { cap_hit = 1; return -1; }
    H[h] = (int32_t)NE; E[NE].key = *key; E[NE].parent = parent; E[NE].s0 = (uint8_t)s0;
    return NE++;
}

// ---- スレッドごとの作業領域 ----
#define DCBITS 18
#define GW 256         /* 対の集合のビット集合の語数（B² ≤ 64·GW、基数128まで） */
static int NWB;        // 実際に使う語数
typedef struct ctx_s {
    st_t S, N, PS, PN, CS[40];
    int probe_ok, close_found, cl_mid0, cl_pair0[2], ch_s0; int64_t curidx;
    kkey *ok; int32_t *op; uint8_t *os; int64_t on, ocap;      // 新しい状態の一時置き場
    kkey *dc; uint8_t *dcv;                                      // 行き止まりの記憶（直接写像）
    long dropped, dchit, nodes, leaves, pruned_at[MAXP + 1];   // 統計: 深さ優先探索の節の数、位相 P に届いた枝、位相ごとの刈り込み
    uint64_t G[MAXP + 1][GW], GcP[MAXP + 1][GW], GcM[MAXP + 1][2];   // 孫の対の集合、閉じ込み最初の層の対・中央1桁の集合
    int probe_mode, probe_found; struct ctx_s *sub; long dropped2;  // LOOK=2 用: 子の層を、生きている子が見つかるまで組んでみる作業領域
} ctx_t;
static void out_push(ctx_t *c, const kkey *k, int32_t parent, int s0) {
    if (c->on == c->ocap) { c->ocap = c->ocap ? 2 * c->ocap : 1 << 12; c->ok = realloc(c->ok, sizeof(kkey) * c->ocap); c->op = realloc(c->op, 4 * c->ocap); c->os = realloc(c->os, c->ocap); }
    c->ok[c->on] = *k; c->op[c->on] = parent; c->os[c->on] = (uint8_t)s0; c->on++;
}

// 先読み: 状態 X から次の層を1つでも作れるか
static void probe_dfs(ctx_t *c, int t, int lo, int hi) {
    if (c->probe_ok) return;
    if (t == P) { if (lag_match(c->PS.lag[0], lo, hi)) c->probe_ok = 1; return; }
    int s = lo + hi, v = s + c->PS.lam[t], lo2 = v % B;
    for (int g = 0; g <= 1 && !c->probe_ok; g++) {
        if (((s + g) >= B) != c->PS.mu[t]) continue;
        probe_dfs(c, t + 1, lo2, OV[t] ? c->PS.ph[t] : (s + g) % B);
    }
}
static int has_child(ctx_t *c, const st_t *X) {
    c->PS = *X; c->probe_ok = 0;
    for (int sm = 0; sm <= 2 * B - 2 && !c->probe_ok; sm++) { int lo = sm < B ? sm : B - 1; probe_dfs(c, 0, lo, sm - lo); }
    return c->probe_ok;
}

// ---- 閉じ込み（中心に到達する δ+1 層）。coreauto2w と同じ論理で、位相0の対は和で扱う ----
static void close_layer(ctx_t *c, int j, st_t *Sx);
static void close_dfs(ctx_t *c, int j, int t, st_t *Sx, st_t *Nx, int in_lo, int in_hi, int in_mid, int p0lo, int p0hi) {
    if (c->close_found) return;
    if (t == P) {
        if (OO[P] > j) { if (!lag_match(Sx->lag[0], in_lo, in_hi)) return; }
        else if (OO[P] == j) {
            if (PAR[0] == 0) { if (Sx->lag[0][1] != SENT || in_mid != Sx->lag[0][0]) return; }
            else { if (!lag_match(Sx->lag[0], in_lo, in_hi)) return; }
            c->close_found = 1; return;
        }
        for (int i = 0; i + 1 < DELTA; i++) { Nx->lag[i][0] = Sx->lag[i + 1][0]; Nx->lag[i][1] = Sx->lag[i + 1][1]; }
        Nx->lag[DELTA - 1][0] = p0lo; Nx->lag[DELTA - 1][1] = p0hi;
        c->CS[j + 1] = *Nx;
        close_layer(c, j + 1, &c->CS[j + 1]);
        return;
    }
    if (OO[t] < j) { close_dfs(c, j, t + 1, Sx, Nx, -1, -1, Sx->ph[t], p0lo, p0hi); return; }
    if (OO[t] == j) {
        if (PAR[t] == 0) {
            int v = 2 * in_mid + Sx->lam[t];
            if ((v >= B) != Sx->mu[t]) return;
            if (!OV[t]) close_dfs(c, j, t + 1, Sx, Nx, -1, -1, v % B, p0lo, p0hi);
            else close_dfs(c, j, t + 1, Sx, Nx, v % B, Sx->ph[t], -1, p0lo, p0hi);
        } else {
            int s = in_lo + in_hi, v = s + Sx->lam[t], cc = v >= B, w = s + cc;
            if ((w >= B) != Sx->mu[t]) return;
            Nx->ph[t] = w % B;
            if (!OV[t]) close_dfs(c, j, t + 1, Sx, Nx, v % B, w % B, -1, p0lo, p0hi);
            else close_dfs(c, j, t + 1, Sx, Nx, v % B, Sx->ph[t], -1, p0lo, p0hi);
        }
        return;
    }
    int s = in_lo + in_hi, v = s + Sx->lam[t], lowo = v % B; Nx->lam[t] = v >= B;
    for (int g = 0; g <= 1; g++) {
        if (((s + g) >= B) != Sx->mu[t]) continue;
        int higho = (s + g) % B, oldph = Sx->ph[t]; Nx->mu[t] = g;
        if (OV[t]) Nx->ph[t] = higho;
        close_dfs(c, j, t + 1, Sx, Nx, lowo, OV[t] ? oldph : higho, -1, p0lo, p0hi);
        if (c->close_found) return;
    }
}
static void close_layer(ctx_t *c, int j, st_t *Sx) {
    if (c->close_found || j > DELTA) return;
    st_t Nx;
    if (j == 0) {
        if (PAR[0] == 0) for (int m = 0; m < B && !c->close_found; m++) { c->cl_mid0 = m; memset(&Nx, 0, sizeof Nx); close_dfs(c, 0, 0, Sx, &Nx, -1, -1, m, m, SENT); }
        else for (int sm = 0; sm <= 2 * B - 2 && !c->close_found; sm++) { int lo = sm < B ? sm : B - 1; c->cl_pair0[0] = lo; c->cl_pair0[1] = sm - lo; memset(&Nx, 0, sizeof Nx); close_dfs(c, 0, 0, Sx, &Nx, lo, sm - lo, -1, sm, SUMF); }
    } else { memset(&Nx, 0, sizeof Nx); close_dfs(c, j, 0, Sx, &Nx, -1, -1, -1, 0, 0); }
}
static int closes(ctx_t *c, const st_t *X) { c->close_found = 0; c->CS[0] = *X; close_layer(c, 0, &c->CS[0]); int r = c->close_found; c->close_found = 0; return r; }

// ---- 通常の層（2層同時の深さ優先探索）----
static inline void bset(uint64_t *b, int i) { b[i >> 6] |= 1ull << (i & 63); }
// 通常の層の1位相: 集合 in の各対 (lo, hi) について、外側の層の (lam, mu, ph) で次の位相の対を out に入れる
static inline void step_normal(const uint64_t *in, uint64_t *out, int lam, int mu, int ov, int ph) {
    for (int w = 0; w < NWB; w++) { uint64_t x = in[w]; while (x) { int i = (w << 6) + __builtin_ctzll(x); x &= x - 1;
        int lo = i / B, hi = i % B, sm = lo + hi, lo2 = (sm + lam) % B;
        for (int g = 0; g <= 1; g++) { if (((sm + g) >= B) != mu) continue; bset(out, lo2 * B + (ov ? ph : (sm + g) % B)); if (ov) break; }
    } }
}
static inline int any_match(const uint64_t *b, const int *e) {
    for (int w = 0; w < NWB; w++) { uint64_t x = b[w]; while (x) { int i = (w << 6) + __builtin_ctzll(x); x &= x - 1; if (lag_match(e, i / B, i % B)) return 1; } }
    return 0;
}
static inline int empty(const uint64_t *b) { for (int w = 0; w < NWB; w++) if (b[w]) return 0; return 1; }
static void init_sets(ctx_t *c);
static void norm_dfs(ctx_t *c, int t, int lo, int hi) {
    st_t *S = &c->S, *N = &c->N;
    if (c->probe_mode && c->probe_found) return;
    c->nodes++;
    if (t == P) {
        c->leaves++;
        if (!lag_match(S->lag[0], lo, hi)) return;
        for (int i = 0; i + 1 < DELTA; i++) { N->lag[i][0] = S->lag[i + 1][0]; N->lag[i][1] = S->lag[i + 1][1]; }
        N->lag[DELTA - 1][0] = c->ch_s0; N->lag[DELTA - 1][1] = SUMF;
        N->nk = S->nk < DELTA ? S->nk + 1 : DELTA;
        if (ALIVE) {
            int child = any_match(c->G[P], N->lag[0]);
            int clos = 0;
            if (!child) {
                if (OO[P] > 0) clos = any_match(c->GcP[P], N->lag[0]);
                else if (PAR[0] == 1) clos = any_match(c->GcP[P], N->lag[0]);
            }
            if (!child && !clos) { c->dropped++; return; }
            if (c->probe_mode) { c->probe_found = 1; return; }               // LOOK=2 の下調べ: 生きている子が見つかった
            if (LOOK >= 2 && child) {
                // 2段目の先読み: N の子のうち、さらに子を持つ（か閉じられそうな）ものが1つでもあるか
                if (!clos) clos = (OO[P] > 0 || PAR[0] == 1) ? any_match(c->GcP[P], N->lag[0]) : 0;
                ctx_t *d = c->sub; d->S = *N; d->probe_mode = 1; d->probe_found = 0; init_sets(d);
                for (int sm = 0; sm <= 2 * B - 2 && !d->probe_found; sm++) { int l0 = sm < B ? sm : B - 1; memset(&d->N, 0, sizeof d->N); d->ch_s0 = sm; norm_dfs(d, 0, l0, sm - l0); }
                if (!d->probe_found && !clos) { c->dropped2++; return; }
            }
        }
        kkey key = pack(N);
        if (find_only(&key) >= 0) return;
        out_push(c, &key, (int32_t)c->curidx, c->ch_s0);
        return;
    }
    int s = lo + hi, v = s + S->lam[t], lo2 = v % B; N->lam[t] = v >= B;
    for (int g = 0; g <= 1; g++) {
        if (((s + g) >= B) != S->mu[t]) continue;
        int h = (s + g) % B; N->mu[t] = g;
        if (OV[t]) N->ph[t] = h;
        if (ALIVE) {
            int lam = N->lam[t], mu = g, ov = OV[t], ph = h;
            uint64_t *G1 = c->G[t + 1], *P1 = c->GcP[t + 1]; memset(G1, 0, 8 * NWB); memset(P1, 0, 8 * NWB); uint64_t M1[2] = {0, 0};
            step_normal(c->G[t], G1, lam, mu, ov, ph);
            if (OO[t] > 0) step_normal(c->GcP[t], P1, lam, mu, ov, ph);
            else if (PAR[t] == 0) {
                for (int m = 0; m < B; m++) if (c->GcM[t][m >> 6] >> (m & 63) & 1) {
                    int vv = 2 * m + lam; if ((vv >= B) != mu) continue;
                    if (!ov) bset(M1, vv % B); else bset(P1, (vv % B) * B + ph);
                }
            } else {
                uint64_t *in = c->GcP[t];
                for (int w = 0; w < NWB; w++) { uint64_t x = in[w]; while (x) { int i = (w << 6) + __builtin_ctzll(x); x &= x - 1;
                    int a = i / B, b = i % B, sm = a + b, vv = sm + lam, cc = vv >= B, ww = sm + cc;
                    if ((ww >= B) != mu) continue;
                    bset(P1, (vv % B) * B + (ov ? ph : ww % B)); } }
            }
            c->GcM[t + 1][0] = M1[0]; c->GcM[t + 1][1] = M1[1];
            if (empty(G1) && empty(P1) && !M1[0] && !M1[1]) { c->dropped++; c->pruned_at[t]++; continue; }      // 孫も閉じ込みも作れない: この枝を打ち切る
        }
        norm_dfs(c, t + 1, lo2, OV[t] ? S->ph[t] : h);
    }
}
static void init_sets(ctx_t *c) {
    memset(c->G[0], 0, 8 * NWB); memset(c->GcP[0], 0, 8 * NWB); c->GcM[0][0] = c->GcM[0][1] = 0;
    for (int sm = 0; sm <= 2 * B - 2; sm++) { int lo = sm < B ? sm : B - 1; bset(c->G[0], lo * B + sm - lo); }
    if (PAR[0] == 0) { for (int m = 0; m < B; m++) bset(c->GcM[0], m); }
    else memcpy(c->GcP[0], c->G[0], 8 * NWB);
}

// ---- 検証 ----
static int rev_add(int *x, int D) {
    static int t[1 << 16]; int cc = 0;
    for (int i = 0; i < D; i++) t[i] = x[i] + x[D - 1 - i];
    for (int i = 0; i < D; i++) { int v = t[i] + cc; cc = v >= B; x[i] = v - (cc ? B : 0); }
    if (cc) x[D++] = 1;
    return D;
}
static int is_pal(const int *x, int D) { for (int i = 0, j = D - 1; i < j; i++, j--) if (x[i] != x[j]) return 0; return 1; }
static int topd(int i) { return i < K ? TA[0][i] : TA[0][K + (i - K) % L]; }
static int botd(int i) { return i < K ? TB[0][i] : TB[0][K + (i - K) % L]; }
static int build(int *x, int nt, const int *w, int n) {
    int D = 0;
    for (int i = 0; i < K + nt; i++) x[D++] = botd(i);
    for (int i = 0; i < n; i++) x[D++] = w[i];
    for (int i = K + nt - 1; i >= 0; i--) x[D++] = topd(i);
    return D;
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: coreauto4t cycfile m [s0]   |   coreauto4t -run B ovbits cinbits outerfile\n"); return 2; }
    char ovs[MAXP + 1]; int m = 1, s0lo = 0, s0hi = -1;
    if (!strcmp(argv[1], "-run")) {
        // Seal–Brown 型: 端の窓は outer ファイル、列は長さ1（0/ω）。状態は lam = cin, mu = 1 − cin, ph = ω·cin
        if (argc < 6) { fprintf(stderr, "usage: coreauto4t -run B ovbits cinbits outerfile\n"); return 2; }
        B = atoi(argv[2]); P = (int)strlen(argv[3]); int CIN[MAXP]; strcpy(ovs, argv[3]);
        for (int t = 0; t < P; t++) CIN[t] = argv[4][t] - '0';
        FILE *f = fopen(argv[5], "r"); int bb, pp; char o2[MAXP + 1], c2[MAXP + 1], bar[4];
        if (!f || fscanf(f, "%d %d %d %s %s", &bb, &pp, &K, o2, c2) != 5) { fprintf(stderr, "cannot read %s\n", argv[5]); return 1; }
        for (int i = 0; i < K; i++) if (fscanf(f, "%d", &TA[0][i]) != 1) return 1;
        if (fscanf(f, "%3s", bar) != 1) return 1;
        for (int i = 0; i < K; i++) if (fscanf(f, "%d", &TB[0][i]) != 1) return 1;
        fclose(f);
        P0 = P; L = 1; int w = B - 1;
        TA[0][K] = w * CIN[P - 1]; TB[0][K] = w * (1 - CIN[P - 1]);
        for (int t = 0; t < P; t++) { SCB[0][t] = CIN[t]; SCA[0][t] = 1 - CIN[t]; SPD[0][t] = w * CIN[t]; }
    } else {
        FILE *f = fopen(argv[1], "r"); char sl[8];
        if (!f || fscanf(f, "%d %d %d %d %s", &B, &P0, &K, &L, ovs) != 5) { fprintf(stderr, "cannot read %s\n", argv[1]); return 1; }
        for (int t = 0; t < P0; t++) {
            for (int i = 0; i < K; i++) if (fscanf(f, "%d", &TA[t][i]) != 1) return 1; if (fscanf(f, "%7s", sl) != 1) return 1;
            for (int i = 0; i < L; i++) if (fscanf(f, "%d", &TA[t][K + i]) != 1) return 1; if (fscanf(f, "%7s", sl) != 1) return 1;
            for (int i = 0; i < K; i++) if (fscanf(f, "%d", &TB[t][i]) != 1) return 1; if (fscanf(f, "%7s", sl) != 1) return 1;
            for (int i = 0; i < L; i++) if (fscanf(f, "%d", &TB[t][K + i]) != 1) return 1;
        }
        for (int i = 0; i < L; i++) {
            for (int t = 0; t < P0; t++) if (fscanf(f, "%d", &SCB[i][t]) != 1) return 1; if (fscanf(f, "%7s", sl) != 1) return 1;
            for (int t = 0; t < P0; t++) if (fscanf(f, "%d", &SCA[i][t]) != 1) return 1; if (fscanf(f, "%7s", sl) != 1) return 1;
            for (int t = 0; t < P0; t++) if (fscanf(f, "%d", &SPD[i][t]) != 1) return 1;
        }
        fclose(f);
        m = atoi(argv[2]); P = m * P0; if (argc > 3) s0lo = s0hi = atoi(argv[3]);
    }
    if (P > MAXP) { fprintf(stderr, "period too long\n"); return 2; }
    if (s0hi < 0) s0hi = L - 1;
    for (int t = 0; t < P; t++) OV[t] = ovs[t % P0] - '0';
    int nov = 0; for (int t = 0; t < P; t++) nov += OV[t];
    if (2 * B - 2 >= SUMF) { fprintf(stderr, "base must be <= %d (rebuild with larger -DDB)\n", SUMF / 2); return 2; }
    if (getenv("ALIVE")) ALIVE = atoi(getenv("ALIVE"));
    if (getenv("MAXDEPTH")) MAXDEPTH = atoi(getenv("MAXDEPTH"));
    if (getenv("LOOK")) LOOK = atoi(getenv("LOOK"));
    int cl = getenv("CORE_CAP_LOG") ? atoi(getenv("CORE_CAP_LOG")) : 24; if (cl > 31) cl = 31;
    ECAP = 1ll << cl; HCAP = 1ull << (cl + 1);
    E = malloc(sizeof(entry) * ECAP); H = malloc(sizeof(int32_t) * HCAP);
    if (!E || !H) { fprintf(stderr, "out of memory\n"); return 2; }
    int nth = 1;
#ifdef _OPENMP
    nth = omp_get_max_threads();
#endif
    ctx_t *C = calloc(nth, sizeof(ctx_t));
    for (int i = 0; i < nth; i++) { C[i].dc = calloc(1u << DCBITS, sizeof(kkey)); C[i].dcv = calloc(1u << DCBITS, 1); C[i].sub = calloc(1, sizeof(ctx_t)); }
    SBITS = 1; while ((1 << SBITS) < 2 * B - 1) SBITS++;
    NWB = (B * B + 63) / 64; if (NWB > GW || B > 128) { fprintf(stderr, "base too large for the pair bitset\n"); return 2; }
    int anyfound = 0;
    for (int s0 = s0lo; s0 <= s0hi; s0++) for (PAR0 = 0; PAR0 <= 1; PAR0++) {
        PAR[0] = PAR0; OO[0] = 0;
        for (int t = 0; t < P; t++) { PAR[t + 1] = PAR[t] ^ OV[t]; OO[t + 1] = OO[t] + (OV[t] && PAR[t] == 1); }
        DELTA = OO[P];
        if (DELTA < 1 || DELTA > 31 || 2 * P + DB * nov + 5 + SBITS * DELTA > 64 * KW) { fprintf(stderr, "key too long (rebuild with larger -DKW) or delta=0: P=%d nov=%d delta=%d\n", P, nov, DELTA); continue; }
        int skip = 0; for (int j = 1; j < m && !skip; j++) if (PAR[j * P0] == PAR0) { int r = ((s0 - OO[j * P0]) % L + L) % L; if (r < s0) skip = 1; }
        if (skip) continue;
        if (DELTA % L) { printf("B=%d P=%d L=%d par0=%d delta=%d: delta is not a multiple of L, skipped\n", B, P, L, PAR0, DELTA); continue; }
        CUR_S0 = s0;
        st_t R; memset(&R, 0, sizeof R);
        for (int t = 0; t < P; t++) { R.lam[t] = SCB[s0][t % P0]; R.mu[t] = SCA[s0][t % P0]; if (OV[t]) R.ph[t] = SPD[s0][t % P0]; }
        for (int i = 0; i < DELTA; i++) { int k = ((s0 - DELTA + i) % L + L) % L; R.lag[i][0] = TB[0][K + k]; R.lag[i][1] = TA[0][K + k]; }
        R.nk = 0;
        for (uint64_t i = 0; i < HCAP; i++) H[i] = -1;
        for (int i = 0; i < nth; i++) memset(C[i].dcv, 0, 1u << DCBITS);
        NE = 0; cap_hit = 0;
        kkey rk = pack(&R); insert(&rk, -1, 0);
        int64_t acc = -1, lstart = 0, lend = NE; int depth = 0; long dropped = 0, dchit = 0;
        int depth_cut = 0;
        while (lstart < lend && acc < 0 && !cap_hit) {
            if (depth >= MAXDEPTH) { depth_cut = 1; break; }
            // 1. この層の状態のうち、中心で閉じられるものを探す
            int64_t found = -1;
            #pragma omp parallel for schedule(dynamic, 64)
            for (int64_t q = lstart; q < lend; q++) {
                int tid = 0;
#ifdef _OPENMP
                tid = omp_get_thread_num();
#endif
                if (found >= 0 && q > found) continue;
                st_t X; unpack(&E[q].key, &X);
                if (closes(&C[tid], &X)) {
                    #pragma omp critical
                    { if (found < 0 || q < found) found = q; }
                }
            }
            if (found >= 0) { acc = found; break; }
            // 2. 次の層を作る
            #pragma omp parallel for schedule(dynamic, 16)
            for (int64_t q = lstart; q < lend; q++) {
                int tid = 0;
#ifdef _OPENMP
                tid = omp_get_thread_num();
#endif
                ctx_t *c = &C[tid];
                unpack(&E[q].key, &c->S); c->curidx = q; init_sets(c);
                for (int sm = 0; sm <= 2 * B - 2; sm++) { int lo = sm < B ? sm : B - 1; memset(&c->N, 0, sizeof c->N); c->ch_s0 = sm; norm_dfs(c, 0, lo, sm - lo); }
            }
            // 3. 新しい状態を表に入れる（重複を除く）
            if (getenv("STATS")) {
                long nd = 0, lf = 0, pr[MAXP + 1] = {0};
                for (int i = 0; i < nth; i++) { nd += C[i].nodes; lf += C[i].leaves; for (int t = 0; t <= P; t++) { pr[t] += C[i].pruned_at[t]; C[i].pruned_at[t] = 0; } C[i].nodes = C[i].leaves = 0; }
                long ex = lend - lstart;
                fprintf(stderr, "  STATS depth %d: expanded %ld states, DFS nodes %ld (%.1f per state), reached phase P %ld (%.2f per state); pruned by phase:", depth + 1, ex, nd, (double)nd / ex, lf, (double)lf / ex);
                for (int t = 0; t < P; t++) if (pr[t]) fprintf(stderr, " t%d:%ld", t, pr[t]);
                fprintf(stderr, "\n");
            }
            for (int i = 0; i < nth && !cap_hit; i++) {
                for (int64_t j = 0; j < C[i].on && !cap_hit; j++) insert(&C[i].ok[j], C[i].op[j], C[i].os[j]);
                C[i].on = 0; dropped += C[i].dropped; dchit += C[i].dchit; C[i].dropped = C[i].dchit = 0;
            }
            depth++; lstart = lend; lend = NE;
            { long d2 = 0; for (int i = 0; i < nth; i++) d2 += C[i].dropped2; fprintf(stderr, "  s0=%d par0=%d depth %d: new %lld, stored %lld, dropped(dead) %ld, dropped by 2nd lookahead %ld\n", s0, PAR0, depth, (long long)(lend - lstart), (long long)NE, dropped, d2); }
        }
        if (L == 1 && m == 1) printf("B=%d P=%d par0=%d delta=%d  stored=%lld dropped=%ld depth=%d  ", B, P, PAR0, DELTA, (long long)NE, dropped, depth);   // coreauto2w と同じ見出し（symbolic_proof.py が読む）
        else printf("B=%d P=%d (ov %s x %d) L=%d s0=%d par0=%d delta=%d  stored=%lld dropped=%ld depth=%d  ", B, P, ovs, m, L, s0, PAR0, DELTA, (long long)NE, dropped, depth);
        if (acc < 0) { printf(cap_hit ? "CAPACITY EXCEEDED (inconclusive)\n" : depth_cut ? "DEPTH LIMIT (inconclusive)\n" : "=> no core of ANY length\n"); fflush(stdout); continue; }
        // 復元: 層ごとの和と、閉じ込みの中心の数字
        ctx_t *c0 = &C[0]; st_t X; unpack(&E[acc].key, &X);
        c0->close_found = 0; c0->CS[0] = X; close_layer(c0, 0, &c0->CS[0]);
        int lay[8192], Q = 0; int64_t v = acc;
        while (E[v].parent >= 0) { lay[Q++] = E[v].s0; v = E[v].parent; }
        int w0[8192], n = 0;
        for (int k = Q - 1; k >= 0; k--) w0[n++] = lay[k] < B ? lay[k] : B - 1;
        if (PAR0 == 0) w0[n++] = c0->cl_mid0; else { w0[n++] = c0->cl_pair0[0]; w0[n++] = c0->cl_pair0[1]; }
        for (int k = 0; k < Q; k++) w0[n++] = lay[k] - (lay[k] < B ? lay[k] : B - 1);
        printf("=> CORE FOUND (%d layers + center)\n", Q);
        // 和だけ決まった数 x0 から1周期計算すると、本物の族の数（列が δ 対伸びたもの）になる
        static int x[1 << 16], xe[1 << 16]; int w[8192];
        int nt = 3 * L + s0, D = build(x, nt, w0, n), ok = 1;
        for (int t = 0; t < P; t++) D = rev_add(x, D);
        nt += DELTA;
        if (D != 2 * (K + nt) + n) { printf("   reconstruction: unexpected length\n"); fflush(stdout); continue; }
        for (int j = 0; j < n; j++) w[j] = x[K + nt + j];
        { int De = build(xe, nt, w, n); if (De != D || memcmp(x, xe, sizeof(int) * D)) ok = 0; }
        printf("   core (low->high): "); for (int j = 0; j < n; j++) printf(B > 10 ? "%d " : "%d", w[j]); printf("\n");
        printf("   FULL NUMBER x0 (%d digits): ", D); for (int i = D - 1; i >= 0; i--) { if (B <= 36) putchar("0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"[x[i]]); else printf("%d ", x[i]); } printf("\n");
        for (int rep = 1; rep <= 6 && ok; rep++) {
            for (int t = 0; t < P; t++) { D = rev_add(x, D); if (is_pal(x, D)) { ok = 0; break; } }
            int De = build(xe, nt + rep * DELTA, w, n);
            if (De != D || memcmp(x, xe, sizeof(int) * D)) ok = 0;
        }
        printf("   direct reverse-and-add simulation, 6 periods: %s\n", ok ? "SELF-SIMILAR, NO PALINDROME (VERIFIED)" : "FAILED");
        if (ok) anyfound = 1;
        fflush(stdout);
    }
    printf("summary: %s\n", anyfound ? "FAMILY FOUND" : "none");
    return 0;
}

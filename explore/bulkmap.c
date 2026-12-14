// bulkmap.c — 「周期語の本体」をもつ数の、本体だけの写像を全数で調べる（ダイヤル数型の族の第1段）。
//
// 形: N = TOP · u-列 · CEN · v-列 · BOT。u, v は長さ p の語のくり返し。
// 数字は動かない（桁あふれは最上位に1桁足すだけ）ので、語は「絶対位置 mod p」で添字をつける:
//   下側の列の位置 i の数字 = v[i mod p]、上側の列の位置 h の数字 = u[h mod p]。
// 位置 i の鏡は D−1−i。δ = D mod p とすると列和は
//   s_k = v[k] + u[(δ−1−k) mod p]        （下側の位置 i ≡ k）
//   t_k = u[k] + v[(δ−1−k) mod p]        （上側の位置 h ≡ k。t_k は s_{δ−1−k} と同じ列）
// 繰り上がりはどちらの列でも位置の小さい方から大きい方へ流れる。1周期ぶん通したときの写像 f は
// 0 固定・1 固定・恒等（素通し）のどれか。固定なら列の中の繰り上がりは入力によらず決まり、
// 素通しなら入ってくる1ビット（下は BOT 側から cl、上は CEN 側から ch）で決まる。
// 新しい語:  v'[k] = (s_k + c_k) mod B,   u'[k] = (t_k + c'_k) mod B,   δ' = δ + o（o は桁あふれ）。
// 入力 (o, cl, ch) は端と中心が決める（第2段で合わせる）ので、ここでは自由とし、状態のグラフの閉路を調べる。
//
// 「本体が回文を妨げる」状態: どこかの列和が B 以上（繰り上がりあり、型A でない）で、かつ全部の列和が
// {0, B+1} ではない（型B でない）。本体がずっとこの状態なら、端に関係なく回文は現れない。
//
// usage: bulkmap B p        出力: 状態数、強連結成分の数と例
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

static int B, p; static int64_t Bp, N;
static void dec(int64_t x, int *u, int *v, int *d) {
    int64_t vi = x % Bp; x /= Bp; int64_t ui = x % Bp; *d = (int)(x / Bp);
    for (int k = 0; k < p; k++) { v[k] = vi % B; vi /= B; u[k] = ui % B; ui /= B; }
}
static int64_t enc(const int *u, const int *v, int d) {
    int64_t ui = 0, vi = 0;
    for (int k = p - 1; k >= 0; k--) { ui = ui * B + u[k]; vi = vi * B + v[k]; }
    return ((int64_t)d * Bp + ui) * Bp + vi;
}
static inline int md(int a) { a %= p; return a < 0 ? a + p : a; }
// 列和 w[0..p-1] の列に繰り上がりを流す。入力 cin（素通しのときだけ効く）。新しい数字を out に。戻り値 1 = 素通し
static int chain(const int *w, int cin, int *out) {
    int f[2];
    for (int c0 = 0; c0 < 2; c0++) { int c = c0; for (int k = 0; k < p; k++) c = (w[k] + c) >= B; f[c0] = c; }
    int c = (f[0] == f[1]) ? f[0] : cin, tr = f[0] != f[1];
    for (int k = 0; k < p; k++) { int x = w[k] + c; out[k] = x % B; c = x >= B; }
    return tr;
}
static void sums(const int *u, const int *v, int d, int *s, int *t) {
    for (int k = 0; k < p; k++) { s[k] = v[k] + u[md(d - 1 - k)]; t[k] = u[k] + v[md(d - 1 - k)]; }
}
static int blocked(const int *s) {
    int carry = 0, allB = 1;
    for (int k = 0; k < p; k++) { if (s[k] >= B) carry = 1; if (s[k] != 0 && s[k] != B + 1) allB = 0; }
    return carry && !allB;
}
static int trivial(const int *u, const int *v) {   // 0 と B−1 だけ（Seal–Brown 型）
    for (int k = 0; k < p; k++) if ((u[k] && u[k] != B - 1) || (v[k] && v[k] != B - 1)) return 0;
    return 1;
}
// 状態 x から入力 e（ビット: o | cl<<1 | ch<<2）での行き先。入力が効かない枝は -1
static int64_t next(int64_t x, int e) {
    int u[16], v[16], d, s[16], t[16], nu[16], nv[16];
    dec(x, u, v, &d); sums(u, v, d, s, t);
    int o = e & 1, cl = (e >> 1) & 1, ch = (e >> 2) & 1;
    int trl = chain(s, cl, nv), trh = chain(t, ch, nu);
    if ((cl && !trl) || (ch && !trh)) return -1;
    return enc(nu, nv, (d + o) % p);
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: bulkmap B p [mode: 1 = 本体が回文を妨げる状態だけ（既定）, 0 = 全状態]\n"); return 2; }
    B = atoi(argv[1]); p = atoi(argv[2]); int mode = argc > 3 ? atoi(argv[3]) : 1;
    Bp = 1; for (int k = 0; k < p; k++) Bp *= B; N = Bp * Bp * p;
    uint8_t *ok = malloc(N);
    int64_t nok = 0;
    for (int64_t x = 0; x < N; x++) {
        int u[16], v[16], d, s[16], t[16]; dec(x, u, v, &d); sums(u, v, d, s, t);
        ok[x] = mode ? blocked(s) : 1; nok += ok[x];
    }
    // 反復版 Tarjan（ok の状態だけの部分グラフ）
    int32_t *idx = malloc(sizeof(int32_t) * N), *low = malloc(sizeof(int32_t) * N);
    int64_t *stk = malloc(sizeof(int64_t) * N), *cs = malloc(sizeof(int64_t) * N); int8_t *ce = malloc(N);
    uint8_t *on = calloc(N, 1); int32_t *comp = malloc(sizeof(int32_t) * N);
    for (int64_t x = 0; x < N; x++) idx[x] = -1;
    int32_t counter = 0, ncomp = 0; int64_t sp = 0;
    long nscc = 0, nscc_o = 0, nscc_o_nt = 0, nscc_nu = 0; int shown = 0;
    for (int64_t r = 0; r < N; r++) {
        if (!ok[r] || idx[r] >= 0) continue;
        int64_t csp = 0; cs[csp] = r; ce[csp] = 0; csp++; idx[r] = low[r] = counter++; stk[sp++] = r; on[r] = 1;
        while (csp) {
            int64_t x = cs[csp - 1];
            if (ce[csp - 1] < 8) {
                int e = ce[csp - 1]++; int64_t y = next(x, e);
                if (y < 0 || !ok[y]) continue;
                if (idx[y] < 0) { idx[y] = low[y] = counter++; stk[sp++] = y; on[y] = 1; cs[csp] = y; ce[csp] = 0; csp++; }
                else if (on[y] && idx[y] < low[x]) low[x] = idx[y];
                continue;
            }
            csp--;
            if (csp) { int64_t pr = cs[csp - 1]; if (low[x] < low[pr]) low[pr] = low[x]; }
            if (low[x] != idx[x]) continue;
            // x が根の成分を取り出す
            int64_t start = sp; do { start--; } while (stk[start] != x);
            int64_t size = sp - start;
            for (int64_t q = start; q < sp; q++) { on[stk[q]] = 0; comp[stk[q]] = ncomp; }
            // 閉路があるか（大きさ2以上、または自己ループ）、成分の中に桁あふれ o=1 の辺があるか、自明でない語を含むか
            int cyc = size > 1, hasO = 0, nt = 0, nu = 0;
            for (int64_t q = start; q < sp; q++) {
                int64_t z = stk[q];
                for (int e = 0; e < 8; e++) { int64_t y = next(z, e); if (y < 0 || !ok[y] || comp[y] != ncomp) continue; if (y == z) cyc = 1; if (e & 1) hasO = 1; }
                int u[16], v[16], d; dec(z, u, v, &d); if (!trivial(u, v)) nt = 1;
                for (int k = 0; k < p; k++) if (u[k] != u[0] || v[k] != v[0] || u[k] != v[k]) nu = 1;
            }
            if (cyc) {
                nscc++; if (hasO) nscc_o++;
                if (hasO && nt) {
                    nscc_o_nt++; if (nu) nscc_nu++;
                    if (shown < 6) {
                        shown++;
                        printf("  成分 %ld: 状態 %lld 個%s。例:", nscc_o_nt, (long long)size, nu ? "（一様でない語を含む）" : "");
                        for (int64_t q = start; q < sp && q < start + 4; q++) {
                            int u[16], v[16], d; dec(stk[q], u, v, &d);
                            printf(" [u="); for (int k = 0; k < p; k++) printf("%s%d", k ? "," : "", u[k]);
                            printf(" v="); for (int k = 0; k < p; k++) printf("%s%d", k ? "," : "", v[k]);
                            printf(" δ=%d]", d);
                        }
                        printf("\n");
                    }
                }
            }
            sp = start; ncomp++;
        }
    }
    printf("B=%d p=%d mode=%d: 状態 %lld、対象 %lld、閉路のある成分 %ld、うち桁あふれを含む %ld、さらに 0/B−1 以外の数字を含む %ld（うち一様でない語を含む %ld）\n",
           B, p, mode, (long long)N, (long long)nok, nscc, nscc_o, nscc_o_nt, nscc_nu);
    return 0;
}

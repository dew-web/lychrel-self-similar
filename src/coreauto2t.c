// coreauto2t.c — coreauto2w.c の出発点を「0/ω の列」から「周期語の列」（outauto2cyc -cyc -w が書く cyc_*.txt）に変えた版。
//   周期語の列の各位置の状態（cb, ca, pd）を中心の自動機械の (lam, mu, ph) とし、δ 層前の位相0の対を列から取る。
//   パターンは端の周期 P0 の ov を m 回くり返したもの（δ が列の周期 L の倍数になるように m を選ぶ）。
// 以下は coreauto2w.c の説明:
//   違い: 数字は6ビット（基数63まで）、キーが256ビットを超えるときはエラーで止まる、状態数の上限は環境変数 CORE_CAP_LOG（既定24）。
// coreauto2.c — 中心コアを「外側（長い 0/ω 列）から中心へ」1層ずつ組み立てるオートマトン。
// 列の中の状態 RUN から出発するので、周期の閉条件（位相P=位相0、δ層ずれ）が最初から効き、到達集合が小さい。
// 各状態から「ここで中心に到達して閉じる」δ+1 層の閉じ込み列を試し、成功すればコアが存在する。
// 到達集合を全部調べて閉じ込みが一度も成功しなければ、長さに関係なくコアは存在しない。
//
// 位相 t の距離（中心から）: d_t = d_0 + OO[t],  OO[t+1] = OO[t] + [ov_t=1 かつ 偶数長->奇数長]
// usage: ./coreauto2 B ovbits cinbits [outerfile]
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
typedef unsigned __int128 u128;

static int B, P, CIN[64], OV[64], PAR[65], OO[65], DELTA, PAR0;
typedef struct { int lam[64], mu[64], ph[64]; int lag[32][2]; } st_t;
#ifndef DB
#define DB 6          /* 数字1つのビット数。-DDB=8 で基数254まで */
#endif
#define DM ((1 << DB) - 1)
#define SENT DM
typedef struct { uint64_t w[4]; } kkey;
static inline void setb(kkey *k, int *sh, uint64_t v, int nb) { for (int i = 0; i < nb; i++, (*sh)++) if ((v >> i) & 1) k->w[*sh >> 6] |= 1ull << (*sh & 63); }
static inline uint64_t getb(const kkey *k, int *sh, int nb) { uint64_t v = 0; for (int i = 0; i < nb; i++, (*sh)++) v |= ((k->w[*sh >> 6] >> (*sh & 63)) & 1ull) << i; return v; }
static inline int keq(const kkey *a, const kkey *b) { return a->w[0] == b->w[0] && a->w[1] == b->w[1] && a->w[2] == b->w[2] && a->w[3] == b->w[3]; }

static kkey pack(const st_t *s) {
    kkey k = {{0, 0, 0, 0}}; int sh = 0;
    for (int t = 0; t < P; t++) setb(&k, &sh, s->lam[t] & 1, 1);
    for (int t = 0; t < P; t++) setb(&k, &sh, s->mu[t] & 1, 1);
    for (int t = 0; t < P; t++) if (OV[t]) setb(&k, &sh, s->ph[t] & DM, DB);
    for (int i = 0; i < DELTA; i++) { setb(&k, &sh, s->lag[i][0] & DM, DB); setb(&k, &sh, s->lag[i][1] & DM, DB); }
    return k;
}
static void unpack(kkey k, st_t *s) {
    memset(s, 0, sizeof *s); int sh = 0;
    for (int t = 0; t < P; t++) s->lam[t] = (int)getb(&k, &sh, 1);
    for (int t = 0; t < P; t++) s->mu[t] = (int)getb(&k, &sh, 1);
    for (int t = 0; t < P; t++) if (OV[t]) s->ph[t] = (int)getb(&k, &sh, DB);
    for (int i = 0; i < DELTA; i++) { s->lag[i][0] = (int)getb(&k, &sh, DB); s->lag[i][1] = (int)getb(&k, &sh, DB); }
}

typedef struct { kkey key; int32_t parent; uint8_t lo0, hi0; } entry;
static entry *E; static int64_t NE, ECAP = 1 << 24;
static int32_t *H; static uint64_t HCAP = 1ull << 25;   // main で CORE_CAP_LOG から決め直す
static int cap_hit;
static int64_t insert(kkey key, int32_t parent, int lo0, int hi0) {
    uint64_t x = key.w[0] * 0x9E3779B97F4A7C15ull ^ key.w[1] * 0xC2B2AE3D27D4EB4Full ^ key.w[2] * 0x165667B19E3779F9ull ^ key.w[3] * 0x27D4EB2F165667C5ull;
    uint64_t h = (x ^ (x >> 31)) & (HCAP - 1);
    while (H[h] >= 0) { if (keq(&E[H[h]].key, &key)) return -2; h = (h + 1) & (HCAP - 1); }
    if (NE >= ECAP) { cap_hit = 1; return -1; }
    H[h] = (int32_t)NE; E[NE].key = key; E[NE].parent = parent; E[NE].lo0 = (uint8_t)lo0; E[NE].hi0 = (uint8_t)hi0;
    return NE++;
}

// ---- 通常の層（全位相が距離1以上）----
static st_t S, N; static int64_t curidx;
static int lowout[66], highout[66], ch_lo0, ch_hi0;
static void norm_dfs(int t, int lo, int hi) {
    if (cap_hit) return;
    if (t == P) {
        if (lo != S.lag[0][0] || hi != S.lag[0][1]) return;          // 位相P = δ層前の位相0
        for (int i = 0; i + 1 < DELTA; i++) { N.lag[i][0] = S.lag[i + 1][0]; N.lag[i][1] = S.lag[i + 1][1]; }
        N.lag[DELTA - 1][0] = ch_lo0; N.lag[DELTA - 1][1] = ch_hi0;
        insert(pack(&N), (int32_t)curidx, ch_lo0, ch_hi0);
        return;
    }
    int s = lo + hi, v = s + S.lam[t];
    lowout[t] = v % B; N.lam[t] = v >= B;
    for (int g = 0; g <= 1; g++) {
        if (((s + g) >= B) != S.mu[t]) continue;                    // 上側の桁から出る繰り上がりが要求どおり
        highout[t] = (s + g) % B; N.mu[t] = g;
        if (OV[t]) N.ph[t] = highout[t];
        int nlo = lowout[t], nhi = OV[t] ? S.ph[t] : highout[t];    // 桁あふれ位相は「今の下 + 1層前の上」
        norm_dfs(t + 1, nlo, nhi);
    }
}

// ---- 閉じ込み（中心に到達する δ+1 層）----
static int close_lo0, close_hi0; static int close_found = 0;
static int cl_mid0, cl_pair0[2];
static void close_layer(int j, st_t *Sx);
static st_t CS[40];   // 閉じ込みの各層の状態
static int cl_low[66], cl_high[66], cl_mid[66];
static void close_dfs(int j, int t, st_t *Sx, st_t *Nx, int in_lo, int in_hi, int in_mid, int p0lo, int p0hi) {
    if (close_found) return;
    if (t == P) {                                                    // 位相P のチェック
        if (OO[P] > j) { if (Sx->lag[0][1] == SENT || in_lo != Sx->lag[0][0] || in_hi != Sx->lag[0][1]) return; }
        else if (OO[P] == j) {
            if (PAR[0] == 0) { if (Sx->lag[0][1] != SENT || in_mid != Sx->lag[0][0]) return; }
            else { if (Sx->lag[0][1] == SENT || in_lo != Sx->lag[0][0] || in_hi != Sx->lag[0][1]) return; }
            close_found = 1; return;                                // 全位相が中心に到達して整合
        }
        for (int i = 0; i + 1 < DELTA; i++) { Nx->lag[i][0] = Sx->lag[i + 1][0]; Nx->lag[i][1] = Sx->lag[i + 1][1]; }
        Nx->lag[DELTA - 1][0] = p0lo; Nx->lag[DELTA - 1][1] = p0hi;
        st_t nn = *Nx; CS[j + 1] = nn;
        close_layer(j + 1, &CS[j + 1]);
        return;
    }
    if (OO[t] < j) {                                                 // この位相は終了済み
        // 次の位相の入力: 偶数長->奇数長 なら中央の数字 = 1層前の上の出力（中心の上）
        close_dfs(j, t + 1, Sx, Nx, -1, -1, Sx->ph[t], p0lo, p0hi);
        return;
    }
    if (OO[t] == j) {                                                // この位相は中心
        if (PAR[t] == 0) {
            int m = in_mid, v = 2 * m + Sx->lam[t];
            if ((v >= B) != Sx->mu[t]) return;
            cl_mid[t] = v % B;
            // 次の位相: 桁あふれなし -> 中央; 奇数長->偶数長 -> (中央の出力, 1層前の上)
            if (!OV[t]) close_dfs(j, t + 1, Sx, Nx, -1, -1, cl_mid[t], p0lo, p0hi);
            else close_dfs(j, t + 1, Sx, Nx, cl_mid[t], Sx->ph[t], -1, p0lo, p0hi);
        } else {
            int s = in_lo + in_hi, v = s + Sx->lam[t], c = v >= B, w = s + c;
            if ((w >= B) != Sx->mu[t]) return;
            cl_low[t] = v % B; cl_high[t] = w % B;
            Nx->ph[t] = cl_high[t];                                  // 偶数長->奇数長 の次位相は次の層でこれを中央に使う
            if (!OV[t]) close_dfs(j, t + 1, Sx, Nx, cl_low[t], cl_high[t], -1, p0lo, p0hi);
            else close_dfs(j, t + 1, Sx, Nx, cl_low[t], Sx->ph[t], -1, p0lo, p0hi);   // 次の位相は距離1（中心でない）
        }
        return;
    }
    // 通常の対
    int s = in_lo + in_hi, v = s + Sx->lam[t];
    int lowo = v % B; Nx->lam[t] = v >= B;
    for (int g = 0; g <= 1; g++) {
        if (((s + g) >= B) != Sx->mu[t]) continue;
        int higho = (s + g) % B; Nx->mu[t] = g;
        int oldph = Sx->ph[t];
        if (OV[t]) Nx->ph[t] = higho;
        close_dfs(j, t + 1, Sx, Nx, lowo, OV[t] ? oldph : higho, -1, p0lo, p0hi);
        if (close_found) return;
    }
}
static void close_layer(int j, st_t *Sx) {
    if (close_found || j > DELTA) return;
    st_t Nx; memset(&Nx, 0, sizeof Nx);
    if (j == 0) {
        if (PAR[0] == 0) for (int m = 0; m < B && !close_found; m++) { cl_mid0 = m; memset(&Nx, 0, sizeof Nx); close_dfs(0, 0, Sx, &Nx, -1, -1, m, m, SENT); }
        else for (int lo = 0; lo < B && !close_found; lo++) for (int hi = 0; hi < B && !close_found; hi++) { cl_pair0[0] = lo; cl_pair0[1] = hi; memset(&Nx, 0, sizeof Nx); close_dfs(0, 0, Sx, &Nx, lo, hi, -1, lo, hi); }
    } else {
        // 位相0 は終了済み。位相0 からの入力は「中央 = 1層前の上の出力」（偶数長->奇数長のときのみ意味を持つ）
        close_dfs(j, 0, Sx, &Nx, -1, -1, -1, 0, 0);
    }
}


static int rev_add(int *x, int D) {
    static int t[1 << 16]; int c = 0;
    for (int i = 0; i < D; i++) t[i] = x[i] + x[D - 1 - i];
    for (int i = 0; i < D; i++) { int v = t[i] + c; c = v >= B; x[i] = v - (c ? B : 0); }
    if (c) x[D++] = 1;
    return D;
}
static int is_pal(const int *x, int D) { for (int i = 0, j = D - 1; i < j; i++, j--) if (x[i] != x[j]) return 0; return 1; }

static int P0, K, L, TA[64][4096], TB[64][4096], SCB[4096][64], SCA[4096][64], SPD[4096][64];
static int topd(int i) { return i < K ? TA[0][i] : TA[0][K + (i - K) % L]; }
static int botd(int i) { return i < K ? TB[0][i] : TB[0][K + (i - K) % L]; }
// 端 K 対 + 列 nt 対 + コア w（下位->上位）で数を作る
static int build(int *x, int nt, const int *w, int n) {
    int D = 0;
    for (int i = 0; i < K + nt; i++) x[D++] = botd(i);
    for (int i = 0; i < n; i++) x[D++] = w[i];
    for (int i = K + nt - 1; i >= 0; i--) x[D++] = topd(i);
    return D;
}

int main(int argc, char **argv) {
    if (argc < 3) { fprintf(stderr, "usage: coreauto2t cycfile m [s0]\n"); return 2; }
    FILE *f = fopen(argv[1], "r"); char ovs[64], sl[8];
    if (fscanf(f, "%d %d %d %d %s", &B, &P0, &K, &L, ovs) != 5) return 1;
    for (int t = 0; t < P0; t++) {
        for (int i = 0; i < K; i++) if (fscanf(f, "%d", &TA[t][i]) != 1) return 1; fscanf(f, "%s", sl);
        for (int i = 0; i < L; i++) if (fscanf(f, "%d", &TA[t][K + i]) != 1) return 1; fscanf(f, "%s", sl);
        for (int i = 0; i < K; i++) if (fscanf(f, "%d", &TB[t][i]) != 1) return 1; fscanf(f, "%s", sl);
        for (int i = 0; i < L; i++) if (fscanf(f, "%d", &TB[t][K + i]) != 1) return 1;
    }
    for (int i = 0; i < L; i++) {
        for (int t = 0; t < P0; t++) fscanf(f, "%d", &SCB[i][t]); fscanf(f, "%s", sl);
        for (int t = 0; t < P0; t++) fscanf(f, "%d", &SCA[i][t]); fscanf(f, "%s", sl);
        for (int t = 0; t < P0; t++) fscanf(f, "%d", &SPD[i][t]);
    }
    fclose(f);
    int m = atoi(argv[2]); P = m * P0;
    for (int t = 0; t < P; t++) OV[t] = ovs[t % P0] - '0';
    int nov = 0; for (int t = 0; t < P; t++) nov += OV[t];
    if (B > DM - 1) { fprintf(stderr, "base must be <= %d (rebuild with larger -DDB)\n", DM - 1); return 2; }
    if (getenv("CORE_CAP_LOG")) { int cl = atoi(getenv("CORE_CAP_LOG")); if (cl > 30) cl = 30; ECAP = 1ll << cl; HCAP = 1ull << (cl + 1); }
    E = malloc(sizeof(entry) * ECAP); H = malloc(sizeof(int32_t) * HCAP);
    int s0lo = 0, s0hi = L - 1; if (argc > 3) s0lo = s0hi = atoi(argv[3]);
    int anyfound = 0;
    for (int s0 = s0lo; s0 <= s0hi; s0++) for (PAR0 = 0; PAR0 <= 1; PAR0++) {
        PAR[0] = PAR0; OO[0] = 0;
        for (int t = 0; t < P; t++) { PAR[t + 1] = PAR[t] ^ OV[t]; OO[t + 1] = OO[t] + (OV[t] && PAR[t] == 1); }
        DELTA = OO[P];
        if (DELTA < 1 || DELTA > 31 || 2 * P + DB * nov + 2 * DB * DELTA > 256) { fprintf(stderr, "key too long or delta=0: P=%d nov=%d delta=%d\n", P, nov, DELTA); continue; }
        // 出発位置の対称性: 時間を j·P0 ずらすと（偶奇が同じなら）、中心が列の OO[j·P0] 先から始まる同じ族になる。
        // だから s0 は「s0 + OO[j·P0] (mod L)」で移り合う組の代表（最小のもの）だけ試せばよい
        { int skip = 0; for (int j = 1; j < m && !skip; j++) if (PAR[j * P0] == PAR0) { int r = ((s0 - OO[j * P0]) % L + L) % L; if (r < s0) skip = 1; }
          if (skip) { printf("B=%d P=%d L=%d s0=%d par0=%d: equivalent to a smaller s0 by time shift, skipped\n", B, P, L, s0, PAR0); continue; } }
        if (DELTA % L) { printf("B=%d P=%d L=%d par0=%d delta=%d: delta is not a multiple of L, skipped\n", B, P, L, PAR0, DELTA); continue; }
        st_t R; memset(&R, 0, sizeof R);
        for (int t = 0; t < P; t++) { R.lam[t] = SCB[s0][t % P0]; R.mu[t] = SCA[s0][t % P0]; if (OV[t]) R.ph[t] = SPD[s0][t % P0]; }
        for (int i = 0; i < DELTA; i++) { int k = ((s0 - DELTA + i) % L + L) % L; R.lag[i][0] = TB[0][K + k]; R.lag[i][1] = TA[0][K + k]; }
        for (uint64_t i = 0; i < HCAP; i++) H[i] = -1;
        NE = 0; cap_hit = 0;
        insert(pack(&R), -1, -1, -1);
        int64_t acc = -1; int acc_m = -1, acc_lo = -1, acc_hi = -1;
        int64_t lend = NE; int depth = 0;
        for (int64_t q = 0; q < NE && !cap_hit; q++) {
            if (q == lend) { depth++; fprintf(stderr, "  s0=%d par0=%d depth %d: %lld states so far\n", s0, PAR0, depth, (long long)NE); lend = NE; }
            st_t Sx; unpack(E[q].key, &Sx); close_found = 0; CS[0] = Sx; close_layer(0, &CS[0]);
            if (close_found) { acc = q; acc_m = cl_mid0; acc_lo = cl_pair0[0]; acc_hi = cl_pair0[1]; break; }
            close_found = 0;
            unpack(E[q].key, &S); curidx = q;
            for (int lo = 0; lo < B; lo++) for (int hi = 0; hi < B; hi++) { memset(&N, 0, sizeof N); ch_lo0 = lo; ch_hi0 = hi; norm_dfs(0, lo, hi); }
        }
        printf("B=%d P=%d (ov %s x %d) L=%d s0=%d par0=%d delta=%d  reachable=%lld  ", B, P, ovs, m, L, s0, PAR0, DELTA, (long long)NE);
        if (acc < 0) { printf(cap_hit ? "CAPACITY EXCEEDED (inconclusive)\n" : "=> no core\n"); fflush(stdout); continue; }
        int lay[8192][2], Q = 0; int64_t v = acc;
        while (E[v].parent >= 0) { lay[Q][0] = E[v].lo0; lay[Q][1] = E[v].hi0; Q++; v = E[v].parent; }
        int w[8192], n = 0;
        for (int k = Q - 1; k >= 0; k--) w[n++] = lay[k][0];
        if (PAR0 == 0) w[n++] = acc_m; else { w[n++] = acc_lo; w[n++] = acc_hi; }
        for (int k = 0; k < Q; k++) w[n++] = lay[k][1];
        printf("=> CORE FOUND (%d layers + center)\n   core (low->high): ", Q);
        for (int j = 0; j < n; j++) printf(B > 10 ? "%d " : "%d", w[j]); printf("\n");
        // 直接の逆順加算で確かめる: 列 nt = r·L + s0 対、1周期 P ステップごとに δ 対伸びた形に戻るか
        static int x[1 << 16], xe[1 << 16];
        int nt = 3 * L + s0, D = build(x, nt, w, n), ok = 1;
        printf("   FULL NUMBER x0 (%d digits, top first): ", D); for (int i = D - 1; i >= 0; i--) printf(B <= 10 ? "%d" : "%d.", x[i]); printf("\n");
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

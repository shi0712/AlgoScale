#include <bits/stdc++.h>
#include <immintrin.h>
using namespace std;

static const int BIGU = 1 << 20;   // u for position 0, so min(g,u) = g
static const int BIGD = 1 << 20;   // exit "d" making exit cost zero
static const int INFV = 100000000;

struct Op {
    int p;
    int lcl, rcl;   // left comp left endpoint / right comp left endpoint (-1 if none)
    int dR;         // exit d for right component (equals exit d for merged component)
    int dN;         // exit d for merged component
    int up, dp;     // u[p], d[p]
};

/* ============ F2 (y = M, x = M-g) vectorized over all g in [0,V] ============ */
__attribute__((target("avx2")))
static int f2_avx2(const int* a, const int* u, const int* darr, int n, int V, int M) {
    alignas(64) int gvbuf[2048];
    int P = (V + 1 + 7) & ~7;
    for (int j = 0; j < P; j++) gvbuf[j] = (j <= V ? j : V);
    __m256i zero = _mm256_setzero_si256();
    __m256i infv = _mm256_set1_epi32(INFV);
    int best = INFV;
    for (int blk = 0; blk < P; blk += 8) {
        __m256i gv = _mm256_load_si256((const __m256i*)(gvbuf + blk));
        __m256i dp0 = zero;
        __m256i T0 = _mm256_set1_epi32(M - a[0] + 1);
        __m256i mk = _mm256_cmpgt_epi32(T0, gv);          // g <= M - a[0]
        __m256i dp1 = _mm256_blendv_epi8(infv, _mm256_sub_epi32(zero, gv), mk);
        for (int i = 1; i < n; i++) {
            __m256i L = _mm256_sub_epi32(zero, _mm256_min_epi32(gv, _mm256_set1_epi32(u[i])));
            __m256i R = _mm256_max_epi32(zero, _mm256_sub_epi32(gv, _mm256_set1_epi32(darr[i])));
            __m256i ndp0 = _mm256_min_epi32(dp0, _mm256_add_epi32(dp1, R));
            __m256i tmp = _mm256_min_epi32(dp1, _mm256_add_epi32(dp0, L));
            __m256i Ti = _mm256_set1_epi32(M - a[i] + 1);
            __m256i mki = _mm256_cmpgt_epi32(Ti, gv);
            __m256i ndp1 = _mm256_blendv_epi8(infv, tmp, mki);
            dp0 = ndp0; dp1 = ndp1;
        }
        alignas(32) int tmp[8];
        _mm256_store_si256((__m256i*)tmp, _mm256_min_epi32(dp0, dp1));
        int lanes = min(8, V + 1 - blk);
        for (int l = 0; l < lanes; l++) best = min(best, tmp[l]);
    }
    return best;
}

/* ============ F1 sweep (g in G) vectorized over g ============ */
__attribute__((target("avx2")))
static void f1_avx2(const vector<int>& glist, const vector<Op>& ops,
                    const vector<int>& grpEnd, const vector<int>& grpVal,
                    int n, int M, long long base, long long& ans,
                    int* buf00, int* buf01, int* buf10, int* buf11) {
    int mG = (int)glist.size();
    int P = (mG + 7) & ~7;
    int B = P >> 3;
    alignas(64) int gvbuf[2048];
    for (int j = 0; j < P; j++) gvbuf[j] = (j < mG ? glist[j] : glist[mG - 1]);
    const int ngrp = (int)grpVal.size();
    __m256i zero = _mm256_setzero_si256();

    for (int b = 0; b < B; b++) {
        __m256i gv = _mm256_load_si256((const __m256i*)(gvbuf + 8 * b));
        __m256i S = zero;
        int* m00 = buf00 + (size_t)b * n * 8;
        int* m01 = buf01 + (size_t)b * n * 8;
        int* m10 = buf10 + (size_t)b * n * 8;
        int* m11 = buf11 + (size_t)b * n * 8;
        int opi = 0;
        for (int gi = 0; gi < ngrp; gi++) {
            int v = grpVal[gi];
            int e = grpEnd[gi];
            for (; opi < e; opi++) {
                const Op& op = ops[opi];
                __m256i L = _mm256_sub_epi32(zero, _mm256_min_epi32(gv, _mm256_set1_epi32(op.up)));
                __m256i R = _mm256_max_epi32(zero, _mm256_sub_epi32(gv, _mm256_set1_epi32(op.dp)));
                int p = op.p;
                if (op.lcl < 0) {
                    if (op.rcl < 0) {
                        // N = A_p
                        __m256i exitN = _mm256_max_epi32(zero, _mm256_sub_epi32(gv, _mm256_set1_epi32(op.dN)));
                        __m256i cN = _mm256_min_epi32(zero, _mm256_add_epi32(L, exitN));
                        S = _mm256_add_epi32(S, cN);
                        _mm256_store_si256((__m256i*)(m00 + p * 8), zero);
                        _mm256_store_si256((__m256i*)(m01 + p * 8), L);
                        _mm256_store_si256((__m256i*)(m10 + p * 8), R);
                        _mm256_store_si256((__m256i*)(m11 + p * 8), zero);
                    } else {
                        // right only: N = A_p * MR
                        int rcl = op.rcl;
                        __m256i B00 = _mm256_load_si256((const __m256i*)(m00 + rcl * 8));
                        __m256i B01 = _mm256_load_si256((const __m256i*)(m01 + rcl * 8));
                        __m256i B10 = _mm256_load_si256((const __m256i*)(m10 + rcl * 8));
                        __m256i B11 = _mm256_load_si256((const __m256i*)(m11 + rcl * 8));
                        __m256i n00 = _mm256_min_epi32(B00, _mm256_add_epi32(L, B10));
                        __m256i n01 = _mm256_min_epi32(B01, _mm256_add_epi32(L, B11));
                        __m256i n10 = _mm256_min_epi32(_mm256_add_epi32(R, B00), B10);
                        __m256i n11 = _mm256_min_epi32(_mm256_add_epi32(R, B01), B11);
                        __m256i exitR = _mm256_max_epi32(zero, _mm256_sub_epi32(gv, _mm256_set1_epi32(op.dR)));
                        __m256i cOldR = _mm256_min_epi32(B00, _mm256_add_epi32(B01, exitR));
                        __m256i cNew = _mm256_min_epi32(n00, _mm256_add_epi32(n01, exitR));
                        S = _mm256_add_epi32(_mm256_sub_epi32(S, cOldR), cNew);
                        _mm256_store_si256((__m256i*)(m00 + p * 8), n00);
                        _mm256_store_si256((__m256i*)(m01 + p * 8), n01);
                        _mm256_store_si256((__m256i*)(m10 + p * 8), n10);
                        _mm256_store_si256((__m256i*)(m11 + p * 8), n11);
                    }
                } else if (op.rcl < 0) {
                    // left only: N = ML * A_p
                    int lcl = op.lcl;
                    __m256i A00 = _mm256_load_si256((const __m256i*)(m00 + lcl * 8));
                    __m256i A01 = _mm256_load_si256((const __m256i*)(m01 + lcl * 8));
                    __m256i A10 = _mm256_load_si256((const __m256i*)(m10 + lcl * 8));
                    __m256i A11 = _mm256_load_si256((const __m256i*)(m11 + lcl * 8));
                    __m256i n00 = _mm256_min_epi32(A00, _mm256_add_epi32(A01, R));
                    __m256i n01 = _mm256_min_epi32(_mm256_add_epi32(A00, L), A01);
                    __m256i n10 = _mm256_min_epi32(A10, _mm256_add_epi32(A11, R));
                    __m256i n11 = _mm256_min_epi32(_mm256_add_epi32(A10, L), A11);
                    __m256i cOldL = _mm256_min_epi32(A00, _mm256_add_epi32(A01, R));
                    __m256i exitN = _mm256_max_epi32(zero, _mm256_sub_epi32(gv, _mm256_set1_epi32(op.dN)));
                    __m256i cNew = _mm256_min_epi32(n00, _mm256_add_epi32(n01, exitN));
                    S = _mm256_add_epi32(_mm256_sub_epi32(S, cOldL), cNew);
                    _mm256_store_si256((__m256i*)(m00 + lcl * 8), n00);
                    _mm256_store_si256((__m256i*)(m01 + lcl * 8), n01);
                    _mm256_store_si256((__m256i*)(m10 + lcl * 8), n10);
                    _mm256_store_si256((__m256i*)(m11 + lcl * 8), n11);
                } else {
                    // both: N = ML * A_p * MR
                    int lcl = op.lcl, rcl = op.rcl;
                    __m256i A00 = _mm256_load_si256((const __m256i*)(m00 + lcl * 8));
                    __m256i A01 = _mm256_load_si256((const __m256i*)(m01 + lcl * 8));
                    __m256i A10 = _mm256_load_si256((const __m256i*)(m10 + lcl * 8));
                    __m256i A11 = _mm256_load_si256((const __m256i*)(m11 + lcl * 8));
                    __m256i b00 = _mm256_min_epi32(A00, _mm256_add_epi32(A01, R));
                    __m256i b01 = _mm256_min_epi32(_mm256_add_epi32(A00, L), A01);
                    __m256i b10 = _mm256_min_epi32(A10, _mm256_add_epi32(A11, R));
                    __m256i b11 = _mm256_min_epi32(_mm256_add_epi32(A10, L), A11);
                    __m256i B00 = _mm256_load_si256((const __m256i*)(m00 + rcl * 8));
                    __m256i B01 = _mm256_load_si256((const __m256i*)(m01 + rcl * 8));
                    __m256i B10 = _mm256_load_si256((const __m256i*)(m10 + rcl * 8));
                    __m256i B11 = _mm256_load_si256((const __m256i*)(m11 + rcl * 8));
                    __m256i n00 = _mm256_min_epi32(_mm256_add_epi32(b00, B00), _mm256_add_epi32(b01, B10));
                    __m256i n01 = _mm256_min_epi32(_mm256_add_epi32(b00, B01), _mm256_add_epi32(b01, B11));
                    __m256i n10 = _mm256_min_epi32(_mm256_add_epi32(b10, B00), _mm256_add_epi32(b11, B10));
                    __m256i n11 = _mm256_min_epi32(_mm256_add_epi32(b10, B01), _mm256_add_epi32(b11, B11));
                    __m256i cOldL = _mm256_min_epi32(A00, _mm256_add_epi32(A01, R));
                    __m256i exitR = _mm256_max_epi32(zero, _mm256_sub_epi32(gv, _mm256_set1_epi32(op.dR)));
                    __m256i cOldR = _mm256_min_epi32(B00, _mm256_add_epi32(B01, exitR));
                    __m256i cNew = _mm256_min_epi32(n00, _mm256_add_epi32(n01, exitR));
                    S = _mm256_add_epi32(_mm256_sub_epi32(_mm256_sub_epi32(S, cOldL), cOldR), cNew);
                    _mm256_store_si256((__m256i*)(m00 + lcl * 8), n00);
                    _mm256_store_si256((__m256i*)(m01 + lcl * 8), n01);
                    _mm256_store_si256((__m256i*)(m10 + lcl * 8), n10);
                    _mm256_store_si256((__m256i*)(m11 + lcl * 8), n11);
                }
            }
            alignas(32) int stmp[8];
            _mm256_store_si256((__m256i*)stmp, S);
            int need = M - v;
            for (int l = 0; l < 8; l++) {
                int jj = 8 * b + l;
                if (jj >= mG) break;
                int g = glist[jj];
                if (g < need) continue;
                long long cand = (long long)v + g + base + stmp[l];
                if (cand < ans) ans = cand;
            }
        }
    }
}

/* ============ scalar fallbacks ============ */
static int f2_scalar(const int* a, const int* u, const int* darr, int n, int V, int M) {
    int best = INFV;
    for (int g = 0; g <= V; g++) {
        int x = M - g;
        int dp0 = 0;
        int dp1 = (a[0] <= x) ? -g : INFV;
        for (int i = 1; i < n; i++) {
            int L = -min(g, u[i]);
            int R = max(0, g - darr[i]);
            int ndp0 = min(dp0, dp1 + R);
            int ndp1 = (a[i] <= x) ? min(dp1, dp0 + L) : INFV;
            dp0 = ndp0; dp1 = ndp1;
        }
        best = min(best, min(dp0, dp1));
    }
    return best;
}

static void f1_scalar(const vector<int>& glist, const vector<Op>& ops,
                      const vector<int>& grpEnd, const vector<int>& grpVal,
                      int n, int M, long long base, long long& ans) {
    vector<int> m00(n), m01(n), m10(n), m11(n);
    for (int j = 0; j < (int)glist.size(); j++) {
        int g = glist[j];
        int S = 0;
        int opi = 0;
        for (size_t gi = 0; gi < grpVal.size(); gi++) {
            int v = grpVal[gi];
            int e = grpEnd[gi];
            for (; opi < e; opi++) {
                const Op& op = ops[opi];
                int L = -min(g, op.up);
                int R = max(0, g - op.dp);
                int p = op.p;
                if (op.lcl < 0) {
                    if (op.rcl < 0) {
                        int exitN = max(0, g - op.dN);
                        S += min(0, L + exitN);
                        m00[p] = 0; m01[p] = L; m10[p] = R; m11[p] = 0;
                    } else {
                        int rcl = op.rcl;
                        int B00 = m00[rcl], B01 = m01[rcl], B10 = m10[rcl], B11 = m11[rcl];
                        int n00 = min(B00, L + B10);
                        int n01 = min(B01, L + B11);
                        int n10 = min(R + B00, B10);
                        int n11 = min(R + B01, B11);
                        int exitR = max(0, g - op.dR);
                        S = S - min(B00, B01 + exitR) + min(n00, n01 + exitR);
                        m00[p] = n00; m01[p] = n01; m10[p] = n10; m11[p] = n11;
                    }
                } else if (op.rcl < 0) {
                    int lcl = op.lcl;
                    int A00 = m00[lcl], A01 = m01[lcl], A10 = m10[lcl], A11 = m11[lcl];
                    int n00 = min(A00, A01 + R);
                    int n01 = min(A00 + L, A01);
                    int n10 = min(A10, A11 + R);
                    int n11 = min(A10 + L, A11);
                    int exitN = max(0, g - op.dN);
                    S = S - min(A00, A01 + R) + min(n00, n01 + exitN);
                    m00[lcl] = n00; m01[lcl] = n01; m10[lcl] = n10; m11[lcl] = n11;
                } else {
                    int lcl = op.lcl, rcl = op.rcl;
                    int A00 = m00[lcl], A01 = m01[lcl], A10 = m10[lcl], A11 = m11[lcl];
                    int b00 = min(A00, A01 + R);
                    int b01 = min(A00 + L, A01);
                    int b10 = min(A10, A11 + R);
                    int b11 = min(A10 + L, A11);
                    int B00 = m00[rcl], B01 = m01[rcl], B10 = m10[rcl], B11 = m11[rcl];
                    int n00 = min(b00 + B00, b01 + B10);
                    int n01 = min(b00 + B01, b01 + B11);
                    int n10 = min(b10 + B00, b11 + B10);
                    int n11 = min(b10 + B01, b11 + B11);
                    int exitR = max(0, g - op.dR);
                    S = S - min(A00, A01 + R) - min(B00, B01 + exitR) + min(n00, n01 + exitR);
                    m00[lcl] = n00; m01[lcl] = n01; m10[lcl] = n10; m11[lcl] = n11;
                }
            }
            if (g >= M - v) {
                long long cand = (long long)v + g + base + S;
                if (cand < ans) ans = cand;
            }
        }
    }
}

struct TestCase {
    int n, m;
    vector<int> a;
};

static inline long long round64(long long x) { return (x + 63) & ~63LL; }

int main() {
    int T;
    if (scanf("%d", &T) != 1) return 0;
    vector<TestCase> tests(T);
    long long maxInts = 0;
    for (int t = 0; t < T; t++) {
        int n, m;
        if (scanf("%d %d", &n, &m) != 2) return 0;
        tests[t].n = n; tests[t].m = m;
        tests[t].a.resize(n);
        for (int i = 0; i < n; i++) if (scanf("%d", &tests[t].a[i]) != 1) return 0;
        if (m >= 2) {
            vector<int> diffs;
            diffs.reserve(n);
            for (int i = 1; i < n; i++) {
                int w = abs(tests[t].a[i] - tests[t].a[i - 1]);
                if (w > 0) diffs.push_back(w);
            }
            sort(diffs.begin(), diffs.end());
            diffs.erase(unique(diffs.begin(), diffs.end()), diffs.end());
            int mG = (int)diffs.size();
            if (mG > 0) {
                int P = (mG + 7) & ~7;
                long long need = (long long)(P >> 3) * n * 8;
                if (need > maxInts) maxInts = need;
            }
        }
    }
    bool has_avx2 = __builtin_cpu_supports("avx2");
    int *b00 = nullptr, *b01 = nullptr, *b10 = nullptr, *b11 = nullptr;
    if (has_avx2 && maxInts > 0) {
        size_t bytes = (size_t)round64(maxInts * (long long)sizeof(int));
        b00 = (int*)aligned_alloc(64, bytes);
        b01 = (int*)aligned_alloc(64, bytes);
        b10 = (int*)aligned_alloc(64, bytes);
        b11 = (int*)aligned_alloc(64, bytes);
    } else {
        maxInts = 0;
    }

    for (int t = 0; t < T; t++) {
        int n = tests[t].n, m = tests[t].m;
        const vector<int>& a = tests[t].a;
        int M = *max_element(a.begin(), a.end());
        int mn = *min_element(a.begin(), a.end());
        int V = M - mn;
        vector<int> u(n), darr(n);
        u[0] = BIGU; darr[0] = 0;
        long long base = -(long long)a[0];
        for (int i = 1; i < n; i++) {
            int w = a[i - 1] - a[i];
            u[i] = max(0, w);
            darr[i] = max(0, -w);
            base += u[i];
        }
        long long ans = (long long)M + base;   // m = 1 answer
        if (m >= 2) {
            int bestS = has_avx2 ? f2_avx2(a.data(), u.data(), darr.data(), n, V, M)
                                 : f2_scalar(a.data(), u.data(), darr.data(), n, V, M);
            ans = min(ans, (long long)M + base + bestS);

            vector<int> glist;
            {
                vector<int> diffs;
                for (int i = 1; i < n; i++) {
                    int w = abs(a[i] - a[i - 1]);
                    if (w > 0) diffs.push_back(w);
                }
                sort(diffs.begin(), diffs.end());
                diffs.erase(unique(diffs.begin(), diffs.end()), diffs.end());
                glist.swap(diffs);
            }
            if (!glist.empty()) {
                vector<int> idx(n);
                iota(idx.begin(), idx.end(), 0);
                sort(idx.begin(), idx.end(), [&](int x, int y) {
                    if (a[x] != a[y]) return a[x] < a[y];
                    return x < y;
                });
                vector<Op> ops;
                ops.reserve(n);
                vector<char> allowed(n, 0);
                vector<int> le(n), ri(n);
                for (int i = 0; i < n; i++) le[i] = ri[i] = i;
                vector<int> grpEnd, grpVal;
                int pos = 0;
                while (pos < n) {
                    int v = a[idx[pos]];
                    int nxt = pos;
                    while (nxt < n && a[idx[nxt]] == v) {
                        int p = idx[nxt];
                        bool leftEx = (p > 0 && allowed[p - 1]);
                        bool rightEx = (p + 1 < n && allowed[p + 1]);
                        Op op;
                        op.p = p;
                        op.lcl = leftEx ? le[p - 1] : -1;
                        op.rcl = rightEx ? (p + 1) : -1;
                        int lcl = op.lcl;
                        int rre = rightEx ? ri[p + 1] : -1;
                        int nl = leftEx ? lcl : p;
                        int nr = rightEx ? rre : p;
                        op.up = u[p];
                        op.dp = darr[p];
                        op.dR = rightEx ? ((rre + 1 < n) ? darr[rre + 1] : BIGD) : BIGD;
                        op.dN = (nr + 1 < n) ? darr[nr + 1] : BIGD;
                        ops.push_back(op);
                        allowed[p] = 1;
                        le[nr] = nl;
                        ri[nl] = nr;
                        nxt++;
                    }
                    grpEnd.push_back((int)ops.size());
                    grpVal.push_back(v);
                    pos = nxt;
                }
                if (has_avx2) {
                    f1_avx2(glist, ops, grpEnd, grpVal, n, M, base, ans, b00, b01, b10, b11);
                } else {
                    f1_scalar(glist, ops, grpEnd, grpVal, n, M, base, ans);
                }
            }
        }
        printf("%lld\n", ans);
    }
    if (b00) { free(b00); free(b01); free(b10); free(b11); }
    return 0;
}

#include <bits/stdc++.h>
using namespace std;

using int64 = long long;

static int64 N;

static int64 query_range(int64 l, int64 r) {
    if (l < 1) l = 1;
    if (r > N) r = N;
    if (l > r) return 0;
    cout << "xor " << l << " " << r << "\n" << flush;
    int64 v;
    if (!(cin >> v)) exit(0);
    if (v == -1) exit(0);
    return v;
}

static int bit_length(int64 x) {
    int k = 0;
    while (x > 0) { ++k; x >>= 1; }
    return k;
}

static void print_answer(int64 a, int64 b, int64 c) {
    cout << "ans " << a << " " << b << " " << c << "\n" << flush;
}

// Solves a pair {u,v} known to lie in the aligned block
// [base, base + 2^m - 1], with u xor v = w.
// Returns the two values in out[0], out[1].
static void solve_pair(int64 base, int m, int64 w, int64 out[2]) {
    while (true) {
        if (m == 1) {
            out[0] = base;
            out[1] = base + 1;
            return;
        }
        int64 half = 1LL << (m - 1);
        int64 l = base;
        int64 r = base + half - 1;
        int64 v = query_range(l, r);
        if (v == 0) {
            base += half;
            --m;
        } else if (v == w) {
            --m;
        } else {
            out[0] = v;
            out[1] = v ^ w;
            return;
        }
    }
}

// DP for the constrained optimal threshold search tree (after the initial
// L successful "all three are in the T-child" steps).
static const int MAXK = 62;
static int dp_memo[64][64][64];
static signed char dp_choice[64][64][64];
static int dp_C;

static const int INF_COST = 1000000000;

static int tree_dp(int m, int lo, int dep) {
    if (dep > dp_C) return INF_COST;
    int hi = m - 1;
    if (lo > hi) return 0;
    if (lo == hi) {
        int H = lo;
        int pair_max = (H == 1 ? 0 : H - 1);
        return (dep + pair_max <= dp_C) ? 0 : INF_COST;
    }
    int &res = dp_memo[m][lo][dep];
    if (res != -1) return res;
    int best = INF_COST;
    int bests = -1;
    int cnt = hi - lo + 1;
    for (int s = lo + 1; s <= m - 1; ++s) {
        int left = tree_dp(s, lo, dep + 1);
        if (left >= INF_COST) continue;
        int right = tree_dp(m, s, dep + 1);
        if (right >= INF_COST) continue;
        int val = cnt + left + right;
        if (val < best) {
            best = val;
            bests = s;
        }
    }
    res = best;
    dp_choice[m][lo][dep] = (signed char)bests;
    return best;
}


// DP for T=0: once x is known, a=msb(x), and H lies in [lo,hi],
// range queries test H <= mid.  Leaf cost is the remaining pair-solving
// cost H - max(a,1).  The cap keeps the total query count bounded.
static int t0_memo[64][64][64];
static signed char t0_choice[64][64][64];
static int t0_C;
static int t0_a;

static int t0_dp(int lo, int hi, int dep) {
    if (dep > t0_C) return INF_COST;
    if (lo == hi) {
        int H = lo;
        int pair_max = H - max(t0_a, 1);
        return (dep + pair_max <= t0_C) ? 0 : INF_COST;
    }
    int &res = t0_memo[lo][hi][dep];
    if (res != -1) return res;
    int best = INF_COST;
    int bestm = -1;
    int cnt = hi - lo + 1;
    for (int mid = lo; mid < hi; ++mid) {
        int left = t0_dp(lo, mid, dep + 1);
        if (left >= INF_COST) continue;
        int right = t0_dp(mid + 1, hi, dep + 1);
        if (right >= INF_COST) continue;
        int val = cnt + left + right;
        if (val < best) {
            best = val;
            bestm = mid;
        }
    }
    res = best;
    t0_choice[lo][hi][dep] = (signed char)bestm;
    return best;
}

static void output_block4_except_T(int64 T) {
    int64 base = (T >> 2) << 2;
    int64 ans[3];
    int idx = 0;
    for (int i = 0; i < 4; ++i) {
        int64 v = base + i;
        if (v != T) ans[idx++] = v;
    }
    print_answer(ans[0], ans[1], ans[2]);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cin >> N;
    if (N == 3) {
        print_answer(1, 2, 3);
        return 0;
    }

    if (N == 4) {
        int64 T = query_range(1, 4);
        if (T == 0) print_answer(1, 2, 3);
        else if (T == 7) print_answer(1, 2, 4);
        else if (T == 6) print_answer(1, 3, 4);
        else if (T == 5) print_answer(2, 3, 4);
        else {
            // Should never happen; still make a robust guess.
            print_answer(1, 2, 3);
        }
        return 0;
    }

    int K = bit_length(N);
    int64 T = query_range(1, N);

    if (T == 0) {
        // Sorted missing values x < y < z satisfy z = x xor y,
        // x < 2^H <= y < z < 2^{H+1}, where H = msb(y)=msb(z).
        // Let a = msb(x) < H.  A suffix [2^L, N] returns nonzero (= x)
        // exactly when a < L <= H.  Try a few small L values first;
        // if one succeeds, x and a are known and H can be binary searched.
        const int T0_Q = 3;
        int probes = min(3, K - 1);
        for (int L = 1; L <= probes; ++L) {
            int64 start = 1LL << L;
            if (start > N) break;
            int64 r = query_range(start, N);
            if (r != 0) {
                int64 x = r;
                int a = 0;
                { int64 tmp = x; while (tmp >>= 1) ++a; }
                t0_a = a;
                t0_C = K + T0_Q - 1 - L;
                memset(t0_memo, -1, sizeof(t0_memo));
                t0_dp(L, K - 1, 0);
                int lo = L, hi = K - 1, dep = 0;
                while (lo < hi) {
                    int mid = (int)t0_choice[lo][hi][dep];
                    int64 l2 = 1LL << lo;
                    int64 r2 = min<int64>(N, (1LL << (mid + 1)) - 1);
                    int64 res = query_range(l2, r2);
                    ++dep;
                    if (res != 0) hi = mid;
                    else lo = mid + 1;
                }
                int H = lo;
                int64 pairv[2];
                solve_pair(1LL << H, H, x, pairv);
                print_answer(x, pairv[0], pairv[1]);
                return 0;
            }
        }
        // The first non-empty power-of-two block found from the top is
        // block H, containing y and z, and its xor is x.
        int H = -1;
        int64 x = 0;
        for (int m = K - 1; m >= probes + 1; --m) {
            int64 base = 1LL << m;
            if (base > N) continue;
            int64 r = query_range(base, min<int64>(N, (base << 1) - 1));
            if (r != 0) {
                H = m;
                x = r;
                break;
            }
        }
        int64 pairv[2];
        int64 pbase = 1LL << H;
        solve_pair(pbase, H, x, pairv);
        print_answer(x, pairv[0], pairv[1]);
        return 0;
    }

    // T != 0. Querying any interval gives T iff all three missing values
    // lie in it, 0 iff it contains none, and otherwise a proper subset xor.
    const int L = 3;
    int m = K;
    int shared = 0;
    while (shared < L && m > 2) {
        int s = m - 1;
        int64 base = (T >> s) << s;
        int64 r = query_range(base, base + (1LL << s) - 1);
        ++shared;
        if (r == T) {
            m = s;
            if (m == 2) {
                output_block4_except_T(T);
                return 0;
            }
            continue;
        }
        // Split at H = s. B_s(T) is the child of the minimal block that
        // contains T, hence it contains exactly one missing value = r.
        int H = s;
        int64 singleton = r;
        int64 pxor = T ^ r;
        int64 parent_base = (T >> (H + 1)) << (H + 1);
        int64 pbase = parent_base;
        if (((T >> H) & 1LL) == 0) pbase += (1LL << H);
        int64 pairv[2];
        solve_pair(pbase, H, pxor, pairv);
        print_answer(singleton, pairv[0], pairv[1]);
        return 0;
    }

    if (m == 2) {
        output_block4_except_T(T);
        return 0;
    }

    // T-guided constrained optimal search for H in [1, m-1].
    int M = m - 1;
    dp_C = M + 2; // worst-case extra over the straightforward K queries
    memset(dp_memo, -1, sizeof(dp_memo));
    tree_dp(m, 1, 0);

    int64 stored[64];
    for (int i = 0; i < 64; ++i) stored[i] = -1;

    int lo = 1;
    int dep = 0;
    while (lo != m - 1) {
        int s = (int)dp_choice[m][lo][dep];
        int64 base = (T >> s) << s;
        int64 r = query_range(base, base + (1LL << s) - 1);
        stored[s] = r;
        ++dep;
        if (r == T) {
            m = s;
        } else {
            lo = s;
        }
    }
    int H = m - 1;
    if (H == 1) {
        output_block4_except_T(T);
        return 0;
    }
    int64 r = stored[H];
    if (r == -1) {
        int64 base = (T >> H) << H;
        r = query_range(base, base + (1LL << H) - 1);
    }
    int64 singleton = r;
    int64 pxor = T ^ r;
    int64 parent_base = (T >> (H + 1)) << (H + 1);
    int64 pbase = parent_base;
    if (((T >> H) & 1LL) == 0) pbase += (1LL << H);
    int64 pairv[2];
    solve_pair(pbase, H, pxor, pairv);
    print_answer(singleton, pairv[0], pairv[1]);
    return 0;
}

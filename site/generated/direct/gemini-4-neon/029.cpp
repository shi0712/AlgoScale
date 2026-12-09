#include <algorithm>
#include <cstdint>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;

static constexpr uint32_t MOD = 1000000007;
static constexpr int MAXN = 2005;

uint32_t fact[MAXN], inv_fact[MAXN];

uint64_t mod_pow(uint64_t base, uint64_t exp) {
    uint64_t res = 1;
    base %= MOD;
    while (exp > 0) {
        if (exp & 1) res = res * base % MOD;
        base = base * base % MOD;
        exp >>= 1;
    }
    return res;
}

void init_factorials() {
    fact[0] = 1;
    for (int i = 1; i < MAXN; ++i) {
        fact[i] = (uint32_t)((uint64_t)fact[i - 1] * i % MOD);
    }
    inv_fact[MAXN - 1] = (uint32_t)mod_pow(fact[MAXN - 1], MOD - 2);
    for (int i = MAXN - 1; i > 0; --i) {
        inv_fact[i - 1] = (uint32_t)((uint64_t)inv_fact[i] * i % MOD);
    }
}

struct Mat {
    uint32_t m[3][3];
};

inline void mul(Mat& out, const Mat& A, const Mat& B) {
    for (int i = 0; i < 3; ++i) {
        uint64_t a0 = A.m[i][0];
        uint64_t a1 = A.m[i][1];
        uint64_t a2 = A.m[i][2];
        out.m[i][0] = (uint32_t)((a0 * B.m[0][0] + a1 * B.m[1][0] + a2 * B.m[2][0]) % MOD);
        out.m[i][1] = (uint32_t)((a0 * B.m[0][1] + a1 * B.m[1][1] + a2 * B.m[2][1]) % MOD);
        out.m[i][2] = (uint32_t)((a0 * B.m[0][2] + a1 * B.m[1][2] + a2 * B.m[2][2]) % MOD);
    }
}

inline void build_leaf(Mat& res, int l, int r, const uint32_t* w0, const uint32_t* w1) {
    uint32_t a = w0[l], b = w1[l];
    res.m[0][0] = a; res.m[0][1] = 0; res.m[0][2] = b;
    res.m[1][0] = a; res.m[1][1] = 0; res.m[1][2] = 0;
    res.m[2][0] = 0; res.m[2][1] = a; res.m[2][2] = 0;
    for (int i = l + 1; i < r; ++i) {
        uint64_t x0 = w0[i], x1 = w1[i];
        for (int c = 0; c < 3; ++c) {
            uint64_t r0 = res.m[0][c];
            uint64_t r1 = res.m[1][c];
            uint64_t r2 = res.m[2][c];
            uint64_t nr1 = (x0 * r0) % MOD;
            uint64_t nr2 = (x0 * r1) % MOD;
            uint64_t nr0 = (nr1 + x1 * r2) % MOD;
            res.m[0][c] = (uint32_t)nr0;
            res.m[1][c] = (uint32_t)nr1;
            res.m[2][c] = (uint32_t)nr2;
        }
    }
}

void solve() {
    int n;
    cin >> n;
    vector<int> l(n), r(n), L(n);
    for (int i = 0; i < n; ++i) cin >> l[i];
    for (int i = 0; i < n; ++i) cin >> r[i];

    uint64_t N_total = 1;
    int max_r = 0;
    for (int i = 0; i < n; ++i) {
        L[i] = r[i] - l[i] + 1;
        N_total = N_total * (uint32_t)L[i] % MOD;
        if (r[i] > max_r) max_r = r[i];
    }

    int Lmin = 0;
    for (int i = 0; i < n; ++i) {
        if (i + 1 < n) Lmin = max(Lmin, min(l[i], l[i + 1]));
        if (i + 2 < n) Lmin = max(Lmin, min(l[i], l[i + 2]));
    }

    vector<int> c;
    c.reserve(2 * n);
    for (int i = 0; i < n; ++i) {
        c.push_back(l[i]);
        c.push_back(r[i] + 1);
    }
    sort(c.begin(), c.end());
    c.erase(unique(c.begin(), c.end()), c.end());

    int m = (int)c.size() - 1;
    int k_start = (int)(lower_bound(c.begin(), c.end(), Lmin) - c.begin());
    int K = m - k_start;

    vector<int> p_idx(n), q_idx(n);
    vector<vector<pair<int, int>>> events(K);
    int cur_active = 0;
    for (int i = 0; i < n; ++i) {
        p_idx[i] = (int)(lower_bound(c.begin(), c.end(), l[i]) - c.begin());
        q_idx[i] = (int)(lower_bound(c.begin(), c.end(), r[i] + 1) - c.begin());
        if (p_idx[i] <= k_start && q_idx[i] > k_start) {
            ++cur_active;
        }
        if (p_idx[i] > k_start && p_idx[i] < m) {
            events[p_idx[i] - k_start].push_back({i, 1});
        }
        if (q_idx[i] > k_start && q_idx[i] < m) {
            events[q_idx[i] - k_start].push_back({i, 0});
        }
    }

    vector<int> d(K);
    d[0] = cur_active;
    int max_d = d[0];
    for (int j = 1; j < K; ++j) {
        for (const auto& ev : events[j]) {
            cur_active += (ev.second == 1 ? 1 : -1);
        }
        d[j] = cur_active;
        if (d[j] > max_d) max_d = d[j];
    }

    vector<int> offset(K + 1, 0);
    for (int j = 0; j < K; ++j) {
        offset[j + 1] = offset[j] + d[j] + 1;
    }
    vector<uint32_t> val(offset[K], 0);

    vector<int> first_j(max_d + 1, -1), last_j(max_d + 1, -1);
    {
        int cur_max = -1;
        for (int j = 0; j < K; ++j) {
            while (cur_max < d[j]) {
                first_j[++cur_max] = j;
            }
        }
        cur_max = -1;
        for (int j = K - 1; j >= 0; --j) {
            while (cur_max < d[j]) {
                last_j[++cur_max] = j;
            }
        }
    }

    int nb = (n + 3) >> 2;
    int sz = 1;
    while (sz < nb) sz <<= 1;

    Mat ID{};
    ID.m[0][0] = ID.m[1][1] = ID.m[2][2] = 1;
    vector<Mat> tree(2 * sz, ID);

    vector<uint32_t> w0(n), w1(n);
    vector<int> dirty_stamp(nb, 0);
    vector<int> dirty_list;
    dirty_list.reserve(nb);
    int stamp = 0;

    uint32_t v2[3] = {0, 0, 0};
    uint32_t u3[3] = {0, 0, 0};
    bool dirty_v2 = true, dirty_u3 = true;

    auto update_block = [&](int b) {
        int l_i = b << 2;
        int r_i = min(n, l_i + 4);
        int pos = sz + b;
        build_leaf(tree[pos], l_i, r_i, w0.data(), w1.data());
        if (sz <= 2) return;
        int p = pos >> 1;
        while (p >= 4) {
            mul(tree[p], tree[(p << 1) | 1], tree[p << 1]);
            p >>= 1;
        }
        if (p == 2) dirty_v2 = true;
        else dirty_u3 = true;
    };

    auto query = [&]() -> uint32_t {
        if (sz == 1) {
            return (uint32_t)(((uint64_t)tree[1].m[0][0] + tree[1].m[0][1] + tree[1].m[0][2]) % MOD);
        }
        if (sz == 2) {
            uint64_t x0 = ((uint64_t)tree[2].m[0][0] + tree[2].m[0][1] + tree[2].m[0][2]) % MOD;
            uint64_t x1 = ((uint64_t)tree[2].m[1][0] + tree[2].m[1][1] + tree[2].m[1][2]) % MOD;
            uint64_t x2 = ((uint64_t)tree[2].m[2][0] + tree[2].m[2][1] + tree[2].m[2][2]) % MOD;
            return (uint32_t)((tree[3].m[0][0] * x0 + tree[3].m[0][1] * x1 + tree[3].m[0][2] * x2) % MOD);
        }
        if (dirty_v2) {
            uint64_t t0 = ((uint64_t)tree[4].m[0][0] + tree[4].m[0][1] + tree[4].m[0][2]) % MOD;
            uint64_t t1 = ((uint64_t)tree[4].m[1][0] + tree[4].m[1][1] + tree[4].m[1][2]) % MOD;
            uint64_t t2 = ((uint64_t)tree[4].m[2][0] + tree[4].m[2][1] + tree[4].m[2][2]) % MOD;
            for (int row = 0; row < 3; ++row) {
                v2[row] = (uint32_t)((tree[5].m[row][0] * t0 + tree[5].m[row][1] * t1 + tree[5].m[row][2] * t2) % MOD);
            }
            dirty_v2 = false;
        }
        if (dirty_u3) {
            uint64_t r0 = tree[7].m[0][0];
            uint64_t r1 = tree[7].m[0][1];
            uint64_t r2 = tree[7].m[0][2];
            for (int col = 0; col < 3; ++col) {
                u3[col] = (uint32_t)((r0 * tree[6].m[0][col] + r1 * tree[6].m[1][col] + r2 * tree[6].m[2][col]) % MOD);
            }
            dirty_u3 = false;
        }
        return (uint32_t)(((uint64_t)u3[0] * v2[0] + (uint64_t)u3[1] * v2[1] + (uint64_t)u3[2] * v2[2]) % MOD);
    };

    for (int t = 0; t <= max_d; ++t) {
        int fj = first_j[t];
        int lj = last_j[t];
        if (fj == -1) continue;
        int k0 = k_start + fj;

        for (int i = 0; i < n; ++i) {
            if (q_idx[i] <= k0) {
                w0[i] = (uint32_t)L[i];
                w1[i] = 0;
            } else if (p_idx[i] <= k0) {
                int64_t x0 = (int64_t)t - l[i];
                if (x0 < 0) x0 += MOD;
                int64_t x1 = (int64_t)r[i] + 1 - t;
                if (x1 < 0) x1 += MOD;
                w0[i] = (uint32_t)x0;
                w1[i] = (uint32_t)x1;
            } else {
                w0[i] = 0;
                w1[i] = (uint32_t)L[i];
            }
        }

        for (int b = 0; b < nb; ++b) {
            int l_i = b << 2;
            int r_i = min(n, l_i + 4);
            build_leaf(tree[sz + b], l_i, r_i, w0.data(), w1.data());
        }
        if (sz >= 4) {
            for (int p = sz - 1; p >= 4; --p) {
                mul(tree[p], tree[(p << 1) | 1], tree[p << 1]);
            }
            dirty_v2 = true;
            dirty_u3 = true;
        }

        val[offset[fj] + t] = query();

        for (int j = fj + 1; j <= lj; ++j) {
            ++stamp;
            dirty_list.clear();
            for (const auto& ev : events[j]) {
                int idx = ev.first;
                if (ev.second == 1) {
                    int64_t x0 = (int64_t)t - l[idx];
                    if (x0 < 0) x0 += MOD;
                    int64_t x1 = (int64_t)r[idx] + 1 - t;
                    if (x1 < 0) x1 += MOD;
                    w0[idx] = (uint32_t)x0;
                    w1[idx] = (uint32_t)x1;
                } else {
                    w0[idx] = (uint32_t)L[idx];
                    w1[idx] = 0;
                }
                int b = idx >> 2;
                if (dirty_stamp[b] != stamp) {
                    dirty_stamp[b] = stamp;
                    dirty_list.push_back(b);
                }
            }
            for (int b : dirty_list) {
                update_block(b);
            }
            if (t <= d[j]) {
                val[offset[j] + t] = query();
            }
        }
    }

    vector<uint32_t> H(max_d + 2), pref(max_d + 2), suff(max_d + 2);

    auto eval_H = [&](int X, int D) -> uint32_t {
        if (X <= D) return H[X];
        pref[0] = 1;
        for (int i = 0; i < D; ++i) {
            pref[i + 1] = (uint32_t)((uint64_t)pref[i] * (uint32_t)(X - i) % MOD);
        }
        suff[D] = 1;
        for (int i = D; i > 0; --i) {
            suff[i - 1] = (uint32_t)((uint64_t)suff[i] * (uint32_t)(X - i) % MOD);
        }
        uint64_t res = 0;
        for (int i = 0; i <= D; ++i) {
            uint64_t term = (uint64_t)H[i] * pref[i] % MOD;
            term = term * suff[i] % MOD;
            term = term * inv_fact[i] % MOD;
            term = term * inv_fact[D - i] % MOD;
            if ((D - i) & 1) {
                res += MOD - term;
            } else {
                res += term;
            }
        }
        return (uint32_t)(res % MOD);
    };

    uint64_t sum_F = 0;
    for (int j = 0; j < K; ++j) {
        int D = d[j] + 1;
        H[0] = 0;
        int base = offset[j];
        for (int i = 0; i < D; ++i) {
            uint32_t s = H[i] + val[base + i];
            if (s >= MOD) s -= MOD;
            H[i + 1] = s;
        }
        int A = c[k_start + j];
        int B = c[k_start + j + 1];
        uint32_t hb = eval_H(B, D);
        uint32_t ha = eval_H(A, D);
        uint32_t seg = (hb >= ha) ? (hb - ha) : (hb + MOD - ha);
        sum_F += seg;
        if (sum_F >= MOD) sum_F -= MOD;
    }

    uint64_t total = N_total * (uint64_t)max_r % MOD;
    uint64_t ans = (total + MOD - sum_F) % MOD;
    cout << ans << '\n';
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    init_factorials();

    int T;
    if (cin >> T) {
        while (T--) {
            solve();
        }
    }
    return 0;
}

#include <bits/stdc++.h>
using namespace std;

static constexpr int MOD = 998244353;
static constexpr int G = 3;

static int mod_pow(int a, long long e) {
    long long r = 1, x = a;
    while (e) {
        if (e & 1) r = r * x % MOD;
        x = x * x % MOD;
        e >>= 1;
    }
    return (int)r;
}

static inline void trim_poly(vector<int>& v) {
    while (v.size() > 1 && v.back() == 0) v.pop_back();
}

struct Child {
    int al, ar, bl, br;
};

class Solver {
public:
    int n;
    long long K;
    vector<long long> a, b;

    // 0 = rook polynomial of forbidden graph (xor < K)
    // 1 = matching polynomial of allowed graph (xor >= K)
    static constexpr int R = 0;
    static constexpr int M = 1;

    vector<int> fact, invfact, inv;

    int maxL = 1, maxLg = 0;
    vector<vector<int>> stageRoots;
    vector<vector<int>> revCache;
    vector<int> invnCache;
    vector<vector<int>> kernelPos, kernelNeg;

    Solver(int n_, long long K_, vector<long long> a_, vector<long long> b_)
        : n(n_), K(K_), a(move(a_)), b(move(b_)) {
        sort(a.begin(), a.end());
        sort(b.begin(), b.end());

        fact.resize(n + 1);
        invfact.resize(n + 1);
        inv.resize(n + 1);
        fact[0] = 1;
        for (int i = 1; i <= n; ++i) fact[i] = 1LL * fact[i - 1] * i % MOD;
        invfact[n] = mod_pow(fact[n], MOD - 2);
        for (int i = n; i >= 1; --i) invfact[i - 1] = 1LL * invfact[i] * i % MOD;
        inv[1] = 1;
        for (int i = 2; i <= n; ++i)
            inv[i] = MOD - 1LL * (MOD / i) * inv[MOD % i] % MOD;

        while (maxL < 2 * n + 1) maxL <<= 1;
        maxLg = 31 - __builtin_clz((unsigned)maxL);

        stageRoots.resize(maxLg + 1);
        for (int lg = 1; lg <= maxLg; ++lg) {
            int len = 1 << lg;
            int w = mod_pow(G, (MOD - 1) / len);
            stageRoots[lg].resize(len / 2);
            stageRoots[lg][0] = 1;
            for (int i = 1; i < len / 2; ++i)
                stageRoots[lg][i] = 1LL * stageRoots[lg][i - 1] * w % MOD;
        }

        revCache.resize(maxLg + 1);
        invnCache.assign(maxLg + 1, 0);
        kernelPos.resize(maxLg + 1);
        kernelNeg.resize(maxLg + 1);
    }

    vector<int> complete_poly(int p, int q, int scalar = 1) {
        int d = min(p, q);
        vector<int> res(d + 1);
        scalar %= MOD;
        if (scalar < 0) scalar += MOD;
        res[0] = scalar;
        for (int x = 1; x <= d; ++x) {
            long long v = 1LL * res[x - 1] * (p - x + 1) % MOD;
            v = v * (q - x + 1) % MOD;
            v = v * inv[x] % MOD;
            res[x] = (int)v;
        }
        return res;
    }

    void ensure_rev(int L) {
        int lg = __builtin_ctz((unsigned)L);
        if (!revCache[lg].empty()) return;
        vector<int>& rev = revCache[lg];
        rev.assign(L, 0);
        for (int i = 1; i < L; ++i)
            rev[i] = (rev[i >> 1] >> 1) | ((i & 1) << (lg - 1));
    }

    void ntt(vector<int>& a) {
        int L = (int)a.size();
        if (L == 1) return;
        ensure_rev(L);
        const vector<int>& rev = revCache[__builtin_ctz((unsigned)L)];

        for (int i = 1, j = 0; i < L; ++i) {
            int bit = L >> 1;
            for (; j & bit; bit >>= 1) j ^= bit;
            j ^= bit;
            if (i < j) swap(a[i], a[j]);
        }

        for (int len = 2, lg = 1; len <= L; len <<= 1, ++lg) {
            int half = len >> 1;
            const vector<int>& roots = stageRoots[lg];
            for (int i = 0; i < L; i += len) {
                for (int j = 0; j < half; ++j) {
                    int u = a[i + j];
                    int v = 1LL * a[i + j + half] * roots[j] % MOD;
                    int x = u + v;
                    if (x >= MOD) x -= MOD;
                    int y = u - v;
                    if (y < 0) y += MOD;
                    a[i + j] = x;
                    a[i + j + half] = y;
                }
            }
        }
    }

    void inverse_ntt(vector<int>& a) {
        int L = (int)a.size();
        if (L == 1) return;
        reverse(a.begin() + 1, a.end());
        ntt(a);
        int lg = __builtin_ctz((unsigned)L);
        if (invnCache[lg] == 0) invnCache[lg] = mod_pow(L, MOD - 2);
        int z = invnCache[lg];
        for (int& x : a) x = 1LL * x * z % MOD;
    }

    vector<int> multiply(const vector<int>& A, const vector<int>& B) {
        if (A.size() == 1 || B.size() == 1) {
            if (A.size() == 1) {
                vector<int> res = B;
                if (A[0] != 1) {
                    for (int& x : res) x = 1LL * x * A[0] % MOD;
                }
                trim_poly(res);
                return res;
            } else {
                vector<int> res = A;
                if (B[0] != 1) {
                    for (int& x : res) x = 1LL * x * B[0] % MOD;
                }
                trim_poly(res);
                return res;
            }
        }

        int full = (int)A.size() + (int)B.size() - 1;
        long long ops = 1LL * A.size() * B.size();

        if (ops <= 500000) {
            vector<int> res(full, 0);
            for (int i = 0; i < (int)A.size(); ++i) {
                long long ai = A[i];
                for (int j = 0; j < (int)B.size(); ++j) {
                    int& dst = res[i + j];
                    dst += ai * B[j] % MOD;
                    if (dst >= MOD) dst -= MOD;
                }
            }
            trim_poly(res);
            return res;
        }

        int L = 1;
        while (L < full) L <<= 1;
        vector<int> fa(A.begin(), A.end()), fb(B.begin(), B.end());
        fa.resize(L, 0);
        fb.resize(L, 0);
        ntt(fa);
        ntt(fb);
        for (int i = 0; i < L; ++i) fa[i] = 1LL * fa[i] * fb[i] % MOD;
        inverse_ntt(fa);
        fa.resize(full);
        trim_poly(fa);
        return fa;
    }

    const vector<int>& get_kernel(int L, bool negative) {
        int lg = __builtin_ctz((unsigned)L);
        vector<int>& cache = negative ? kernelNeg[lg] : kernelPos[lg];
        if (!cache.empty()) return cache;

        cache.assign(L, 0);
        int lim = min(n, L / 2 - 1);
        for (int i = 0; i <= lim; ++i) {
            int v = invfact[i];
            if (negative && (i & 1)) v = MOD - v;
            cache[i] = v;
        }
        ntt(cache);
        return cache;
    }

    // Convert between the rook polynomial of xor<K and the matching
    // polynomial of xor>=K, on vertex sets of sizes p and q.
    vector<int> convert_poly(vector<int> poly, int from, int to, int p, int q) {
        bool rToM = (from == R);
        int D = min(p, q);

        if (poly.size() > D + 1) poly.resize(D + 1);
        trim_poly(poly);

        if (poly.size() == 1) {
            return complete_poly(p, q, poly[0]);
        }

        int d = (int)poly.size() - 1;
        bool direct = (D <= 64) || (1LL * (d + 1) * (D + 1) <= 500000);
        vector<int> res(D + 1);

        if (direct) {
            vector<int> u(d + 1);
            for (int i = 0; i <= d; ++i) {
                long long v = 1LL * poly[i] * fact[p - i] % MOD;
                v = v * fact[q - i] % MOD;
                if (rToM && (i & 1)) v = MOD - v;
                u[i] = (int)v;
            }

            for (int x = 0; x <= D; ++x) {
                int lim = min(d, x);
                int sum = 0;
                for (int j = 0; j <= lim; ++j) {
                    int kernel;
                    if (rToM) {
                        kernel = invfact[x - j];
                    } else {
                        kernel = invfact[x - j];
                        if ((x - j) & 1) kernel = MOD - kernel;
                    }
                    sum += 1LL * u[j] * kernel % MOD;
                    if (sum >= MOD) sum -= MOD;
                }
                long long v = 1LL * sum * invfact[p - x] % MOD;
                v = v * invfact[q - x] % MOD;
                if (!rToM && (x & 1)) v = MOD - v;
                res[x] = (int)v;
            }
        } else {
            int L = 1;
            while (L < 2 * D + 1) L <<= 1;

            vector<int> fa(L, 0);
            for (int i = 0; i <= d; ++i) {
                long long v = 1LL * poly[i] * fact[p - i] % MOD;
                v = v * fact[q - i] % MOD;
                if (rToM && (i & 1)) v = MOD - v;
                fa[i] = (int)v;
            }
            ntt(fa);
            const vector<int>& kernel = get_kernel(L, !rToM);
            for (int i = 0; i < L; ++i) fa[i] = 1LL * fa[i] * kernel[i] % MOD;
            inverse_ntt(fa);

            for (int x = 0; x <= D; ++x) {
                long long v = 1LL * fa[x] * invfact[p - x] % MOD;
                v = v * invfact[q - x] % MOD;
                if (!rToM && (x & 1)) v = MOD - v;
                res[x] = (int)v;
            }
        }

        trim_poly(res);
        return res;
    }

    // Add r universal left vertices and s universal right vertices.
    vector<int> add_universal(vector<int> poly, int p, int q, int r, int s) {
        for (int z = 0; z < r; ++z) {
            int nd = min(p + 1, q);
            vector<int> np(nd + 1, 0);
            for (int x = 0; x <= nd; ++x) {
                int v = (x < (int)poly.size() ? poly[x] : 0);
                if (x > 0 && x - 1 < (int)poly.size()) {
                    v += 1LL * (q - x + 1) * poly[x - 1] % MOD;
                    if (v >= MOD) v -= MOD;
                }
                np[x] = v;
            }
            ++p;
            poly.swap(np);
            trim_poly(poly);
        }

        for (int z = 0; z < s; ++z) {
            int nd = min(p, q + 1);
            vector<int> np(nd + 1, 0);
            for (int x = 0; x <= nd; ++x) {
                int v = (x < (int)poly.size() ? poly[x] : 0);
                if (x > 0 && x - 1 < (int)poly.size()) {
                    v += 1LL * (p - x + 1) * poly[x - 1] % MOD;
                    if (v >= MOD) v -= MOD;
                }
                np[x] = v;
            }
            ++q;
            poly.swap(np);
            trim_poly(poly);
        }
        return poly;
    }

    // baseD is the requested-type polynomial on the base child.
    // The remaining rt+st vertices form the tiny easy graph with polynomial e.
    vector<int> combine_small(const vector<int>& baseD,
                              int pb, int qb,
                              int rt, int st,
                              const vector<int>& e,
                              int p, int q) {
        int D = min(p, q);
        vector<int> res(D + 1, 0);

        for (int j = 0; j < (int)e.size(); ++j) {
            if (e[j] == 0 || j > rt || j > st) continue;
            vector<int> u = add_universal(baseD, pb, qb, rt - j, st - j);
            int coeff = e[j];
            if (j & 1) coeff = MOD - coeff;

            for (int i = 0; i < (int)u.size() && i + j <= D; ++i) {
                int term = 1LL * coeff * u[i] % MOD;
                int& dst = res[i + j];
                dst += term;
                if (dst >= MOD) dst -= MOD;
            }
        }
        trim_poly(res);
        return res;
    }

    vector<int> solve(int bit, int al, int ar, int bl, int br, int type) {
        while (true) {
            int p = ar - al;
            int q = br - bl;
            if (p == 0 || q == 0) return {1};

            // With one vertex on one side, only sizes 0 and 1 are possible.
            if (p == 1 || q == 1) {
                int cnt = 0;
                if (p == 1) {
                    long long av = a[al];
                    for (int j = bl; j < br; ++j) {
                        long long x = av ^ b[j];
                        if ((type == M && x >= K) || (type == R && x < K)) ++cnt;
                    }
                } else {
                    long long bv = b[bl];
                    for (int i = al; i < ar; ++i) {
                        long long x = a[i] ^ bv;
                        if ((type == M && x >= K) || (type == R && x < K)) ++cnt;
                    }
                }
                if (cnt == 0) return {1};
                return {1, cnt};
            }

            if (bit < 0) {
                if (type == M) return complete_poly(p, q);
                return {1};
            }

            int sa = al;
            while (sa < ar && (((a[sa] >> bit) & 1LL) == 0)) ++sa;
            int sb = bl;
            while (sb < br && (((b[sb] >> bit) & 1LL) == 0)) ++sb;

            int easyType = (((K >> bit) & 1LL) ? M : R);

            Child ch[2];
            if (easyType == M) {
                // Cross pairs; same-bit pairs have no allowed edges.
                ch[0] = {al, sa, sb, br};
                ch[1] = {sa, ar, bl, sb};
            } else {
                // Same-bit pairs; cross pairs have no forbidden edges.
                ch[0] = {al, sa, bl, sb};
                ch[1] = {sa, ar, sb, br};
            }

            bool active[2];
            active[0] = (ch[0].al < ch[0].ar && ch[0].bl < ch[0].br);
            active[1] = (ch[1].al < ch[1].ar && ch[1].bl < ch[1].br);
            int ac = (int)active[0] + (int)active[1];

            if (ac == 0) {
                if (type == easyType) return {1};
                return complete_poly(p, q);
            }

            if (type == easyType) {
                if (ac == 1) {
                    Child c = active[0] ? ch[0] : ch[1];
                    al = c.al; ar = c.ar; bl = c.bl; br = c.br;
                    --bit;
                    continue;
                }
                vector<int> x = solve(bit - 1, ch[0].al, ch[0].ar,
                                      ch[0].bl, ch[0].br, easyType);
                vector<int> y = solve(bit - 1, ch[1].al, ch[1].ar,
                                      ch[1].bl, ch[1].br, easyType);
                return multiply(x, y);
            }

            // Requested type is the complement of the easy type.
            int baseIdx;
            if (ac == 1) {
                baseIdx = active[0] ? 0 : 1;
            } else {
                int s0 = (ch[0].ar - ch[0].al) + (ch[0].br - ch[0].bl);
                int s1 = (ch[1].ar - ch[1].al) + (ch[1].br - ch[1].bl);
                baseIdx = (s0 >= s1 ? 0 : 1);
            }

            Child base = ch[baseIdx];
            int pb = base.ar - base.al;
            int qb = base.br - base.bl;
            int rt = p - pb;
            int st = q - qb;

            if (rt + st == 0) {
                al = base.al; ar = base.ar; bl = base.bl; br = base.br;
                --bit;
                continue;
            }

            bool haveTiny = false;
            vector<int> tinyEasy;

            if (ac == 1) {
                tinyEasy = {1};
                haveTiny = true;
            } else if (rt + st <= 32) {
                int ti = 1 - baseIdx;
                tinyEasy = solve(bit - 1, ch[ti].al, ch[ti].ar,
                                 ch[ti].bl, ch[ti].br, easyType);
                haveTiny = true;
            }

            if (haveTiny) {
                long long estimate = 0;
                int D = min(p, q);
                for (int j = 0; j < (int)tinyEasy.size(); ++j) {
                    if (tinyEasy[j] == 0 || j > rt || j > st) continue;
                    estimate += 1LL * ((rt - j) + (st - j)) * (D + 1);
                }

                if (estimate <= 4000000) {
                    vector<int> baseD = solve(bit - 1, base.al, base.ar,
                                              base.bl, base.br, type);
                    return combine_small(baseD, pb, qb, rt, st, tinyEasy, p, q);
                }
            }

            // General fallback: build the easy polynomial, then complement it.
            vector<int> baseEasy = solve(bit - 1, base.al, base.ar,
                                         base.bl, base.br, easyType);
            vector<int> easy;
            if (ac == 1) {
                easy = move(baseEasy);
            } else {
                if (!haveTiny) {
                    int ti = 1 - baseIdx;
                    tinyEasy = solve(bit - 1, ch[ti].al, ch[ti].ar,
                                     ch[ti].bl, ch[ti].br, easyType);
                }
                easy = multiply(baseEasy, tinyEasy);
            }

            return convert_poly(move(easy), easyType, type, p, q);
        }
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    long long k;
    if (!(cin >> n >> k)) return 0;

    vector<long long> a(n), b(n);
    for (auto& x : a) cin >> x;
    for (auto& x : b) cin >> x;

    Solver solver(n, k, move(a), move(b));

    vector<int> ans;
    if (k == 0) {
        ans = solver.complete_poly(n, n);
    } else {
        ans = solver.solve(59, 0, n, 0, n, Solver::M);
    }

    if ((int)ans.size() < n + 1) ans.resize(n + 1, 0);
    for (int i = 1; i <= n; ++i) {
        if (i > 1) cout << ' ';
        cout << ans[i];
    }
    cout << '\n';
    return 0;
}

#include <bits/stdc++.h>
using namespace std;

const int MOD = 998244353;

int modpow(int a, long long e) {
    long long r = 1;
    long long x = a;
    while (e) {
        if (e & 1) r = r * x % MOD;
        x = x * x % MOD;
        e >>= 1;
    }
    return (int)r;
}

// NTT implementation with reusable bit-reversal and root tables.
void ntt(vector<int>& a) {
    int n = (int)a.size();
    static vector<int> rev;
    static vector<int> roots{0, 1};

    if ((int)rev.size() != n) {
        int lg = __builtin_ctz((unsigned)n);
        rev.assign(n, 0);
        for (int i = 1; i < n; ++i) {
            rev[i] = (rev[i >> 1] >> 1) | ((i & 1) << (lg - 1));
        }
    }

    if ((int)roots.size() < n) {
        int k = __builtin_ctz((unsigned)roots.size());
        roots.resize(n);
        while ((1 << k) < n) {
            int e = modpow(3, (MOD - 1) >> (k + 1));
            for (int i = 1 << (k - 1); i < (1 << k); ++i) {
                roots[2 * i] = roots[i];
                roots[2 * i + 1] = 1LL * roots[i] * e % MOD;
            }
            ++k;
        }
    }

    for (int i = 0; i < n; ++i) {
        if (i < rev[i]) swap(a[i], a[rev[i]]);
    }

    for (int len = 1; len < n; len <<= 1) {
        for (int i = 0; i < n; i += 2 * len) {
            for (int j = 0; j < len; ++j) {
                int u = a[i + j];
                int v = 1LL * a[i + j + len] * roots[len + j] % MOD;
                int x = u + v;
                if (x >= MOD) x -= MOD;
                int y = u - v;
                if (y < 0) y += MOD;
                a[i + j] = x;
                a[i + j + len] = y;
            }
        }
    }
}

void inverseNtt(vector<int>& a) {
    reverse(a.begin() + 1, a.end());
    ntt(a);
    int invn = modpow((int)a.size(), MOD - 2);
    for (int& x : a) x = 1LL * x * invn % MOD;
}

struct Poly {
    vector<int> c;
    bool ones = false; // whether c = 1 + x + ... + x^deg
};

Poly makeOnes(int deg) {
    Poly p;
    p.c.assign(deg + 1, 1);
    p.ones = true;
    return p;
}

void trimPoly(Poly& p) {
    while (p.c.size() > 1 && p.c.back() == 0) p.c.pop_back();
    if (p.c.size() == 1) p.ones = true;
}

Poly multiplyByOnes(const Poly& p, int deg, int L) {
    if (deg == 0) return p;

    int len = min(L + 1, (int)p.c.size() + deg);
    Poly res;
    res.c.resize(len);
    res.ones = false;

    int window = 0;
    for (int k = 0; k < len; ++k) {
        if (k < (int)p.c.size()) {
            window += p.c[k];
            if (window >= MOD) window -= MOD;
        }
        if (k - deg - 1 >= 0) {
            window -= p.c[k - deg - 1];
            if (window < 0) window += MOD;
        }
        res.c[k] = window;
    }

    trimPoly(res);
    return res;
}

Poly multiply(const Poly& A, const Poly& B, int L) {
    if (A.c.size() == 1) return B;
    if (B.c.size() == 1) return A;

    if (A.ones && B.ones) {
        int da = (int)A.c.size() - 1;
        int db = (int)B.c.size() - 1;
        int len = min(L + 1, da + db + 1);

        Poly res;
        res.c.assign(len, 0);
        res.ones = false;

        for (int k = 0; k < len; ++k) {
            int lo = max(0, k - db);
            int hi = min(da, k);
            if (lo <= hi) res.c[k] = hi - lo + 1;
        }
        trimPoly(res);
        return res;
    }

    if (A.ones) return multiplyByOnes(B, (int)A.c.size() - 1, L);
    if (B.ones) return multiplyByOnes(A, (int)B.c.size() - 1, L);

    int need = min(L + 1, (int)A.c.size() + (int)B.c.size() - 1);
    Poly res;
    res.ones = false;

    if (1LL * A.c.size() * B.c.size() <= 16384) {
        res.c.assign(need, 0);
        for (int i = 0; i < (int)A.c.size(); ++i) {
            int lim = min((int)B.c.size(), need - i);
            for (int j = 0; j < lim; ++j) {
                res.c[i + j] =
                    (res.c[i + j] + 1LL * A.c[i] * B.c[j]) % MOD;
            }
        }
    } else {
        int n = 1;
        while (n < (int)A.c.size() + (int)B.c.size() - 1) n <<= 1;

        vector<int> fa(A.c.begin(), A.c.end());
        fa.resize(n);

        if (&A == &B) {
            ntt(fa);
            for (int& x : fa) x = 1LL * x * x % MOD;
            inverseNtt(fa);
        } else {
            vector<int> fb(B.c.begin(), B.c.end());
            fb.resize(n);
            ntt(fa);
            ntt(fb);
            for (int i = 0; i < n; ++i) {
                fa[i] = 1LL * fa[i] * fb[i] % MOD;
            }
            inverseNtt(fa);
        }

        fa.resize(need);
        res.c = move(fa);
    }

    trimPoly(res);
    return res;
}

// Computes (1 + x + ... + x^a)^c modulo x^(L+1).
Poly geomPower(int a, int c, int L) {
    if (c == 1) return makeOnes(a);

    Poly base = makeOnes(a);
    Poly res = makeOnes(0);

    while (c > 0) {
        if (c & 1) res = multiply(res, base, L);
        c >>= 1;
        if (c) base = multiply(base, base, L);
    }
    return res;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    cin >> n;

    vector<int> cnt(n + 1, 0);
    int m = 0;

    for (int i = 0; i < n; ++i) {
        int a;
        cin >> a;
        m += a;
        if (a > 0) ++cnt[a];
    }

    int L = m / 2;
    if (L == 0) {
        cout << 1 << '\n';
        return 0;
    }

    vector<int> inv(L + 1);
    inv[1] = 1;
    for (int i = 2; i <= L; ++i) {
        inv[i] = MOD - 1LL * (MOD / i) * inv[MOD % i] % MOD;
    }

    vector<Poly> polys;
    int largeCount = 0;

    for (int a = 1; a <= n; ++a) {
        if (cnt[a] == 0) continue;
        if (a >= L) {
            // 1 + x + ... + x^a == (1-x)^(-1) mod x^(L+1).
            largeCount += cnt[a];
        } else {
            polys.push_back(geomPower(a, cnt[a], L));
        }
    }

    if (largeCount > 0) {
        Poly p;
        p.c.resize(L + 1);
        p.c[0] = 1;
        for (int r = 1; r <= L; ++r) {
            p.c[r] = 1LL * p.c[r - 1] * (largeCount + r - 1) % MOD
                     * inv[r] % MOD;
        }
        p.ones = (largeCount == 1);
        polys.push_back(move(p));
    }

    // Huffman-style merging by polynomial size.
    multimap<int, Poly> pq;
    for (Poly& p : polys) {
        pq.emplace((int)p.c.size(), move(p));
    }

    while (pq.size() > 1) {
        auto it = pq.begin();
        Poly a = move(it->second);
        pq.erase(it);

        it = pq.begin();
        Poly b = move(it->second);
        pq.erase(it);

        Poly c = multiply(a, b, L);
        pq.emplace((int)c.c.size(), move(c));
    }

    Poly P = move(pq.begin()->second);
    if ((int)P.c.size() < L + 1) P.c.resize(L + 1, 0);

    vector<int> fact(m + 1), invfact(m + 1);
    fact[0] = 1;
    for (int i = 1; i <= m; ++i) fact[i] = 1LL * fact[i - 1] * i % MOD;

    invfact[m] = modpow(fact[m], MOD - 2);
    for (int i = m; i >= 1; --i) {
        invfact[i - 1] = 1LL * invfact[i] * i % MOD;
    }

    auto binom = [&](int N, int R) -> int {
        if (R < 0 || R > N) return 0;
        return 1LL * fact[N] * invfact[R] % MOD * invfact[N - R] % MOD;
    };

    long long answer = 0;
    for (int r = 0; r <= L; ++r) {
        int f = binom(m, r);
        if (r > 0) {
            f -= binom(m, r - 1);
            if (f < 0) f += MOD;
        }

        int k = P.c[r];
        if (r > 0) {
            k -= P.c[r - 1];
            if (k < 0) k += MOD;
        }

        answer = (answer + 1LL * f * k) % MOD;
    }

    cout << answer << '\n';
    return 0;
}

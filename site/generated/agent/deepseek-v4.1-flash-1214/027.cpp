#include <bits/stdc++.h>
using namespace std;

static const int MOD = 998244353;
static const int G = 3;
static const int SQRT2 = 116195171; // sqrt(2) mod MOD

int modpow(long long a, long long e) {
    long long r = 1;
    while (e > 0) {
        if (e & 1) r = r * a % MOD;
        a = a * a % MOD;
        e >>= 1;
    }
    return (int)r;
}

vector<int> invNum;

using Poly = vector<int>;

void trim(Poly &a) {
    while (a.size() > 1 && a.back() == 0) a.pop_back();
}

// ---------- NTT ----------
vector<int> roots_ntt = {0, 1};
vector<int> rev_ntt;

void ensure_roots(int n) {
    if ((int)roots_ntt.size() >= n) return;
    int k = __builtin_ctz((int)roots_ntt.size());
    roots_ntt.resize(n);
    while ((1 << k) < n) {
        int e = modpow(G, (MOD - 1) >> (k + 1));
        for (int i = 1 << (k - 1); i < (1 << k); ++i) {
            roots_ntt[2 * i] = roots_ntt[i];
            roots_ntt[2 * i + 1] = (long long)roots_ntt[i] * e % MOD;
        }
        ++k;
    }
}

void ntt(Poly &a) {
    int n = (int)a.size();
    ensure_roots(n);
    if ((int)rev_ntt.size() != n) {
        int k = __builtin_ctz(n);
        rev_ntt.assign(n, 0);
        for (int i = 1; i < n; ++i) {
            rev_ntt[i] = (rev_ntt[i >> 1] >> 1) | ((i & 1) << (k - 1));
        }
    }
    for (int i = 0; i < n; ++i) {
        if (i < rev_ntt[i]) swap(a[i], a[rev_ntt[i]]);
    }
    for (int len = 1; len < n; len <<= 1) {
        for (int i = 0; i < n; i += 2 * len) {
            for (int j = 0; j < len; ++j) {
                int u = a[i + j];
                int v = (long long)a[i + j + len] * roots_ntt[len + j] % MOD;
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

void intt(Poly &a) {
    ntt(a);
    reverse(a.begin() + 1, a.end());
    int inv_n = modpow((int)a.size(), MOD - 2);
    for (int &x : a) x = (long long)x * inv_n % MOD;
}

// multiply and truncate to at most `limit` coefficients (if limit < 0, full product)
Poly multiply(const Poly &a, const Poly &b, int limit = -1) {
    if ((a.size() == 1 && a[0] == 0) || (b.size() == 1 && b[0] == 0)) return Poly{0};
    int need = (limit < 0) ? (int)a.size() + (int)b.size() - 1 : limit;
    if (need <= 0) return Poly{0};
    int na = min((int)a.size(), need);
    int nb = min((int)b.size(), need);
    int outlen = min(need, na + nb - 1);
    if (outlen <= 0) return Poly{0};
    if ((long long)na * nb <= 4096) {
        Poly c(outlen, 0);
        for (int i = 0; i < na; ++i) {
            if (a[i] == 0) continue;
            int maxj = min(nb, outlen - i);
            long long ai = a[i];
            for (int j = 0; j < maxj; ++j) {
                c[i + j] = (c[i + j] + ai * b[j]) % MOD;
            }
        }
        trim(c);
        return c;
    }
    int sz = 1;
    while (sz < na + nb - 1) sz <<= 1;
    Poly fa(sz, 0), fb(sz, 0);
    for (int i = 0; i < na; ++i) fa[i] = a[i];
    for (int i = 0; i < nb; ++i) fb[i] = b[i];
    ntt(fa); ntt(fb);
    for (int i = 0; i < sz; ++i) fa[i] = (long long)fa[i] * fb[i] % MOD;
    intt(fa);
    fa.resize(outlen);
    trim(fa);
    return fa;
}

Poly poly_add(const Poly &a, const Poly &b) {
    int n = max(a.size(), b.size());
    Poly c(n, 0);
    for (int i = 0; i < (int)a.size(); ++i) c[i] = a[i];
    for (int i = 0; i < (int)b.size(); ++i) {
        c[i] += b[i];
        if (c[i] >= MOD) c[i] -= MOD;
    }
    trim(c);
    return c;
}

Poly poly_sub(const Poly &a, const Poly &b) {
    int n = max(a.size(), b.size());
    Poly c(n, 0);
    for (int i = 0; i < (int)a.size(); ++i) c[i] = a[i];
    for (int i = 0; i < (int)b.size(); ++i) {
        c[i] -= b[i];
        if (c[i] < 0) c[i] += MOD;
    }
    trim(c);
    return c;
}

Poly poly_shift_x(const Poly &a) {
    Poly c(a.size() + 1, 0);
    for (int i = 0; i < (int)a.size(); ++i) c[i + 1] = a[i];
    trim(c);
    return c;
}

Poly poly_inv(const Poly &a, int n) {
    Poly res(1, modpow(a[0], MOD - 2));
    int m = 1;
    while (m < n) {
        int m2 = min(2 * m, n);
        Poly ar(a.begin(), a.begin() + min((int)a.size(), m2));
        Poly tmp = multiply(ar, res, m2);
        tmp.resize(m2, 0);
        for (int &x : tmp) if (x) x = MOD - x;
        tmp[0] += 2;
        if (tmp[0] >= MOD) tmp[0] -= MOD;
        res = multiply(res, tmp, m2);
        res.resize(m2, 0);
        m = m2;
    }
    res.resize(n, 0);
    return res;
}

Poly poly_log(const Poly &a, int n) {
    if (n <= 1) return Poly{0};
    int upto = min((int)a.size(), n);
    Poly der(max(0, upto - 1), 0);
    for (int i = 1; i < upto; ++i) der[i - 1] = (long long)i * a[i] % MOD;
    Poly inva = poly_inv(a, n - 1);
    Poly prod = multiply(der, inva, n - 1);
    prod.resize(n - 1, 0);
    Poly res(n, 0);
    for (int i = 1; i < n; ++i) res[i] = (long long)prod[i - 1] * invNum[i] % MOD;
    trim(res);
    if (res.empty()) res.push_back(0);
    return res;
}

Poly poly_exp(const Poly &f, int n) {
    Poly res(1, 1);
    int m = 1;
    while (m < n) {
        int m2 = min(2 * m, n);
        Poly logres = poly_log(res, m2);
        Poly diff(m2, 0);
        for (int i = 0; i < m2; ++i) {
            int fi = (i < (int)f.size()) ? f[i] : 0;
            int li = (i < (int)logres.size()) ? logres[i] : 0;
            int v = fi - li;
            if (v < 0) v += MOD;
            diff[i] = v;
        }
        diff[0]++;
        if (diff[0] >= MOD) diff[0] -= MOD;
        res = multiply(res, diff, m2);
        res.resize(m2, 0);
        m = m2;
    }
    res.resize(n, 0);
    return res;
}

// ---------- Build h(t), where W(h)=t^2, W(z)=1-(1-z)e^z ----------
// h'(0)=sqrt(2). Satisfies h(1-t^2)h' = 2t(1-h), or log(1-h)+h = log(1-t^2).

Poly build_h(int M, const Poly &log1mt2) {
    // returns h of length M (indices 0..M-1)
    if (M <= 1) return Poly(M, 0);
    int initLen = min(M, 33);
    Poly h(initLen, 0);
    h[1] = SQRT2;
    for (int m = 1; m + 1 < initLen; ++m) {
        long long sm = 0;
        for (int i = 1; i < m; ++i) sm += (long long)h[i] * h[m - i] % MOD;
        sm %= MOD;
        long long cv = 0;
        for (int i = 2; i <= m; ++i) cv += (long long)h[i] * h[m + 2 - i] % MOD;
        cv %= MOD;
        long long num = ((long long)m * sm - 4LL * h[m] - (long long)(m + 2) * cv) % MOD;
        if (num < 0) num += MOD;
        long long den = 2LL * (m + 2) % MOD * h[1] % MOD;
        h[m + 1] = num * modpow(den, MOD - 2) % MOD;
    }
    if (initLen == M) return h;
    int p = initLen;
    while (p < M) {
        int T = min(2 * p - 1, M);
        Poly hh(T, 0);
        for (int i = 0; i < p && i < (int)h.size(); ++i) hh[i] = h[i];
        Poly w(T, 0);
        w[0] = 1;
        for (int i = 0; i < T; ++i) {
            w[i] = (w[i] - hh[i] + MOD) % MOD;
        }
        int Lf = T + 1;
        Poly logw = poly_log(w, Lf);
        logw.resize(Lf, 0);
        Poly F(Lf, 0);
        for (int i = 0; i < Lf; ++i) {
            int hi = (i < T) ? hh[i] : 0;
            int l0 = (i < (int)log1mt2.size()) ? log1mt2[i] : 0;
            int v = logw[i] + hi;
            if (v >= MOD) v -= MOD;
            v -= l0;
            if (v < 0) v += MOD;
            F[i] = v;
        }
        Poly Nf = multiply(F, w, Lf);
        Nf.resize(Lf, 0);
        Poly Mser(T, 0);
        for (int i = 0; i < T; ++i) Mser[i] = Nf[i + 1];
        Poly u(T, 0);
        for (int i = 0; i < T; ++i) {
            if (i + 1 < T) u[i] = hh[i + 1];
        }
        Poly invu = poly_inv(u, T);
        Poly C = multiply(Mser, invu, T);
        C.resize(T, 0);
        Poly hnew(T, 0);
        for (int i = 0; i < T; ++i) {
            int v = hh[i] + C[i];
            if (v >= MOD) v -= MOD;
            hnew[i] = v;
        }
        h.swap(hnew);
        p = T;
    }
    h.resize(M, 0);
    return h;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    string s;
    cin >> n >> s;

    struct Block { int a, b, len, type; }; // type 0 generic, 1 special
    vector<Block> blocks;
    vector<pair<int,int>> ranges;
    int start = 0;
    for (int i = 0; i + 1 < n; ++i) {
        if (s[i] == 'L' && s[i + 1] == 'R') {
            ranges.push_back({start, i});
            start = i + 1;
        }
    }
    ranges.push_back({start, n - 1});

    int Nmax = 2;
    for (int idx = 0; idx < (int)ranges.size(); ++idx) {
        int l = ranges[idx].first, r = ranges[idx].second;
        int len = r - l + 1;
        int a = 0;
        while (a < len && s[l + a] == 'R') ++a;
        int b = len - a;
        int type = 0;
        if (idx == 0 && a == 0) type = 1;
        else if (idx == (int)ranges.size() - 1 && b == 0) type = 1;
        blocks.push_back({a, b, len, type});
        if (type == 1) {
            Nmax = max(Nmax, len + 1);
        } else {
            Nmax = max(Nmax, max(a + 2, b + 2));
        }
    }

    invNum.assign(max(n + 10, Nmax + 10), 0);
    invNum[1] = 1;
    for (int i = 2; i < (int)invNum.size(); ++i) {
        invNum[i] = MOD - (long long)(MOD / i) * invNum[MOD % i] % MOD;
    }

    int M = Nmax + 2; // h coefficients 0..Nmax+1
    Poly log1mt2(M + 5, 0);
    for (int j = 1; 2 * j < (int)log1mt2.size(); ++j) {
        log1mt2[2 * j] = (MOD - invNum[j]) % MOD;
    }
    Poly h = build_h(M, log1mt2);

    int LQ = Nmax + 1;
    Poly uq(LQ, 0);
    for (int i = 0; i < LQ; ++i) uq[i] = h[i + 1];
    Poly Q = poly_inv(uq, LQ);
    int cQ = Q[0];
    int inv_cQ = modpow(cQ, MOD - 2);
    Poly Qhat(LQ, 0);
    for (int i = 0; i < LQ; ++i) Qhat[i] = (long long)Q[i] * inv_cQ % MOD;
    Qhat[0] = 1;
    Poly logQhat = poly_log(Qhat, LQ);
    logQhat.resize(LQ, 0);

    auto buildPFromR = [&](int N, const Poly &R) -> Poly {
        if (N == 0) return Poly{1};
        if (N == 1) return Poly{0};
        int maxk = N / 2;
        Poly p(maxk + 1, 0);
        int invN = invNum[N];
        for (int k = 1; k <= maxk; ++k) {
            int idx = N - 2 * k;
            int rv = (idx < (int)R.size()) ? R[idx] : 0;
            p[k] = (long long)rv * (2LL * k % MOD) % MOD * invN % MOD;
        }
        trim(p);
        return p;
    };

    int SB = 128;
    int LIMIT = min(SB + 2, Nmax);
    vector<Poly> smallP(LIMIT + 1);
    smallP[0] = Poly{1};
    Poly Rcur(LIMIT + 1, 0);
    Rcur[0] = 1;
    for (int N = 1; N <= LIMIT; ++N) {
        Rcur = multiply(Rcur, Q, LIMIT + 1);
        Rcur.resize(LIMIT + 1, 0);
        smallP[N] = buildPFromR(N, Rcur);
    }

    auto getP = [&](int N) -> Poly {
        if (N <= LIMIT) return smallP[N];
        Poly f(N + 1, 0);
        int mult = N % MOD;
        for (int i = 0; i <= N && i < (int)logQhat.size(); ++i) {
            f[i] = (long long)logQhat[i] * mult % MOD;
        }
        Poly R = poly_exp(f, N + 1);
        int cN = modpow(cQ, N);
        for (int &x : R) x = (long long)x * cN % MOD;
        return buildPFromR(N, R);
    };

    auto computeSet = [&](int N0, Poly &P0, Poly &P1, Poly &P2) {
        Poly f(N0 + 1, 0);
        int mult = N0 % MOD;
        for (int i = 0; i <= N0 && i < (int)logQhat.size(); ++i) {
            f[i] = (long long)logQhat[i] * mult % MOD;
        }
        Poly R0 = poly_exp(f, N0 + 1);
        int cN = modpow(cQ, N0);
        for (int &x : R0) x = (long long)x * cN % MOD;
        P0 = buildPFromR(N0, R0);
        Poly R1 = multiply(R0, Q, N0 + 1);
        R1.resize(N0 + 1, 0);
        P1 = buildPFromR(N0 + 1, R1);
        Poly R2 = multiply(R1, Q, N0 + 1);
        R2.resize(N0 + 1, 0);
        P2 = buildPFromR(N0 + 2, R2);
    };

    auto makeU = [&](int nval, const Poly &Pn2) -> Poly {
        int maxk = (nval + 2) / 2;
        Poly u(maxk, 0);
        int factor = (nval + 2) % MOD;
        for (int k = 1; k <= maxk; ++k) {
            int val = (k < (int)Pn2.size()) ? Pn2[k] : 0;
            u[k - 1] = (long long)val * factor % MOD * invNum[k] % MOD;
        }
        trim(u);
        return u;
    };

    vector<Poly> blockPolys;
    blockPolys.reserve(blocks.size());
    for (auto &bl : blocks) {
        Poly F;
        if (bl.type == 1) {
            int B = bl.len;
            Poly PB1 = getP(B + 1);
            Poly U = makeU(B - 1, PB1);
            F = poly_shift_x(U);
        } else {
            int a = bl.a, b = bl.b;
            Poly Pa, Pa1, Pa2, Pb, Pb1, Pb2;
            if (a + 2 <= LIMIT) {
                Pa = smallP[a]; Pa1 = smallP[a + 1]; Pa2 = smallP[a + 2];
            } else {
                computeSet(a, Pa, Pa1, Pa2);
            }
            if (b + 2 <= LIMIT) {
                Pb = smallP[b]; Pb1 = smallP[b + 1]; Pb2 = smallP[b + 2];
            } else {
                computeSet(b, Pb, Pb1, Pb2);
            }
            Poly Ua = makeU(a, Pa2);
            Poly Ub = makeU(b, Pb2);
            Poly Va = makeU(a - 1, Pa1); // U_{a-1}
            Poly Vb = makeU(b - 1, Pb1); // U_{b-1}
            Poly Ubar_a = poly_sub(Ua, Pa);
            Poly Ubar_b = poly_sub(Ub, Pb);
            Poly t1 = multiply(Va, Ubar_b);
            Poly t2 = multiply(Ubar_a, Ubar_b);
            Poly t3 = multiply(Ubar_a, Vb);
            Poly mixed = poly_add(poly_sub(t1, t2), t3);
            Poly base = multiply(Pa, Pb);
            F = poly_add(base, poly_shift_x(mixed));
            trim(F);
        }
        blockPolys.push_back(std::move(F));
    }

    // Factor one x per block, then multiply all shifted polynomials
    int numBlocks = (int)blockPolys.size();
    long long scalar = 1;
    vector<Poly> pool;
    pool.reserve(numBlocks * 2 + 5);
    priority_queue<pair<int,int>, vector<pair<int,int>>, greater<pair<int,int>>> pq;
    for (auto &F : blockPolys) {
        // F should be divisible by x
        Poly shifted;
        if (F.size() <= 1) {
            shifted = Poly{0};
        } else {
            shifted.assign(F.begin() + 1, F.end());
            trim(shifted);
        }
        if (shifted.size() == 1) {
            scalar = scalar * shifted[0] % MOD;
        } else {
            int id = (int)pool.size();
            pool.push_back(std::move(shifted));
            pq.push({(int)pool[id].size(), id});
        }
    }
    Poly prod;
    if (pq.empty()) {
        prod = Poly{1};
    } else {
        while (pq.size() > 1) {
            auto [s1, i1] = pq.top(); pq.pop();
            auto [s2, i2] = pq.top(); pq.pop();
            Poly c = multiply(pool[i1], pool[i2]);
            int id = (int)pool.size();
            pool.push_back(std::move(c));
            pq.push({(int)pool[id].size(), id});
        }
        prod = pool[pq.top().second];
    }

    vector<int> ans(n + 1, 0);
    // prod corresponds to product after removing x^{numBlocks}
    long long fact = 1;
    for (int i = 1; i <= n; ++i) fact = fact * i % MOD;
    for (int i = 0; i < (int)prod.size(); ++i) {
        int deg = i + numBlocks;
        if (deg > n) break;
        long long val = prod[i] * scalar % MOD * fact % MOD;
        ans[deg] = (int)val;
    }
    for (int k = 1; k <= n; ++k) {
        if (k > 1) cout << ' ';
        cout << ans[k];
    }
    cout << '\n';
    return 0;
}

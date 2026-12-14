#include <bits/stdc++.h>
using namespace std;

static constexpr int MOD = 1000000007;

static constexpr int P1 = 998244353;
static constexpr int P2 = 1004535809;
static constexpr int P3 = 469762049;
static constexpr int MAXLOG = 21;

static vector<int> factv, invfactv, pow2v;

int modpow(long long a, long long e, int mod) {
    long long r = 1;
    while (e > 0) {
        if (e & 1) r = r * a % mod;
        a = a * a % mod;
        e >>= 1;
    }
    return (int)r;
}

struct NTTContext {
    int mod = 0;
    int root = 0;
    int wf[MAXLOG + 1]{};
    int wi[MAXLOG + 1]{};
    int invN[MAXLOG + 1]{};
};

NTTContext nttCtx[3];

void initNTTContext(NTTContext& c, int mod, int root) {
    c.mod = mod;
    c.root = root;
    for (int s = 1; s <= MAXLOG; ++s) {
        int len = 1 << s;
        c.wf[s] = modpow(root, (mod - 1) / len, mod);
        c.wi[s] = modpow(c.wf[s], mod - 2, mod);
        c.invN[s] = modpow(len, mod - 2, mod);
    }
}

void ntt(vector<int>& a, bool invert, const NTTContext& ctx) {
    int n = (int)a.size();
    int mod = ctx.mod;

    for (int i = 1, j = 0; i < n; ++i) {
        int bit = n >> 1;
        while (j & bit) {
            j ^= bit;
            bit >>= 1;
        }
        j ^= bit;
        if (i < j) swap(a[i], a[j]);
    }

    int level = 1;
    for (int len = 2; len <= n; len <<= 1, ++level) {
        int wlen = invert ? ctx.wi[level] : ctx.wf[level];
        int half = len >> 1;

        for (int i = 0; i < n; i += len) {
            long long w = 1;
            for (int j = 0; j < half; ++j) {
                int u = a[i + j];
                int v = (int)((long long)a[i + j + half] * w % mod);

                int x = u + v;
                if (x >= mod) x -= mod;

                int y = u - v;
                if (y < 0) y += mod;

                a[i + j] = x;
                a[i + j + half] = y;
                w = w * wlen % mod;
            }
        }
    }

    if (invert) {
        int lg = __builtin_ctz((unsigned)n);
        int invn = ctx.invN[lg];
        for (int& x : a) {
            x = (int)((long long)x * invn % mod);
        }
    }
}

int INV_P1_MOD_P2;
int INV_P1P2_MOD_P3;
int P1_MOD_P3;
int P1P2_MOD_MOD;

int crtToMOD(int r1, int r2, int r3) {
    long long t1 = ((long long)r2 - r1 + P2) % P2;
    t1 = t1 * INV_P1_MOD_P2 % P2;

    long long x12modP3 =
        ((r1 % P3) + (long long)P1_MOD_P3 * (t1 % P3)) % P3;

    long long t2 = ((long long)r3 - x12modP3 + P3) % P3;
    t2 = t2 * INV_P1P2_MOD_P3 % P3;

    long long ans = r1 % MOD;
    ans += (long long)(P1 % MOD) * (t1 % MOD) % MOD;
    if (ans >= MOD) ans -= MOD;
    ans += (long long)P1P2_MOD_MOD * (t2 % MOD) % MOD;
    ans %= MOD;
    return (int)ans;
}

struct Poly {
    int deg = 0;
    int nnz = 0;
    vector<int> c; // index (a * (deg+1) + b)

    Poly() = default;

    explicit Poly(int d) : deg(d), nnz(0), c((d + 1) * (d + 1), 0) {}
};

static constexpr long long NAIVE_LIMIT = 2000000LL;

Poly multiplyNaive(const Poly& A, const Poly& B) {
    struct Term {
        int a, b, v;
    };

    int d1 = A.deg, d2 = B.deg;
    int D = d1 + d2;
    int W = D + 1;

    vector<Term> ta, tb;
    ta.reserve(A.nnz);
    tb.reserve(B.nnz);

    int w1 = d1 + 1;
    for (int a = 0; a <= d1; ++a) {
        for (int b = 0; b <= d1 - a; ++b) {
            int v = A.c[a * w1 + b];
            if (v) ta.push_back({a, b, v});
        }
    }

    int w2 = d2 + 1;
    for (int a = 0; a <= d2; ++a) {
        for (int b = 0; b <= d2 - a; ++b) {
            int v = B.c[a * w2 + b];
            if (v) tb.push_back({a, b, v});
        }
    }

    Poly R(D);

    for (const auto& x : ta) {
        for (const auto& y : tb) {
            int a = x.a + y.a;
            int b = x.b + y.b;
            int add = (int)((long long)x.v * y.v % MOD);

            int& cell = R.c[a * W + b];
            int nv = cell + add;
            if (nv >= MOD) nv -= MOD;
            cell = nv;
        }
    }

    for (int a = 0; a <= D; ++a) {
        for (int b = 0; b <= D - a; ++b) {
            if (R.c[a * W + b]) ++R.nnz;
        }
    }

    return R;
}

Poly multiplyNTT(const Poly& A, const Poly& B) {
    int d1 = A.deg, d2 = B.deg;
    int D = d1 + d2;
    int base = D + 1;
    int W = D + 1;

    long long maxExp = (long long)D * base;
    int N = 1;
    while (N <= maxExp) N <<= 1;

    Poly R(D);

    vector<int> res1(W * W, 0);
    vector<int> res2(W * W, 0);
    vector<int> fa(N, 0), fb(N, 0);

    const int mods[3] = {P1, P2, P3};
    int w1 = d1 + 1;
    int w2 = d2 + 1;

    for (int pi = 0; pi < 3; ++pi) {
        fill(fa.begin(), fa.end(), 0);
        fill(fb.begin(), fb.end(), 0);

        int mod = mods[pi];

        for (int a = 0; a <= d1; ++a) {
            for (int b = 0; b <= d1 - a; ++b) {
                int v = A.c[a * w1 + b];
                if (v) {
                    fa[a + b * base] = v % mod;
                }
            }
        }

        for (int a = 0; a <= d2; ++a) {
            for (int b = 0; b <= d2 - a; ++b) {
                int v = B.c[a * w2 + b];
                if (v) {
                    fb[a + b * base] = v % mod;
                }
            }
        }

        ntt(fa, false, nttCtx[pi]);
        ntt(fb, false, nttCtx[pi]);

        for (int i = 0; i < N; ++i) {
            fa[i] = (int)((long long)fa[i] * fb[i] % mod);
        }

        ntt(fa, true, nttCtx[pi]);

        if (pi == 0) {
            for (int a = 0; a <= D; ++a) {
                for (int b = 0; b <= D - a; ++b) {
                    int exp = a + b * base;
                    res1[a * W + b] = fa[exp];
                }
            }
        } else if (pi == 1) {
            for (int a = 0; a <= D; ++a) {
                for (int b = 0; b <= D - a; ++b) {
                    int exp = a + b * base;
                    res2[a * W + b] = fa[exp];
                }
            }
        } else {
            for (int a = 0; a <= D; ++a) {
                for (int b = 0; b <= D - a; ++b) {
                    int exp = a + b * base;
                    int idx = a * W + b;
                    int val = crtToMOD(res1[idx], res2[idx], fa[exp]);
                    R.c[idx] = val;
                    if (val) ++R.nnz;
                }
            }
        }
    }

    return R;
}

Poly multiplyPoly(const Poly& A, const Poly& B) {
    if (A.deg == 0) {
        int scalar = A.c[0];
        Poly R(B.deg);
        int W = B.deg + 1;
        if (scalar == 0) return R;

        for (int a = 0; a <= B.deg; ++a) {
            for (int b = 0; b <= B.deg - a; ++b) {
                int val = (int)((long long)scalar * B.c[a * W + b] % MOD);
                R.c[a * W + b] = val;
                if (val) ++R.nnz;
            }
        }
        return R;
    }

    if (B.deg == 0) {
        return multiplyPoly(B, A);
    }

    long long work = (long long)A.nnz * B.nnz;
    if (work <= NAIVE_LIMIT) {
        return multiplyNaive(A, B);
    }
    return multiplyNTT(A, B);
}

struct ShiftTerm {
    int na, nb, coeff;
};

// Adds homogeneous degree D component of 1/Q, shifted by numerator terms.
void addQComponent(
    Poly& out,
    int outputDeg,
    int D,
    const vector<ShiftTerm>& terms
) {
    if (D < 0 || terms.empty()) return;

    int W = outputDeg + 1;

    // 1/Q = sum_{k>=0} (e2 + 2e3)^k
    // q = number of e3 factors, p = number of e2 factors.
    // D = 3q + 2p.
    int qStart = D & 1;

    for (int q = qStart; 3 * q <= D; q += 2) {
        int p = (D - 3 * q) / 2;

        int constcq = (int)(
            (long long)factv[p + q] * invfactv[q] % MOD *
            pow2v[q] % MOD
        );

        // e2 = xy + xz + yz
        // i = count(xy), j = count(xz), k = count(yz), i+j+k=p
        for (int i = 0; i <= p; ++i) {
            long long ci = (long long)constcq * invfactv[i] % MOD;

            for (int j = 0; i + j <= p; ++j) {
                int k = p - i - j;

                int baseCoeff = (int)(
                    ci * invfactv[j] % MOD * invfactv[k] % MOD
                );

                int aq = q + i + j;
                int bq = q + i + k;

                for (const auto& term : terms) {
                    int add = baseCoeff;
                    if (term.coeff == 2) {
                        add += baseCoeff;
                        if (add >= MOD) add -= MOD;
                    }

                    int a = aq + term.na;
                    int b = bq + term.nb;
                    int idx = a * W + b;

                    int nv = out.c[idx] + add;
                    if (nv >= MOD) nv -= MOD;
                    out.c[idx] = nv;
                }
            }
        }
    }
}

// terms: {a-count, b-count, c-count, coefficient}
Poly generateRunPoly(int L, const vector<array<int, 4>>& terms) {
    Poly out(L);
    array<vector<ShiftTerm>, 4> groups;

    for (const auto& t : terms) {
        int na = t[0], nb = t[1], nc = t[2], coeff = t[3];
        int r = na + nb + nc;
        groups[r].push_back({na, nb, coeff});
    }

    for (int r = 0; r <= 3; ++r) {
        if (groups[r].empty()) continue;
        int D = L - r;
        if (D < 0) continue;
        addQComponent(out, L, D, groups[r]);
    }

    int W = L + 1;
    for (int a = 0; a <= L; ++a) {
        for (int b = 0; b <= L - a; ++b) {
            if (out.c[a * W + b]) ++out.nnz;
        }
    }

    return out;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    initNTTContext(nttCtx[0], P1, 3);
    initNTTContext(nttCtx[1], P2, 3);
    initNTTContext(nttCtx[2], P3, 3);

    INV_P1_MOD_P2 = modpow(P1 % P2, P2 - 2, P2);

    long long p1p2_mod_p3 = (long long)(P1 % P3) * (P2 % P3) % P3;
    INV_P1P2_MOD_P3 = modpow(p1p2_mod_p3, P3 - 2, P3);

    P1_MOD_P3 = P1 % P3;
    P1P2_MOD_MOD = (int)((long long)(P1 % MOD) * (P2 % MOD) % MOD);

    int n, Qn;
    cin >> n >> Qn;

    string s;
    cin >> s;

    int m = 0;
    for (char ch : s) {
        if (ch == '?') ++m;
    }

    factv.resize(n + 10);
    invfactv.resize(n + 10);
    pow2v.resize(n + 10);

    factv[0] = 1;
    for (int i = 1; i < (int)factv.size(); ++i) {
        factv[i] = (int)((long long)factv[i - 1] * i % MOD);
    }

    invfactv.back() = modpow(factv.back(), MOD - 2, MOD);
    for (int i = (int)factv.size() - 2; i >= 0; --i) {
        invfactv[i] = (int)((long long)invfactv[i + 1] * (i + 1) % MOD);
    }

    pow2v[0] = 1;
    for (int i = 1; i < (int)pow2v.size(); ++i) {
        pow2v[i] = pow2v[i - 1] + pow2v[i - 1];
        if (pow2v[i] >= MOD) pow2v[i] -= MOD;
    }

    vector<pair<int, int>> fixedPos;
    for (int i = 0; i < n; ++i) {
        if (s[i] != '?') {
            int color = (s[i] == 'a' ? 0 : (s[i] == 'b' ? 1 : 2));
            fixedPos.push_back({i, color});
        }
    }

    bool invalid = false;

    // Adjacent fixed letters with no '?' between must differ.
    for (int i = 0; i + 1 < (int)fixedPos.size(); ++i) {
        if (fixedPos[i + 1].first == fixedPos[i].first + 1 &&
            fixedPos[i + 1].second == fixedPos[i].second) {
            invalid = true;
        }
    }

    if (invalid) {
        for (int i = 0; i < Qn; ++i) {
            int x, y, z;
            cin >> x >> y >> z;
            cout << 0 << '\n';
        }
        return 0;
    }

    auto unitTerm = [](int color) -> array<int, 3> {
        array<int, 3> v{0, 0, 0};
        v[color] = 1;
        return v;
    };

    auto makeTermsAll = []() {
        vector<array<int, 4>> terms;
        // (1+x)(1+y)(1+z)
        for (int mask = 0; mask < 8; ++mask) {
            int a = (mask >> 0) & 1;
            int b = (mask >> 1) & 1;
            int c = (mask >> 2) & 1;
            terms.push_back({a, b, c, 1});
        }
        return terms;
    };

    auto makeTermsOneBoundary = [&](int color) {
        vector<array<int, 4>> terms;
        int o1 = (color + 1) % 3;
        int o2 = (color + 2) % 3;

        // (1 + w_o1)(1 + w_o2)
        terms.push_back({0, 0, 0, 1});

        auto t1 = unitTerm(o1);
        auto t2 = unitTerm(o2);

        terms.push_back({t1[0], t1[1], t1[2], 1});
        terms.push_back({t2[0], t2[1], t2[2], 1});
        terms.push_back({t1[0] + t2[0], t1[1] + t2[1], t1[2] + t2[2], 1});

        return terms;
    };

    vector<Poly> polys;

    if (fixedPos.empty()) {
        // Entire string consists of '?'.
        polys.push_back(generateRunPoly(n, makeTermsAll()));
    } else {
        // Leading run.
        int firstPos = fixedPos.front().first;
        int firstColor = fixedPos.front().second;
        if (firstPos > 0) {
            polys.push_back(
                generateRunPoly(firstPos, makeTermsOneBoundary(firstColor))
            );
        }

        // Runs between consecutive fixed positions.
        for (int i = 0; i + 1 < (int)fixedPos.size(); ++i) {
            int L = fixedPos[i + 1].first - fixedPos[i].first - 1;
            int u = fixedPos[i].second;
            int v = fixedPos[i + 1].second;

            if (L == 0) {
                // Already checked u != v.
                continue;
            }

            vector<array<int, 4>> terms;

            if (u != v) {
                // Third color.
                int third = 3 - u - v;
                auto t = unitTerm(third);

                // 1 + w_third
                terms.push_back({0, 0, 0, 1});
                terms.push_back({t[0], t[1], t[2], 1});
            } else {
                int o1 = (u + 1) % 3;
                int o2 = (u + 2) % 3;

                auto t1 = unitTerm(o1);
                auto t2 = unitTerm(o2);

                // w_o1 + w_o2 + 2*w_o1*w_o2
                terms.push_back({t1[0], t1[1], t1[2], 1});
                terms.push_back({t2[0], t2[1], t2[2], 1});
                terms.push_back(
                    {t1[0] + t2[0], t1[1] + t2[1], t1[2] + t2[2], 2}
                );
            }

            polys.push_back(generateRunPoly(L, terms));
        }

        // Trailing run.
        int lastPos = fixedPos.back().first;
        int lastColor = fixedPos.back().second;
        int Ltail = n - 1 - lastPos;
        if (Ltail > 0) {
            polys.push_back(
                generateRunPoly(Ltail, makeTermsOneBoundary(lastColor))
            );
        }
    }

    Poly finalPoly;

    if (polys.empty()) {
        finalPoly = Poly(0);
        finalPoly.c[0] = 1;
        finalPoly.nnz = 1;
    } else {
        using Node = pair<int, int>; // (degree, index)
        priority_queue<Node, vector<Node>, greater<Node>> pq;

        for (int i = 0; i < (int)polys.size(); ++i) {
            pq.push({polys[i].deg, i});
        }

        while (pq.size() > 1) {
            int i1 = pq.top().second;
            pq.pop();
            int i2 = pq.top().second;
            pq.pop();

            Poly prod = multiplyPoly(polys[i1], polys[i2]);

            vector<int>().swap(polys[i1].c);
            vector<int>().swap(polys[i2].c);

            int newIdx = (int)polys.size();
            polys.push_back(std::move(prod));
            pq.push({polys.back().deg, newIdx});
        }

        finalPoly = std::move(polys[pq.top().second]);
    }

    // Now finalPoly represents f[A][B], with C = m - A - B.
    int Wf = m + 1;

    // 2D prefix sums over f.
    int Pw = m + 2;
    vector<int> pref(Pw * Pw, 0);

    for (int a = 0; a <= m; ++a) {
        for (int b = 0; b <= m; ++b) {
            int val = 0;
            if (a + b <= m) {
                val = finalPoly.c[a * Wf + b];
            }

            long long cur = val;
            cur += pref[a * Pw + (b + 1)];
            cur += pref[(a + 1) * Pw + b];
            cur -= pref[a * Pw + b];
            cur %= MOD;
            if (cur < 0) cur += MOD;

            pref[(a + 1) * Pw + (b + 1)] = (int)cur;
        }
    }

    // FA[K][a] = sum over A >= a, A+B <= K
    // FB[K][b] = sum over B >= b, A+B <= K
    int Fw = m + 1;
    vector<int> FA(Fw * Fw, 0);
    vector<int> FB(Fw * Fw, 0);

    for (int K = 0; K <= m; ++K) {
        int suffix = 0;
        for (int a = K; a >= 0; --a) {
            int t = K - a;

            // Row a, columns B <= t
            int rowPref =
                pref[(a + 1) * Pw + (t + 1)] -
                pref[a * Pw + (t + 1)];
            if (rowPref < 0) rowPref += MOD;

            suffix += rowPref;
            if (suffix >= MOD) suffix -= MOD;

            FA[K * Fw + a] = suffix;
        }

        suffix = 0;
        for (int b = K; b >= 0; --b) {
            int t = K - b;

            // Column b, rows A <= t
            int colPref =
                pref[(t + 1) * Pw + (b + 1)] -
                pref[(t + 1) * Pw + b];
            if (colPref < 0) colPref += MOD;

            suffix += colPref;
            if (suffix >= MOD) suffix -= MOD;

            FB[K * Fw + b] = suffix;
        }
    }

    for (int qi = 0; qi < Qn; ++qi) {
        int x, y, z;
        cin >> x >> y >> z;

        int cx = min(x, m);
        int cy = min(y, m);

        // Rectangle A <= cx, B <= cy.
        int rect = pref[(cx + 1) * Pw + (cy + 1)];

        int L = m - z; // Need A+B >= L.

        if (L <= 0) {
            cout << rect << '\n';
            continue;
        }

        int K = L - 1; // Remove A+B <= K inside the rectangle.

        // T = sum_{A+B<=K} f[A][B]
        int low = FA[K * Fw + 0];

        // Remove points outside A <= cx.
        if (cx + 1 <= K) {
            low -= FA[K * Fw + (cx + 1)];
            if (low < 0) low += MOD;
        }

        // Remove points outside B <= cy.
        if (cy + 1 <= K) {
            low -= FB[K * Fw + (cy + 1)];
            if (low < 0) low += MOD;
        }

        int ans = rect - low;
        if (ans < 0) ans += MOD;

        cout << ans << '\n';
    }

    return 0;
}

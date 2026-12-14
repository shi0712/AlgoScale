#include <bits/stdc++.h>
using namespace std;

static constexpr int MOD = 1000000007;
static constexpr int MAXN = 1005;

int N;
int fact_[MAXN], invFact_[MAXN], invNum_[MAXN];
int comb_[MAXN][MAXN];
int falling_[MAXN][MAXN];

inline int addMod(int a, int b) {
    int s = a + b;
    if (s >= MOD) s -= MOD;
    return s;
}

inline int subMod(int a, int b) {
    int s = a - b;
    if (s < 0) s += MOD;
    return s;
}

inline int mulMod(long long a, long long b) {
    return int(a * b % MOD);
}

int modPow(int a, long long e) {
    long long r = 1, x = a;
    while (e > 0) {
        if (e & 1) r = r * x % MOD;
        x = x * x % MOD;
        e >>= 1;
    }
    return int(r);
}

/* ---------------- Polynomial operations ---------------- */

vector<int> polyAdd(const vector<int>& a, const vector<int>& b, int cap) {
    int len = min(cap + 1, max((int)a.size(), (int)b.size()));
    vector<int> res(len, 0);
    for (int i = 0; i < len; ++i) {
        int x = (i < (int)a.size() ? a[i] : 0);
        int y = (i < (int)b.size() ? b[i] : 0);
        res[i] = addMod(x, y);
    }
    return res;
}

vector<int> polySub(const vector<int>& a, const vector<int>& b, int cap) {
    int len = min(cap + 1, max((int)a.size(), (int)b.size()));
    vector<int> res(len, 0);
    for (int i = 0; i < len; ++i) {
        int x = (i < (int)a.size() ? a[i] : 0);
        int y = (i < (int)b.size() ? b[i] : 0);
        res[i] = subMod(x, y);
    }
    return res;
}

vector<int> naiveMultiply(const vector<int>& a, const vector<int>& b, int cap) {
    if (a.empty() || b.empty()) return {};
    int la = min((int)a.size(), cap + 1);
    int lb = min((int)b.size(), cap + 1);
    int lc = min(cap + 1, la + lb - 1);
    vector<int> res(lc, 0);

    for (int k = 0; k < lc; ++k) {
        int lo = max(0, k - (lb - 1));
        int hi = min(la - 1, k);
        __int128 sum = 0;
        for (int i = lo; i <= hi; ++i) {
            sum += (long long)a[i] * b[k - i];
        }
        res[k] = int(sum % MOD);
    }
    return res;
}

vector<int> karatsubaRec(const vector<int>& a, const vector<int>& b, int n) {
    if (n <= 32) {
        vector<int> res(2 * n - 1, 0);
        for (int k = 0; k < 2 * n - 1; ++k) {
            int lo = max(0, k - (n - 1));
            int hi = min(n - 1, k);
            __int128 sum = 0;
            for (int i = lo; i <= hi; ++i) {
                sum += (long long)a[i] * b[k - i];
            }
            res[k] = int(sum % MOD);
        }
        return res;
    }

    int h = n / 2;
    vector<int> a0(h), a1(h), b0(h), b1(h);
    for (int i = 0; i < h; ++i) {
        a0[i] = a[i];
        a1[i] = a[i + h];
        b0[i] = b[i];
        b1[i] = b[i + h];
    }

    vector<int> z0 = karatsubaRec(a0, b0, h);
    vector<int> z2 = karatsubaRec(a1, b1, h);

    vector<int> sa(h), sb(h);
    for (int i = 0; i < h; ++i) {
        sa[i] = addMod(a0[i], a1[i]);
        sb[i] = addMod(b0[i], b1[i]);
    }
    vector<int> z1 = karatsubaRec(sa, sb, h);

    for (int i = 0; i < (int)z0.size(); ++i)
        z1[i] = subMod(z1[i], z0[i]);
    for (int i = 0; i < (int)z2.size(); ++i)
        z1[i] = subMod(z1[i], z2[i]);

    vector<int> res(2 * n - 1, 0);
    for (int i = 0; i < (int)z0.size(); ++i)
        res[i] = addMod(res[i], z0[i]);
    for (int i = 0; i < (int)z1.size(); ++i)
        res[i + h] = addMod(res[i + h], z1[i]);
    for (int i = 0; i < (int)z2.size(); ++i)
        res[i + 2 * h] = addMod(res[i + 2 * h], z2[i]);

    return res;
}

vector<int> polyMul(const vector<int>& A, const vector<int>& B, int cap) {
    if (A.empty() || B.empty() || cap < 0) return {};

    int la = min((int)A.size(), cap + 1);
    int lb = min((int)B.size(), cap + 1);
    while (la > 0 && A[la - 1] == 0) --la;
    while (lb > 0 && B[lb - 1] == 0) --lb;
    if (la == 0 || lb == 0) return {0};

    vector<int> a(A.begin(), A.begin() + la);
    vector<int> b(B.begin(), B.begin() + lb);

    long long work = 1LL * la * lb;
    if (min(la, lb) <= 40 || work <= 12000 || max(la, lb) > 4 * min(la, lb)) {
        return naiveMultiply(a, b, cap);
    }

    int n = 1;
    while (n < max(la, lb)) n <<= 1;

    a.resize(n, 0);
    b.resize(n, 0);

    vector<int> full = karatsubaRec(a, b, n);
    int len = min(cap + 1, la + lb - 1);
    full.resize(len);
    return full;
}

vector<int> polyProduct(vector<vector<int>> polys, int cap) {
    if (polys.empty()) return {1};

    vector<vector<int>> pool;
    pool.reserve(2 * polys.size() + 5);

    priority_queue<pair<int,int>, vector<pair<int,int>>, greater<pair<int,int>>> pq;

    for (auto &p : polys) {
        if (p.size() == 1 && p[0] == 1) continue;
        int id = (int)pool.size();
        pool.push_back(move(p));
        pq.push({(int)pool[id].size(), id});
    }

    if (pq.empty()) return {1};

    while (pq.size() > 1) {
        auto [s1, i1] = pq.top(); pq.pop();
        auto [s2, i2] = pq.top(); pq.pop();

        vector<int> prod = polyMul(pool[i1], pool[i2], cap);
        int id = (int)pool.size();
        pool.push_back(move(prod));
        pq.push({(int)pool[id].size(), id});
    }

    return pool[pq.top().second];
}

// Product with constant term 1 raised to exponent e, using coefficient recurrence.
vector<int> polyPowerRecurrence(const vector<int>& g, int degG, int e, int cap) {
    if (e == 0) return {1};
    int maxDeg = min(cap, e * degG);
    vector<int> G(maxDeg + 1, 0);
    G[0] = 1;

    for (int n = 1; n <= maxDeg; ++n) {
        __int128 sum = 0;
        int lim = min({degG, n, (int)g.size() - 1});
        for (int r = 1; r <= lim; ++r) {
            long long coef = (1LL * (e + 1) * r - n) % MOD;
            if (coef < 0) coef += MOD;

            long long v1 = (long long)coef * g[r] % MOD;
            sum += (__int128)v1 * G[n - r];
        }
        int val = int(sum % MOD);
        G[n] = mulMod(val, invNum_[n]);
    }
    return G;
}

vector<int> polyPower(const vector<int>& g, int degG, int e, int cap) {
    if (e == 0) return {1};
    if (e == 1) {
        vector<int> r = g;
        if ((int)r.size() > cap + 1) r.resize(cap + 1);
        return r;
    }

    if (degG <= 32) {
        return polyPowerRecurrence(g, degG, e, cap);
    }

    // Binary exponentiation for large bases / small exponents.
    vector<int> res{1};
    vector<int> base = g;
    if ((int)base.size() > cap + 1) base.resize(cap + 1);

    while (e > 0) {
        if (e & 1) res = polyMul(res, base, cap);
        e >>= 1;
        if (e > 0) base = polyMul(base, base, cap);
    }
    return res;
}

// Formal division P / g modulo z^(cap+1), assuming g[0] == 1.
vector<int> polyDivideSeries(const vector<int>& P, const vector<int>& g, int cap) {
    vector<int> h(cap + 1, 0);
    int gdeg = (int)g.size() - 1;

    for (int n = 0; n <= cap; ++n) {
        long long val = (n < (int)P.size() ? P[n] : 0);
        int lim = min(n, gdeg);
        __int128 sum = 0;
        for (int r = 1; r <= lim; ++r) {
            sum += (long long)g[r] * h[n - r];
        }
        val -= (long long)(sum % MOD);
        val %= MOD;
        if (val < 0) val += MOD;
        h[n] = int(val);
    }
    return h;
}

/* ---------------- L_y weights ---------------- */

// Returns weights w_t for points t=0..L such that
// sum_{J=0}^L J! [y^J] f(y) = sum_{t=0}^L w_t f(t).
vector<int> evaluationWeights(int L) {
    // Q(x) = product_{j=0}^L (x-j)
    vector<int> Q(1, 1);
    for (int j = 0; j <= L; ++j) {
        vector<int> nxt(Q.size() + 1, 0);
        for (int k = 0; k < (int)Q.size(); ++k) {
            // multiply by (x - j)
            nxt[k + 1] = addMod(nxt[k + 1], Q[k]);
            nxt[k] = subMod(nxt[k], mulMod(j, Q[k]));
        }
        Q.swap(nxt);
    }

    vector<int> w(L + 1, 0);
    vector<int> quot(L + 1, 0);

    for (int i = 0; i <= L; ++i) {
        // Synthetic division Q(x)/(x-i)
        quot[L] = Q[L + 1];
        for (int k = L - 1; k >= 0; --k) {
            quot[k] = addMod(Q[k + 1], mulMod(i, quot[k + 1]));
        }

        long long Lval = 0;
        for (int k = 0; k <= L; ++k) {
            Lval += (long long)quot[k] * fact_[k] % MOD;
            if (Lval >= (1LL << 62)) Lval %= MOD;
        }
        Lval %= MOD;

        // Q'(i) = i! * (-1)^(L-i) * (L-i)!
        int invDen = mulMod(invFact_[i], invFact_[L - i]);
        if ((L - i) & 1) invDen = (invDen == 0 ? 0 : MOD - invDen);

        w[i] = mulMod(Lval, invDen);
    }

    return w;
}

/* ---------------- Small-degree direct patterns ---------------- */

// Number of alternating words over A,B with counts r,s.
long long altCount2(int r, int s) {
    if (r == 0 && s == 0) return 1;
    if (r == 0 || s == 0) return (r + s <= 1 ? 1 : 0);
    if (r == s) return 2;
    if (abs(r - s) == 1) return 1;
    return 0;
}

// Number of alternating words over A,B with counts r,s ending not in A.
long long endNotA2(int r, int s) {
    if (r == 0 && s == 0) return 1;
    if (s == 0) return 0;
    if (s == r || s == r + 1) return 1;
    return 0;
}

// Number of valid words over A,B,C with one C, counts (r,s,1).
long long pattern3WithOneC(int r, int s) {
    int d = r - s;
    if (d < -2 || d > 2) return 0;

    long long ans = 0;

    for (int dL = -1; dL <= 1; ++dL) {
        int dR = d - dL;
        if (dR < -1 || dR > 1) continue;

        int lo = max(0, dL);
        int hi = min(r, s + dL);
        if (lo > hi) continue;

        long long baseL = (dL == 0 ? 2 : 1);
        long long baseR = (dR == 0 ? 2 : 1);
        long long base = baseL * baseR;

        long long cnt = hi - lo + 1;
        ans += base * cnt;

        // Boundary i=0 may make the left segment empty.
        if (dL == 0 && lo <= 0 && 0 <= hi) {
            long long actual = 1;
            if (dR == 0) {
                int rR = r;
                actual *= (rR == 0 ? 1 : 2);
            }
            ans += actual - base;
        }

        // Boundary i=r may make the right segment empty.
        if (dR == 0 && lo <= r && r <= hi) {
            long long actual = 1;
            if (dL == 0) {
                actual *= (r == 0 ? 1 : 2);
            }
            if (!(dL == 0 && r == 0)) {
                ans += actual - base;
            }
        }
    }

    return ans;
}

// Valid words over A,B,C with one C, counts (r,s,1), ending not in A.
long long pattern3WithOneCEndNotA(int r, int s) {
    int d = r - s;
    if (d < -2 || d > 1) return 0;

    long long ans = 0;

    // Right segment must either be empty/equal (dR=0) or have one extra B (dR=-1).
    for (int dR : {0, -1}) {
        int dL = d - dR;
        if (dL < -1 || dL > 1) continue;

        int lo = max(0, dL);
        int hi = min(r, s + dL);
        if (lo > hi) continue;

        long long baseL = (dL == 0 ? 2 : 1);
        long long cnt = hi - lo + 1;
        ans += baseL * cnt;

        if (dL == 0 && lo <= 0 && 0 <= hi) {
            ans += 1 - 2; // left empty instead of factor 2
        }
    }

    return ans;
}

/* ---------------- Main per-node DP ---------------- */

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cin >> N;

    vector<vector<int>> adj(N + 1);
    for (int i = 0; i < N - 1; ++i) {
        int x, y;
        cin >> x >> y;
        adj[x].push_back(y);
        adj[y].push_back(x);
    }

    // Precompute factorials, inverses, combinations and falling factorials.
    fact_[0] = 1;
    for (int i = 1; i <= N + 1; ++i) fact_[i] = mulMod(fact_[i - 1], i);

    invFact_[N + 1] = modPow(fact_[N + 1], MOD - 2);
    for (int i = N + 1; i >= 1; --i)
        invFact_[i - 1] = mulMod(invFact_[i], i);

    invNum_[1] = 1;
    for (int i = 2; i <= N + 2; ++i)
        invNum_[i] = MOD - mulMod(MOD / i, invNum_[MOD % i]);

    for (int i = 0; i <= N + 1; ++i) {
        comb_[i][0] = comb_[i][i] = 1;
        for (int j = 1; j < i; ++j) {
            comb_[i][j] = addMod(comb_[i - 1][j - 1], comb_[i - 1][j]);
        }
    }

    for (int a = 0; a <= N; ++a) {
        falling_[a][0] = 1;
        for (int r = 1; r <= a; ++r) {
            falling_[a][r] = mulMod(falling_[a][r - 1], a - r + 1);
        }
        for (int r = a + 1; r <= N; ++r) falling_[a][r] = 0;
    }

    // Root the tree at 1.
    vector<int> parent(N + 1, 0), order;
    order.reserve(N);

    vector<int> stack_;
    stack_.push_back(1);
    parent[1] = -1;

    while (!stack_.empty()) {
        int u = stack_.back();
        stack_.pop_back();
        order.push_back(u);

        for (int v : adj[u]) {
            if (v == parent[u]) continue;
            parent[v] = u;
            stack_.push_back(v);
        }
    }

    vector<vector<int>> children(N + 1);
    for (int v = 2; v <= N; ++v) {
        children[parent[v]].push_back(v);
    }

    vector<int> sz(N + 1, 0);
    vector<vector<int>> dp(N + 1);

    // Bottom-up.
    for (int oi = N - 1; oi >= 0; --oi) {
        int u = order[oi];

        sz[u] = 1;
        for (int v : children[u]) sz[u] += sz[v];
        int S = sz[u];

        int degChildren = (int)children[u].size();
        vector<int> cur(S + 1, 0);

        // Leaf.
        if (degChildren == 0) {
            cur[0] = 1;
            cur[1] = 1;
            dp[u] = move(cur);
            continue;
        }

        // Shortcut: all children are leaves. All vertices are distinct categories.
        bool allLeafChildren = true;
        for (int v : children[u]) {
            if (sz[v] != 1) {
                allLeafChildren = false;
                break;
            }
        }
        if (allLeafChildren) {
            for (int m = 0; m <= S; ++m) {
                cur[m] = (m <= S ? falling_[S][m] : 0);
            }
            dp[u] = move(cur);
            continue;
        }

        // Direct case: one child.
        if (degChildren == 1) {
            int v = children[u][0];
            int a = sz[v];

            cur[0] = 1;
            cur[1] = S;
            if (S >= 2) cur[2] = addMod(cur[2], 2LL * a % MOD);
            if (S >= 3) cur[3] = addMod(cur[3], mulMod(a, a - 1));

            // Suffix in the only child.
            for (int s = 2; s <= a; ++s) {
                int val = (s < (int)dp[v].size() ? dp[v][s] : 0);
                if (val == 0) continue;

                int b = a - s;

                cur[s] = addMod(cur[s], val); // empty prefix
                if (s + 1 <= S) cur[s + 1] = addMod(cur[s + 1], val); // [root]
                if (s + 2 <= S) {
                    cur[s + 2] = addMod(cur[s + 2], mulMod(val, b)); // [child, root]
                }
            }

            dp[u] = move(cur);
            continue;
        }

        // Direct case: two children.
        if (degChildren == 2) {
            int v1 = children[u][0];
            int v2 = children[u][1];
            int a = sz[v1], b = sz[v2];

            cur[0] = 1;

            // Cross sequences over capacities a, b, 1 (root).
            for (int rB = 0; rB <= b; ++rB) {
                int loA = max(0, rB - 2);
                int hiA = min(a, rB + 2);

                for (int rA = loA; rA <= hiA; ++rA) {
                    long long ways = (long long)falling_[a][rA] * falling_[b][rB] % MOD;

                    long long p0 = altCount2(rA, rB);
                    if (p0) {
                        int len = rA + rB;
                        cur[len] = addMod(cur[len], int(ways * (p0 % MOD) % MOD));
                    }

                    long long p1 = pattern3WithOneC(rA, rB);
                    if (p1) {
                        int len = rA + rB + 1;
                        if (len <= S)
                            cur[len] = addMod(cur[len], int(ways * (p1 % MOD) % MOD));
                    }
                }
            }

            // Suffix in v1.
            for (int s = 2; s <= a; ++s) {
                int av = (s < (int)dp[v1].size() ? dp[v1][s] : 0);
                if (av == 0) continue;

                int x = a - s;
                int rBLimit = min(b, x + 2);

                for (int rB = 0; rB <= rBLimit; ++rB) {
                    int loX = max(0, rB - 2);
                    int hiX = min(x, rB + 2);

                    for (int rX = loX; rX <= hiX; ++rX) {
                        long long w = (long long)falling_[x][rX] * falling_[b][rB] % MOD;
                        w = w * av % MOD;

                        long long q0 = endNotA2(rX, rB);
                        if (q0) {
                            int m = s + rX + rB;
                            if (m <= S) cur[m] = addMod(cur[m], int(w * (q0 % MOD) % MOD));
                        }

                        long long q1 = pattern3WithOneCEndNotA(rX, rB);
                        if (q1) {
                            int m = s + rX + rB + 1;
                            if (m <= S) cur[m] = addMod(cur[m], int(w * (q1 % MOD) % MOD));
                        }
                    }
                }
            }

            // Suffix in v2.
            for (int s = 2; s <= b; ++s) {
                int av = (s < (int)dp[v2].size() ? dp[v2][s] : 0);
                if (av == 0) continue;

                int y = b - s;
                int rALimit = min(a, y + 2);

                for (int rA = 0; rA <= rALimit; ++rA) {
                    int loY = max(0, rA - 2);
                    int hiY = min(y, rA + 2);

                    for (int rY = loY; rY <= hiY; ++rY) {
                        long long w = (long long)falling_[y][rY] * falling_[a][rA] % MOD;
                        w = w * av % MOD;

                        // Here suffix category is B; "ending not B" by symmetry.
                        long long q0 = endNotA2(rY, rA);
                        if (q0) {
                            int m = s + rA + rY;
                            if (m <= S) cur[m] = addMod(cur[m], int(w * (q0 % MOD) % MOD));
                        }

                        long long q1 = pattern3WithOneCEndNotA(rY, rA);
                        if (q1) {
                            int m = s + rA + rY + 1;
                            if (m <= S) cur[m] = addMod(cur[m], int(w * (q1 % MOD) % MOD));
                        }
                    }
                }
            }

            dp[u] = move(cur);
            continue;
        }

        /* ---------- General case: at least 3 children ---------- */

        // Group children by subtree size.
        map<int, int> countBySize;
        map<int, vector<int>> aggBySize;

        int maxCat = 1; // root category singleton
        for (int v : children[u]) {
            int a = sz[v];
            maxCat = max(maxCat, a);
            countBySize[a]++;

            if (a >= 2) {
                if (!aggBySize.count(a)) aggBySize[a] = vector<int>(a + 1, 0);
                auto &agg = aggBySize[a];
                for (int s = 2; s <= a; ++s) {
                    if (s < (int)dp[v].size()) {
                        agg[s] = addMod(agg[s], dp[v][s]);
                    }
                }
            }
        }

        int others = S - maxCat;
        int maxValidOther = 2 * others + 1;
        int Efull = (maxCat <= others + 1 ? S : min(S, maxValidOther));

        bool useSeparateDominant = (Efull <= 40 && Efull < S);

        if (useSeparateDominant) {
            // Evaluate prefix polynomials only up to Efull, then shift suffix lengths afterward.
            int E = Efull;
            vector<int> weights = evaluationWeights(E);

            int maxSizeNeeded = maxCat;
            // qacc for each class a >= 2 and b=0..a-2
            struct ClassData {
                int a;
                int count;
                vector<int> agg;
                vector<int> qacc; // flattened (a-1) x (E+1)
            };

            vector<ClassData> classes;
            for (auto &kv : aggBySize) {
                int a = kv.first;
                ClassData cd;
                cd.a = a;
                cd.count = countBySize[a];
                cd.agg = kv.second;
                cd.qacc.assign((a - 1) * (E + 1), 0);
                classes.push_back(move(cd));
            }

            // Capacity-1 count includes root.
            int count1 = 1;
            if (countBySize.count(1)) count1 += countBySize[1];

            for (int t = 0; t <= E; ++t) {
                int w = weights[t];
                if (w == 0) continue;

                // Laguerre values at t.
                vector<int> lag(maxSizeNeeded + 1, 0);
                lag[0] = 1;
                if (maxSizeNeeded >= 1) lag[1] = subMod(1, t);

                for (int n = 1; n < maxSizeNeeded; ++n) {
                    long long coef = (2LL * n + 1 - t) % MOD;
                    if (coef < 0) coef += MOD;

                    long long val = coef * lag[n] % MOD;
                    val -= (long long)n * lag[n - 1] % MOD;
                    val %= MOD;
                    if (val < 0) val += MOD;

                    lag[n + 1] = mulMod(val, invNum_[n + 1]);
                }

                vector<int> H(maxSizeNeeded + 1, 0), D(maxSizeNeeded + 1, 0);
                for (int r = 1; r <= maxSizeNeeded; ++r) {
                    int diff = subMod(lag[r], lag[r - 1]);
                    H[r] = (r & 1) ? (diff == 0 ? 0 : MOD - diff) : diff;

                    // H_r'(t) = (-1)^(r-1) L_{r-1}(t)
                    int hp = lag[r - 1];
                    if (((r - 1) & 1) && hp != 0) hp = MOD - hp;
                    D[r] = subMod(H[r], hp);
                }

                auto makeG = [&](int a) {
                    int d = min(a, E);
                    vector<int> g(d + 1, 0);
                    g[0] = 1;
                    for (int r = 1; r <= d; ++r) {
                        g[r] = mulMod(falling_[a][r], H[r]);
                    }
                    return g;
                };

                vector<vector<int>> prodParts;

                // Capacity 1 classes (children leaves + root).
                vector<int> g1 = makeG(1);
                prodParts.push_back(polyPower(g1, 1, count1, E));

                // Other class powers for full product P.
                for (auto &cd : classes) {
                    vector<int> ga = makeG(cd.a);
                    prodParts.push_back(polyPower(ga, min(cd.a, E), cd.count, E));
                }

                vector<int> P = polyProduct(prodParts, E);

                // Accumulate full cross sequences B.
                for (int m = 0; m < (int)P.size() && m <= E; ++m) {
                    cur[m] = addMod(cur[m], mulMod(w, P[m]));
                }

                // For each class, divide P by g_a to get H_a = others.
                for (auto &cd : classes) {
                    int a = cd.a;
                    vector<int> ga = makeG(a);
                    vector<int> Hother = polyDivideSeries(P, ga, E);

                    for (int b = 0; b <= a - 2; ++b) {
                        int s = a - b;
                        if (s >= (int)cd.agg.size() || cd.agg[s] == 0) continue;

                        vector<int> hb(E + 1, 0);
                        hb[0] = 1;
                        int lim = min(b, E);
                        for (int r = 1; r <= lim; ++r) {
                            hb[r] = mulMod(falling_[b][r], D[r]);
                        }

                        vector<int> Q = polyMul(Hother, hb, E);
                        int base = b * (E + 1);

                        for (int p = 0; p <= E && p < (int)Q.size(); ++p) {
                            cd.qacc[base + p] =
                                addMod(cd.qacc[base + p], mulMod(w, Q[p]));
                        }
                    }
                }
            }

            // Shift the obtained prefix polynomials by suffix length.
            for (auto &cd : classes) {
                int a = cd.a;
                for (int b = 0; b <= a - 2; ++b) {
                    int s = a - b;
                    int aggVal = (s < (int)cd.agg.size() ? cd.agg[s] : 0);
                    if (aggVal == 0) continue;

                    int base = b * (E + 1);
                    for (int p = 0; p <= E; ++p) {
                        int qv = cd.qacc[base + p];
                        if (qv == 0) continue;
                        int m = s + p;
                        if (m <= S) {
                            cur[m] = addMod(cur[m], mulMod(aggVal, qv));
                        }
                    }
                }
            }

            dp[u] = move(cur);
            continue;
        }

        /* ---------- Grouped evaluation up to full size S ---------- */

        int L = S;
        vector<int> weights = evaluationWeights(L);

        int maxClass = 1;
        for (auto &kv : countBySize) maxClass = max(maxClass, kv.first);

        struct GroupClass {
            int a;
            int count;
            vector<int> agg;
            vector<int> U; // U[s] = agg[s] * fact[a-s]
        };

        vector<GroupClass> classes;
        for (auto &kv : aggBySize) {
            int a = kv.first;
            GroupClass gc;
            gc.a = a;
            gc.count = countBySize[a];
            gc.agg = kv.second;
            gc.U.assign(a + 1, 0);

            for (int s = 2; s <= a; ++s) {
                gc.U[s] = mulMod(gc.agg[s], fact_[a - s]);
            }
            classes.push_back(move(gc));
        }

        int count1 = 1;
        if (countBySize.count(1)) count1 += countBySize[1];

        for (int t = 0; t <= L; ++t) {
            int w = weights[t];
            if (w == 0) continue;

            // Laguerre values.
            vector<int> lag(maxClass + 1, 0);
            lag[0] = 1;
            if (maxClass >= 1) lag[1] = subMod(1, t);

            for (int n = 1; n < maxClass; ++n) {
                long long coef = (2LL * n + 1 - t) % MOD;
                if (coef < 0) coef += MOD;

                long long val = coef * lag[n] % MOD;
                val -= (long long)n * lag[n - 1] % MOD;
                val %= MOD;
                if (val < 0) val += MOD;

                lag[n + 1] = mulMod(val, invNum_[n + 1]);
            }

            vector<int> H(maxClass + 1, 0), D(maxClass + 1, 0);
            D[0] = 0;
            for (int r = 1; r <= maxClass; ++r) {
                int diff = subMod(lag[r], lag[r - 1]);
                H[r] = (r & 1) ? (diff == 0 ? 0 : MOD - diff) : diff;

                int hp = lag[r - 1];
                if (((r - 1) & 1) && hp != 0) hp = MOD - hp;
                D[r] = subMod(H[r], hp);
            }

            auto makeG = [&](int a) {
                int d = min(a, L);
                vector<int> g(d + 1, 0);
                g[0] = 1;
                for (int r = 1; r <= d; ++r) {
                    g[r] = mulMod(falling_[a][r], H[r]);
                }
                return g;
            };

            // PdivD = g_1^count1 * product_{classes a>=2} g_a^(count-1)
            vector<vector<int>> pdivParts;
            vector<int> g1 = makeG(1);
            pdivParts.push_back(polyPower(g1, 1, count1, L));

            vector<pair<vector<int>, vector<int>>> rationalPairs; // (R_a, g_a)
            vector<vector<int>> gCache;
            gCache.reserve(classes.size());

            vector<int> Dvec(maxClass + 1, 0);
            for (int r = 1; r <= maxClass; ++r) Dvec[r] = D[r];

            for (int ci = 0; ci < (int)classes.size(); ++ci) {
                auto &gc = classes[ci];
                int a = gc.a;

                vector<int> ga = makeG(a);
                gCache.push_back(ga);

                if (gc.count >= 2) {
                    pdivParts.push_back(polyPower(ga, min(a, L), gc.count - 1, L));
                }

                // R_a[m] = agg[m] + invFact[a-m] * conv(U_a, D)[m], m<=a
                vector<int> conv = polyMul(gc.U, Dvec, a);
                vector<int> R(a + 1, 0);

                for (int m = 2; m <= a; ++m) {
                    int cval = (m < (int)conv.size() ? conv[m] : 0);
                    int extra = mulMod(cval, invFact_[a - m]);
                    R[m] = addMod(gc.agg[m], extra);
                }

                rationalPairs.push_back({move(R), ga});
            }

            vector<int> PdivD = polyProduct(pdivParts, L);

            vector<int> Dden{1};
            vector<int> Nnum{0};

            if (!rationalPairs.empty()) {
                // Combine fractions R_a / g_a using a Huffman-style merge.
                struct RatNode {
                    vector<int> N, D;
                };

                vector<RatNode> pool;
                pool.reserve(2 * rationalPairs.size() + 5);

                priority_queue<pair<int,int>,
                               vector<pair<int,int>>,
                               greater<pair<int,int>>> pq;

                for (auto &pr : rationalPairs) {
                    RatNode rn;
                    rn.N = move(pr.first);
                    rn.D = move(pr.second);
                    int id = (int)pool.size();
                    pool.push_back(move(rn));
                    pq.push({(int)pool[id].D.size(), id});
                }

                while (pq.size() > 1) {
                    auto [s1, i1] = pq.top(); pq.pop();
                    auto [s2, i2] = pq.top(); pq.pop();

                    // N = N1*D2 + N2*D1
                    vector<int> n1d2 = polyMul(pool[i1].N, pool[i2].D, L);
                    vector<int> n2d1 = polyMul(pool[i2].N, pool[i1].D, L);
                    vector<int> Nnew = polyAdd(n1d2, n2d1, L);

                    vector<int> Dnew = polyMul(pool[i1].D, pool[i2].D, L);

                    RatNode rn;
                    rn.N = move(Nnew);
                    rn.D = move(Dnew);

                    int id = (int)pool.size();
                    pool.push_back(move(rn));
                    pq.push({(int)pool[id].D.size(), id});
                }

                int id = pq.top().second;
                Dden = move(pool[id].D);
                Nnum = move(pool[id].N);
            }

            vector<int> P = polyMul(PdivD, Dden, L);
            vector<int> Suf;
            if (!(Nnum.size() == 1 && Nnum[0] == 0)) {
                Suf = polyMul(PdivD, Nnum, L);
            }

            for (int m = 0; m <= L; ++m) {
                int val = (m < (int)P.size() ? P[m] : 0);
                if (m < (int)Suf.size()) val = addMod(val, Suf[m]);
                if (val != 0) cur[m] = addMod(cur[m], mulMod(w, val));
            }
        }

        dp[u] = move(cur);
    }

    cout << dp[1][N] % MOD << '\n';
    return 0;
}

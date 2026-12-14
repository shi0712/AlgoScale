#include <bits/stdc++.h>
using namespace std;

static constexpr int MOD = 1000000007;

static inline int addmod(int a, int b) {
    int s = a + b;
    if (s >= MOD) s -= MOD;
    return s;
}

static inline int submod(int a, int b) {
    int s = a - b;
    if (s < 0) s += MOD;
    return s;
}

static inline int mulmod(int a, int b) {
    return int((long long)a * b % MOD);
}

static inline int negmod(int a) {
    return a == 0 ? 0 : MOD - a;
}

static inline int dot3(int a0, int a1, int a2, int b0, int b1, int b2) {
    unsigned long long s =
        (unsigned long long)a0 * b0 +
        (unsigned long long)a1 * b1 +
        (unsigned long long)a2 * b2;
    return int(s % MOD);
}

static int modpow(int a, long long e) {
    long long r = 1, x = a;
    while (e > 0) {
        if (e & 1) r = r * x % MOD;
        x = x * x % MOD;
        e >>= 1;
    }
    return int(r);
}

class BatchSegTree {
public:
    static constexpr int B = 64;

    int m;
    int curB;
    vector<int> sum;
    vector<int> lazy;
    vector<unsigned char> has;
    vector<unsigned char> rowMask;

    explicit BatchSegTree(int m_) : m(m_), curB(B) {
        int sz = 4 * m + 10;
        sum.assign((size_t)sz * B * 3, 0);
        lazy.assign((size_t)sz * B * 9, 0);
        has.assign(sz, 0);
        rowMask.assign(sz, 0);
    }

    void setCurB(int b) { curB = b; }

    void reset() {
        fill(sum.begin(), sum.end(), 0);
        fill(has.begin(), has.end(), 0);
        // lazy values are ignored when has[node] == 0
    }

    inline int* sumPtr(int node, int b) {
        return &sum[((size_t)node * B + b) * 3];
    }

    inline int* lazyPtr(int node, int b) {
        return &lazy[((size_t)node * B + b) * 9];
    }

    void pull(int node) {
        int lc = node << 1, rc = lc | 1;
        for (int b = 0; b < curB; ++b) {
            int* dst = sumPtr(node, b);
            int* a = sumPtr(lc, b);
            int* c = sumPtr(rc, b);
            dst[0] = addmod(a[0], c[0]);
            dst[1] = addmod(a[1], c[1]);
            dst[2] = addmod(a[2], c[2]);
        }
    }

    // type: 0 = left (< l), 1 = middle (l < t < s), 2 = right (> s)
    void applySparse(int node, int type, bool internal,
                     const int* alpha, const int* beta, int d) {
        for (int b = 0; b < curB; ++b) {
            int* v = sumPtr(node, b);
            int v0 = v[0], v1 = v[1], v2 = v[2];

            if (type == 0) { // LEFT
                v[0] = mulmod(d, v2);
                v[1] = 0;
                v[2] = 0;
            } else if (type == 2) { // RIGHT
                int t = addmod(v1, v2);
                v[0] = 0;
                v[1] = mulmod(d, v0);
                v[2] = mulmod(d, t);
            } else { // MIDDLE
                int al = alpha[b];
                int be = beta[b];
                int t = addmod(v1, v2);
                v[0] = mulmod(be, v2);
                v[1] = mulmod(al, v0);
                v[2] = mulmod(al, t);
            }
        }

        if (!internal) return;

        if (!has[node]) {
            for (int b = 0; b < curB; ++b) {
                int* L = lazyPtr(node, b);
                fill(L, L + 9, 0);
                if (type == 0) {
                    L[2] = d;
                } else if (type == 2) {
                    L[3] = d;
                    L[7] = d;
                    L[8] = d;
                } else {
                    int al = alpha[b];
                    int be = beta[b];
                    L[2] = be;
                    L[3] = al;
                    L[7] = al;
                    L[8] = al;
                }
            }
            has[node] = 1;
            if (type == 0) rowMask[node] = 1;
            else if (type == 2) rowMask[node] = 6;
            else rowMask[node] = 7;
        } else {
            int oldMask = rowMask[node];
            int newMask = 0;

            if (type == 0) {
                newMask = (oldMask & 4) ? 1 : 0;
            } else if (type == 2) {
                newMask = 0;
                if (oldMask & 1) newMask |= 2;
                if (oldMask & 6) newMask |= 4;
            } else {
                newMask = 0;
                if (oldMask & 4) newMask |= 1;
                if (oldMask & 1) newMask |= 2;
                if (oldMask & 6) newMask |= 4;
            }

            for (int b = 0; b < curB; ++b) {
                int* L = lazyPtr(node, b);
                int old[9];
                memcpy(old, L, sizeof(old));
                int nw[9] = {0,0,0,0,0,0,0,0,0};

                if (type == 0) {
                    for (int c = 0; c < 3; ++c)
                        nw[c] = mulmod(d, old[6 + c]);
                } else if (type == 2) {
                    for (int c = 0; c < 3; ++c) {
                        nw[3 + c] = mulmod(d, old[c]);
                        nw[6 + c] = mulmod(d, addmod(old[3 + c], old[6 + c]));
                    }
                } else {
                    int al = alpha[b];
                    int be = beta[b];
                    for (int c = 0; c < 3; ++c) {
                        nw[c] = mulmod(be, old[6 + c]);
                        nw[3 + c] = mulmod(al, old[c]);
                        nw[6 + c] = mulmod(al, addmod(old[3 + c], old[6 + c]));
                    }
                }
                memcpy(L, nw, sizeof(nw));
            }
            rowMask[node] = (unsigned char)newMask;
        }
    }

    void applyParentToChild(int child, int parent, bool childInternal) {
        int pm = rowMask[parent];

        // Transform child sum by parent lazy matrix.
        for (int b = 0; b < curB; ++b) {
            int* p = lazyPtr(parent, b);
            int* v = sumPtr(child, b);
            int v0 = v[0], v1 = v[1], v2 = v[2];
            int n0 = 0, n1 = 0, n2 = 0;

            if (pm & 1) n0 = dot3(p[0], p[1], p[2], v0, v1, v2);
            if (pm & 2) n1 = dot3(p[3], p[4], p[5], v0, v1, v2);
            if (pm & 4) n2 = dot3(p[6], p[7], p[8], v0, v1, v2);

            v[0] = n0;
            v[1] = n1;
            v[2] = n2;
        }

        if (!childInternal) return;

        if (!has[child]) {
            for (int b = 0; b < curB; ++b) {
                int* p = lazyPtr(parent, b);
                int* c = lazyPtr(child, b);
                memcpy(c, p, 9 * sizeof(int));
            }
            has[child] = 1;
            rowMask[child] = (unsigned char)pm;
        } else {
            int cm = rowMask[child];
            for (int b = 0; b < curB; ++b) {
                int* p = lazyPtr(parent, b);
                int* c = lazyPtr(child, b);
                int nc[9] = {0,0,0,0,0,0,0,0,0};

                if (pm & 1) {
                    for (int col = 0; col < 3; ++col)
                        nc[col] = dot3(p[0], p[1], p[2],
                                       c[col], c[3 + col], c[6 + col]);
                }
                if (pm & 2) {
                    for (int col = 0; col < 3; ++col)
                        nc[3 + col] = dot3(p[3], p[4], p[5],
                                           c[col], c[3 + col], c[6 + col]);
                }
                if (pm & 4) {
                    for (int col = 0; col < 3; ++col)
                        nc[6 + col] = dot3(p[6], p[7], p[8],
                                           c[col], c[3 + col], c[6 + col]);
                }
                memcpy(c, nc, sizeof(nc));
            }
            int nm = (pm == 0 || cm == 0) ? 0 : pm;
            rowMask[child] = (unsigned char)nm;
        }
    }

    void push(int node, int L, int R) {
        if (!has[node]) return;
        int mid = (L + R) >> 1;
        int lc = node << 1, rc = lc | 1;

        applyParentToChild(lc, node, L < mid);
        applyParentToChild(rc, node, mid + 1 < R);

        has[node] = 0;
        rowMask[node] = 0;
    }

    void initPoint(int node, int L, int R, int idx) {
        if (L == R) {
            for (int b = 0; b < curB; ++b) {
                int* v = sumPtr(node, b);
                v[0] = 0;
                v[1] = 0;
                v[2] = 1;
            }
            return;
        }
        int mid = (L + R) >> 1;
        if (idx <= mid) initPoint(node << 1, L, mid, idx);
        else initPoint(node << 1 | 1, mid + 1, R, idx);
        pull(node);
    }

    // Returns sum over keys [0..idx] in pref, and value at idx in point.
    void collect(int node, int L, int R, int idx, int* pref, int* point) {
        if (L == R) {
            for (int b = 0; b < curB; ++b) {
                int* v = sumPtr(node, b);
                int* pr = pref + b * 3;
                int* pt = point + b * 3;
                pr[0] = addmod(pr[0], v[0]);
                pr[1] = addmod(pr[1], v[1]);
                pr[2] = addmod(pr[2], v[2]);
                pt[0] = v[0];
                pt[1] = v[1];
                pt[2] = v[2];
            }
            return;
        }

        push(node, L, R);
        int mid = (L + R) >> 1;
        if (idx <= mid) {
            collect(node << 1, L, mid, idx, pref, point);
        } else {
            int lc = node << 1;
            for (int b = 0; b < curB; ++b) {
                int* v = sumPtr(lc, b);
                int* pr = pref + b * 3;
                pr[0] = addmod(pr[0], v[0]);
                pr[1] = addmod(pr[1], v[1]);
                pr[2] = addmod(pr[2], v[2]);
            }
            collect(node << 1 | 1, mid + 1, R, idx, pref, point);
        }
    }

    void updateStep(int node, int L, int R,
                    int il, int is,
                    const int* alpha, const int* beta, int d,
                    const int* corrL, const int* corrS) {
        if (R < il) {
            applySparse(node, 0, L < R, alpha, beta, d);
            return;
        }
        if (L > is) {
            applySparse(node, 2, L < R, alpha, beta, d);
            return;
        }
        if (L > il && R < is) {
            applySparse(node, 1, L < R, alpha, beta, d);
            return;
        }
        if (L == R) {
            // Boundary leaf: il or is. Apply middle base then correction.
            applySparse(node, 1, false, alpha, beta, d);
            const int* corr = (L == il) ? corrL : corrS;
            for (int b = 0; b < curB; ++b) {
                int* v = sumPtr(node, b);
                const int* c = corr + b * 3;
                v[0] = addmod(v[0], c[0]);
                v[1] = addmod(v[1], c[1]);
                v[2] = addmod(v[2], c[2]);
            }
            return;
        }

        if (has[node]) push(node, L, R);
        int mid = (L + R) >> 1;
        updateStep(node << 1, L, mid, il, is, alpha, beta, d, corrL, corrS);
        updateStep(node << 1 | 1, mid + 1, R, il, is, alpha, beta, d, corrL, corrS);
        pull(node);
    }

    // Final traversal carrying ancestor transforms.
    // A is an array of curB matrices (9 ints each), if !AisId.
    void finalDfs(int node, int L, int R,
                  const int* A, int amask, bool AisId,
                  const int* weights, int D, int start,
                  int* acc) {
        if (L == R) {
            for (int b = 0; b < curB; ++b) {
                int* v = sumPtr(node, b);
                int v0 = v[0], v1 = v[1], v2 = v[2];
                int n0 = v0, n1 = v1, n2 = v2;

                if (!AisId) {
                    const int* a = A + b * 9;
                    n0 = (amask & 1) ? dot3(a[0], a[1], a[2], v0, v1, v2) : 0;
                    n1 = (amask & 2) ? dot3(a[3], a[4], a[5], v0, v1, v2) : 0;
                    n2 = (amask & 4) ? dot3(a[6], a[7], a[8], v0, v1, v2) : 0;
                }

                int val = addmod(addmod(n0, n1), n2);
                if (val != 0) {
                    int w = weights[(size_t)L * D + (start + b)];
                    if (w != 0) {
                        acc[b] = addmod(acc[b], mulmod(val, w));
                    }
                }
            }
            return;
        }

        if (!AisId && amask == 0) return;

        const int* childA = A;
        int childMask = amask;
        bool childIsId = AisId;

        if (has[node]) {
            if (AisId) {
                childA = &lazy[(size_t)node * B * 9];
                childMask = rowMask[node];
                childIsId = false;
            } else {
                int lm = rowMask[node];
                int temp[B * 9];

                for (int b = 0; b < curB; ++b) {
                    const int* a = A + b * 9;
                    int* lp = lazyPtr(node, b);
                    int* out = temp + b * 9;
                    fill(out, out + 9, 0);

                    if (amask & 1) {
                        for (int col = 0; col < 3; ++col)
                            out[col] = dot3(a[0], a[1], a[2],
                                            lp[col], lp[3 + col], lp[6 + col]);
                    }
                    if (amask & 2) {
                        for (int col = 0; col < 3; ++col)
                            out[3 + col] = dot3(a[3], a[4], a[5],
                                                lp[col], lp[3 + col], lp[6 + col]);
                    }
                    if (amask & 4) {
                        for (int col = 0; col < 3; ++col)
                            out[6 + col] = dot3(a[6], a[7], a[8],
                                                lp[col], lp[3 + col], lp[6 + col]);
                    }
                }

                childA = temp;
                childMask = (amask != 0 && lm != 0) ? amask : 0;
                childIsId = false;

                int mid = (L + R) >> 1;
                finalDfs(node << 1, L, mid, childA, childMask, childIsId,
                         weights, D, start, acc);
                finalDfs(node << 1 | 1, mid + 1, R, childA, childMask, childIsId,
                         weights, D, start, acc);
                return;
            }
        }

        int mid = (L + R) >> 1;
        finalDfs(node << 1, L, mid, childA, childMask, childIsId,
                 weights, D, start, acc);
        finalDfs(node << 1 | 1, mid + 1, R, childA, childMask, childIsId,
                 weights, D, start, acc);
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int T;
    cin >> T;

    while (T--) {
        int n;
        cin >> n;

        vector<long long> l(n), r(n), s(n);
        for (int i = 0; i < n; ++i) cin >> l[i];
        for (int i = 0; i < n; ++i) cin >> r[i];

        long long M = 0;
        int totalWays = 1;
        vector<long long> d(n);

        for (int i = 0; i < n; ++i) {
            s[i] = r[i] + 1;
            d[i] = r[i] - l[i] + 1;
            M = max(M, r[i]);
            totalWays = mulmod(totalWays, int(d[i] % MOD));
        }

        // Coordinate-compressed knot keys.
        vector<long long> keys;
        keys.reserve(2 * n + 1);
        keys.push_back(0);
        for (int i = 0; i < n; ++i) {
            keys.push_back(l[i]);
            keys.push_back(s[i]);
        }
        sort(keys.begin(), keys.end());
        keys.erase(unique(keys.begin(), keys.end()), keys.end());

        int m = (int)keys.size();
        vector<int> idxL(n), idxS(n);
        for (int i = 0; i < n; ++i) {
            idxL[i] = int(lower_bound(keys.begin(), keys.end(), l[i]) - keys.begin());
            idxS[i] = int(lower_bound(keys.begin(), keys.end(), s[i]) - keys.begin());
        }

        int D = n + 1; // evaluation points 0..n
        int N = n + 1; // last prefix-sum interpolation node

        // Factorials.
        int maxFact = n + 3;
        vector<int> fact(maxFact), invfact(maxFact);
        fact[0] = 1;
        for (int i = 1; i < maxFact; ++i)
            fact[i] = mulmod(fact[i - 1], i);
        invfact[maxFact - 1] = modpow(fact[maxFact - 1], MOD - 2);
        for (int i = maxFact - 1; i >= 1; --i)
            invfact[i - 1] = mulmod(invfact[i], i);

        // Lagrange denominators for nodes 0..N (count N+1 = n+2).
        vector<int> invDen(N + 1);
        for (int k = 0; k <= N; ++k) {
            int v = mulmod(invfact[k], invfact[N - k]);
            if ((N - k) & 1) v = negmod(v);
            invDen[k] = v;
        }

        // L_j(n+1) for extrapolating P(n+1) from P(0..n).
        vector<int> ext(D);
        for (int j = 0; j <= n; ++j) {
            int v = mulmod(fact[N], mulmod(invfact[j], invfact[N - j]));
            if ((n - j) & 1) v = negmod(v);
            ext[j] = v;
        }

        vector<int> pre(N + 2), suf(N + 2), ell(N + 1), tmpW(D);

        auto calcWeight = [&](long long y, vector<int>& out) {
            long long ym = y % MOD;
            pre[0] = 1;
            for (int k = 0; k <= N; ++k) {
                long long f = ym - k;
                if (f < 0) f += MOD;
                pre[k + 1] = mulmod(pre[k], int(f));
            }

            suf[N + 1] = 1;
            for (int k = N; k >= 0; --k) {
                long long f = ym - k;
                if (f < 0) f += MOD;
                suf[k] = mulmod(suf[k + 1], int(f));
            }

            for (int k = 0; k <= N; ++k) {
                ell[k] = mulmod(mulmod(pre[k], suf[k + 1]), invDen[k]);
            }

            int ellN = ell[N];
            int acc = 0;

            out[0] = mulmod(ellN, ext[0]);

            for (int j = n; j >= 1; --j) {
                acc = addmod(acc, ell[j]);
                int onePlus = addmod(1, ext[j]);
                out[j] = addmod(acc, mulmod(ellN, onePlus));
            }
        };

        vector<int> wM(D);
        calcWeight(M, wM);

        // weights[idx * D + j]:
        // coefficient of P_{key_idx}(j) in sum_{x=key+1}^{M} P_{key_idx}(x).
        vector<int> weights((size_t)m * D, 0);
        for (int idx = 0; idx < m; ++idx) {
            long long t = keys[idx];
            if (t < M) {
                calcWeight(t, tmpW);
                int* dst = &weights[(size_t)idx * D];
                for (int j = 0; j < D; ++j)
                    dst[j] = submod(wM[j], tmpW[j]);
            }
        }

        BatchSegTree seg(m);
        int sumF = 0;

        for (int start = 0; start < D; start += BatchSegTree::B) {
            int curB = min(BatchSegTree::B, D - start);
            seg.setCurB(curB);
            seg.reset();

            // Initially only global key 0 has state 2 = 1.
            int idx0 = int(lower_bound(keys.begin(), keys.end(), 0LL) - keys.begin());
            seg.initPoint(1, 0, m - 1, idx0);

            int alpha[BatchSegTree::B];
            int beta[BatchSegTree::B];
            int prefL[BatchSegTree::B * 3];
            int pointL[BatchSegTree::B * 3];
            int prefS[BatchSegTree::B * 3];
            int pointS[BatchSegTree::B * 3];
            int corrL[BatchSegTree::B * 3];
            int corrS[BatchSegTree::B * 3];

            for (int i = 0; i < n; ++i) {
                for (int b = 0; b < curB; ++b) {
                    long long xi = start + b;
                    long long aa = xi - l[i];
                    aa %= MOD;
                    if (aa < 0) aa += MOD;
                    long long bb = s[i] - xi;
                    bb %= MOD;
                    if (bb < 0) bb += MOD;
                    alpha[b] = int(aa);
                    beta[b] = int(bb);
                }

                fill(prefL, prefL + curB * 3, 0);
                fill(pointL, pointL + curB * 3, 0);
                fill(prefS, prefS + curB * 3, 0);
                fill(pointS, pointS + curB * 3, 0);

                seg.collect(1, 0, m - 1, idxL[i], prefL, pointL);
                seg.collect(1, 0, m - 1, idxS[i], prefS, pointS);

                for (int b = 0; b < curB; ++b) {
                    int* pL = prefL + b * 3;
                    int* vL = pointL + b * 3;
                    int* pS = prefS + b * 3;

                    int q0 = submod(pL[0], vL[0]);
                    int q1 = submod(pL[1], vL[1]);
                    int q2 = submod(pL[2], vL[2]);

                    int al = alpha[b];
                    int cs = negmod(beta[b]); // xi - s

                    int* cL = corrL + b * 3;
                    int* cS = corrS + b * 3;

                    cL[0] = negmod(mulmod(al, q2));
                    cL[1] = mulmod(al, q0);
                    cL[2] = mulmod(al, addmod(q1, q2));

                    cS[0] = mulmod(cs, pS[2]);
                    cS[1] = negmod(mulmod(cs, pS[0]));
                    cS[2] = negmod(mulmod(cs, addmod(pS[1], pS[2])));
                }

                seg.updateStep(1, 0, m - 1,
                               idxL[i], idxS[i],
                               alpha, beta, int(d[i]),
                               corrL, corrS);
            }

            int batchAcc[BatchSegTree::B] = {};
            seg.finalDfs(1, 0, m - 1,
                         nullptr, 7, true,
                         weights.data(), D, start,
                         batchAcc);

            for (int b = 0; b < curB; ++b)
                sumF = addmod(sumF, batchAcc[b]);
        }

        int ans = submod(mulmod(int(M % MOD), totalWays), sumF);
        cout << ans << '\n';
    }

    return 0;
}

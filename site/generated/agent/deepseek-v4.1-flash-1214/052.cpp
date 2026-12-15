#include <bits/stdc++.h>
using namespace std;

using ll = long long;
static const ll NEG = -(1LL << 60);

// Convolve dp with a class of weight g and concave prefix values B[0..M].
// Uses divide-and-conquer optimization (argmax is monotone).
vector<ll> convolveClass(const vector<ll>& dp, int g,
                         const vector<ll>& B, int M, int k) {
    vector<ll> ndp(k + 1, NEG);
    for (int r = 0; r < g && r <= k; ++r) {
        int L = (k - r) / g;
        const ll* dpPtr = dp.data();
        const ll* bPtr = B.data();
        auto evalCol = [&](int row, int col) -> ll {
            ll a = dpPtr[r + col * g];
            if (a == NEG) return NEG;
            return a + bPtr[row - col];
        };
        // iterative or recursive D&C
        auto rec = [&](auto&& self, int rl, int rr, int optL, int optR) -> void {
            if (rl > rr) return;
            int mid = (rl + rr) >> 1;
            int vlo = max(0, mid - M);
            int vhi = mid;
            int lo = max(optL, vlo);
            int hi = min(optR, vhi);
            if (lo > hi) {
                // Should not happen if argmax is monotone; fall back to valid range
                lo = vlo;
                hi = vhi;
            }
            int bestCol = lo;
            ll bestVal = evalCol(mid, lo);
            for (int c = lo + 1; c <= hi; ++c) {
                ll v = evalCol(mid, c);
                if (v > bestVal) {
                    bestVal = v;
                    bestCol = c;
                }
            }
            ndp[r + mid * g] = bestVal;
            self(self, rl, mid - 1, optL, bestCol);
            self(self, mid + 1, rr, bestCol, optR);
        };
        rec(rec, 0, L, 0, L);
    }
    return ndp;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, k;
    if (!(cin >> n >> k)) return 0;

    vector<array<int, 11>> W(n);
    vector<vector<int>> cls(11);
    ll totalP = 0;
    ll totalFull = 0;
    for (int i = 0; i < n; ++i) {
        int p;
        cin >> p;
        W[i].fill(0);
        for (int j = 1; j <= p; ++j) cin >> W[i][j];
        cls[p].push_back(i);
        totalP += p;
        totalFull += W[i][p];
    }

    if (k == 0) {
        cout << 0 << '\n';
        return 0;
    }
    if (totalP <= k) {
        cout << totalFull << '\n';
        return 0;
    }

    // Sort items inside each class by full value descending.
    // Precompute prefix sums of full values.
    vector<vector<int>> order(11);
    vector<vector<ll>> pref(11);
    for (int g = 1; g <= 10; ++g) {
        auto& v = cls[g];
        sort(v.begin(), v.end(), [&](int a, int b) {
            return W[a][g] > W[b][g];
        });
        order[g] = v;
        int s = (int)v.size();
        int maxM = min(s, k / g + 1);
        pref[g].assign(maxM + 1, 0);
        for (int m = 1; m <= maxM; ++m) {
            pref[g][m] = pref[g][m - 1] + W[v[m - 1]][g];
        }
    }

    auto computeDP = [&](int skipClass) -> vector<ll> {
        vector<ll> dp(k + 1, NEG);
        dp[0] = 0;
        for (int h = 1; h <= 10; ++h) {
            if (h == skipClass) continue;
            if (h > k) continue;
            if (order[h].empty()) continue;
            int s = (int)order[h].size();
            int M = min(s, k / h);
            // pref[h] has at least M+1 entries because k/h+1 >= M
            dp = convolveClass(dp, h, pref[h], M, k);
        }
        return dp;
    };

    // Global full knapsack for solutions without a partial item.
    vector<ll> globalDP = computeDP(-1);
    ll answer = 0;
    for (int c = 0; c <= k; ++c) {
        if (globalDP[c] > answer) answer = globalDP[c];
    }

    // Compute E_g for classes g that need exclusion queries.
    vector<ll> cachedGlobal; // used for g > k (class cannot be fully taken)
    bool globalReady = false;

    for (int g = 2; g <= 10; ++g) {
        if (order[g].empty()) continue;
        int maxT = min(g - 1, k);
        if (maxT < 1) continue;

        const vector<ll>* ePtr;
        vector<ll> EgStorage;
        if (g > k) {
            if (!globalReady) {
                cachedGlobal = globalDP;
                globalReady = true;
            }
            ePtr = &cachedGlobal;
        } else {
            EgStorage = computeDP(g);
            ePtr = &EgStorage;
        }
        const vector<ll>& E = *ePtr;

        int s = (int)order[g].size();
        const vector<ll>& P = pref[g];

        for (int t = 1; t <= maxT; ++t) {
            int C = k - t;
            if (C < 0) continue;
            int lim = min(s, C / g);
            int limH = min(s - 1, C / g);
            // F[m] = E[C-mg] + P[m], m=0..lim
            // H[m] = E[C-mg] + P[m+1], m=0..limH
            // prefix max of F, suffix max of H
            vector<ll> prefMaxF(lim + 1);
            ll cur = NEG;
            for (int m = 0; m <= lim; ++m) {
                int c = C - m * g;
                ll val = NEG;
                if (c >= 0 && E[c] != NEG) val = E[c] + P[m];
                if (val > cur) cur = val;
                prefMaxF[m] = cur;
            }
            vector<ll> sufMaxH(limH + 2, NEG);
            for (int m = limH; m >= 0; --m) {
                int c = C - m * g;
                ll val = NEG;
                if (c >= 0 && E[c] != NEG) val = E[c] + P[m + 1];
                sufMaxH[m] = max(sufMaxH[m + 1], val);
            }
            for (int pos = 0; pos < s; ++pos) {
                int idx = order[g][pos];
                ll best = NEG;
                int pfIdx = min(pos, lim);
                best = max(best, prefMaxF[pfIdx]);
                if (pos + 1 <= limH) {
                    ll h = sufMaxH[pos + 1];
                    if (h != NEG) best = max(best, h - W[idx][g]);
                }
                if (best != NEG) {
                    ll cand = best + W[idx][t];
                    if (cand > answer) answer = cand;
                }
            }
        }
    }

    cout << answer << '\n';
    return 0;
}

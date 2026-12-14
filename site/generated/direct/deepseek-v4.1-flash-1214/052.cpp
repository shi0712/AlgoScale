#include <bits/stdc++.h>
using namespace std;

using ll = long long;

static const ll NEG = -4000000000000000LL;
static const ll BIG = 1000000000000LL;
static const ll VALID_THRESHOLD = -100000000000LL;

struct Item {
    int p;
    int w[11];
};

/*
    SMAWK algorithm for row maxima of a totally monotone matrix.

    Matrix value at (row, col):
        A[col] + B[row - col + offset]

    Here B is an extended concave sequence, hence the matrix is Monge
    (and therefore totally monotone).
*/
struct SMAWK {
    const vector<ll>& A;
    const vector<ll>& B;
    int offset;
    vector<int>& ans;
    vector<int>& pos;

    SMAWK(const vector<ll>& A_,
          const vector<ll>& B_,
          int offset_,
          vector<int>& ans_,
          vector<int>& pos_)
        : A(A_), B(B_), offset(offset_), ans(ans_), pos(pos_) {}

    inline ll value(int row, int col) const {
        return A[col] + B[row - col + offset];
    }

    void solve(const vector<int>& rows, const vector<int>& cols) {
        const int R = (int)rows.size();

        vector<int> st;
        vector<ll> stVal;
        st.reserve(min(R, (int)cols.size()));
        stVal.reserve(min(R, (int)cols.size()));

        // Column reduction.
        for (int col : cols) {
            while (!st.empty()) {
                int idx = (int)st.size() - 1;
                ll nv = value(rows[idx], col);

                // Choose rightmost maximum on ties.
                if (nv >= stVal.back()) {
                    st.pop_back();
                    stVal.pop_back();
                } else {
                    break;
                }
            }

            if ((int)st.size() < R) {
                int idx = (int)st.size();
                st.push_back(col);
                stVal.push_back(value(rows[idx], col));
            }
        }

        // Recurse on odd-indexed rows.
        if (R > 1) {
            vector<int> oddRows;
            oddRows.reserve(R / 2);
            for (int i = 1; i < R; i += 2) {
                oddRows.push_back(rows[i]);
            }
            solve(oddRows, st);
        }

        // Fill even-indexed rows between neighboring odd-row optima.
        for (int i = 0; i < (int)st.size(); ++i) {
            pos[st[i]] = i;
        }

        for (int i = 0; i < R; i += 2) {
            int row = rows[i];

            int lo = (i == 0 ? 0 : pos[ans[rows[i - 1]]]);
            int hi = (i + 1 < R ? pos[ans[rows[i + 1]]]
                                : (int)st.size() - 1);

            int bestCol = st[lo];
            ll bestValue = value(row, bestCol);

            for (int k = lo + 1; k <= hi; ++k) {
                ll v = value(row, st[k]);
                if (v >= bestValue) {
                    bestValue = v;
                    bestCol = st[k];
                }
            }

            ans[row] = bestCol;
        }
    }
};

/*
    Convolve dp with one weight class p.

    pref[x] is the sum of the x largest full bonuses in this class.
    Because values are sorted descending, pref is discrete concave.

    NewDP[s] = max_x dp[s - p*x] + pref[x].
*/
static vector<ll> convolveClass(const vector<ll>& dp,
                                const vector<ll>& pref,
                                int p,
                                int k) {
    if (p > k) return dp;

    const int m = (int)pref.size() - 1;
    vector<ll> ndp(k + 1, NEG);

    for (int r = 0; r < p && r <= k; ++r) {
        const int L = (k - r) / p;

        vector<ll> A(L + 1);
        for (int i = 0; i <= L; ++i) {
            A[i] = dp[r + p * i];
        }

        /*
            Extend pref concavely to all integer indices.

            Differences:
                BIG, W_1, W_2, ..., W_m, -BIG

            This makes the convolution matrix globally Monge.
            Invalid entries receive a huge negative penalty, but remain
            far above the truly unreachable NEG sentinel for thresholding.
        */
        vector<ll> extendedB(2 * L + 1);
        for (int d = -L; d <= L; ++d) {
            ll val;
            if (d < 0) {
                val = (ll)d * BIG;
            } else if (d <= m) {
                val = pref[d];
            } else {
                val = pref[m] - (ll)(d - m) * BIG;
            }
            extendedB[d + L] = val;
        }

        vector<int> ans(L + 1);
        vector<int> pos(L + 1);
        vector<int> rows(L + 1), cols(L + 1);

        iota(rows.begin(), rows.end(), 0);
        iota(cols.begin(), cols.end(), 0);

        SMAWK solver(A, extendedB, L, ans, pos);
        solver.solve(rows, cols);

        for (int j = 0; j <= L; ++j) {
            ll best = solver.value(j, ans[j]);
            if (best < VALID_THRESHOLD) best = NEG;
            ndp[r + p * j] = best;
        }
    }

    return ndp;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, k;
    cin >> n >> k;

    vector<Item> items(n);
    vector<vector<int>> classes(11);

    ll totalBase = 0;
    ll totalFullBonus = 0;

    for (int i = 0; i < n; ++i) {
        int p;
        cin >> p;
        items[i].p = p;

        for (int j = 1; j <= p; ++j) {
            cin >> items[i].w[j];
        }

        totalBase += p;
        totalFullBonus += items[i].w[p];
        classes[p].push_back(i);
    }

    if (k == 0) {
        cout << 0 << '\n';
        return 0;
    }

    // Every item is always fully processed.
    if (totalBase <= k) {
        cout << totalFullBonus << '\n';
        return 0;
    }

    // Sort each class by full bonus descending.
    for (int p = 1; p <= 10; ++p) {
        sort(classes[p].begin(), classes[p].end(),
             [&](int a, int b) {
                 int wa = items[a].w[items[a].p];
                 int wb = items[b].w[items[b].p];
                 if (wa != wb) return wa > wb;
                 return a < b;
             });
    }

    // Prefix sums of sorted full bonuses for each class.
    vector<vector<ll>> pref(11);
    for (int p = 1; p <= 10; ++p) {
        int m = (int)classes[p].size();
        pref[p].resize(m + 1, 0);

        for (int i = 0; i < m; ++i) {
            int id = classes[p][i];
            pref[p][i + 1] = pref[p][i] + items[id].w[p];
        }
    }

    // Exact full-item knapsack over all classes except 'excluded'.
    auto buildDP = [&](int excluded) -> vector<ll> {
        vector<ll> dp;
        bool started = false;

        for (int q = 1; q <= 10; ++q) {
            if (q == excluded || classes[q].empty() || q > k) continue;

            if (!started) {
                dp.assign(k + 1, NEG);

                int mq = (int)classes[q].size();
                int maxX = min(mq, k / q);

                for (int x = 0; x <= maxX; ++x) {
                    dp[q * x] = pref[q][x];
                }

                started = true;
            } else {
                dp = convolveClass(dp, pref[q], q, k);
            }
        }

        if (!started) {
            dp.assign(k + 1, NEG);
            dp[0] = 0;
        }

        return dp;
    };

    ll answer = 0;
    bool fullExactComputed = false;

    for (int p = 2; p <= 10; ++p) {
        if (classes[p].empty()) continue;

        const int m = (int)classes[p].size();
        vector<ll> G = buildDP(p);  // Full DP excluding class p.

        // Compute the best exact-k full subset once.
        if (!fullExactComputed) {
            ll bestFull = NEG;
            int maxX = (p <= k ? min(m, k / p) : 0);

            for (int x = 0; x <= maxX; ++x) {
                int cap = k - p * x;
                if (G[cap] > NEG / 2) {
                    bestFull = max(bestFull, G[cap] + pref[p][x]);
                }
            }

            if (bestFull > NEG / 2) {
                answer = max(answer, bestFull);
            }

            fullExactComputed = true;
        }

        vector<ll> prefA(m + 1, NEG);
        vector<ll> suffC(m + 2, NEG);

        // Item of weight p is the boundary item, upgraded by t units.
        for (int t = 1; t < p; ++t) {
            int c = k - t;
            if (c < 0) continue;

            // prefA[x] = max_{0 <= z <= x} G[c - p*z] + pref[p][z]
            ll best = NEG;
            for (int x = 0; x <= m; ++x) {
                int cap = c - p * x;
                ll val = NEG;

                if (cap >= 0) {
                    ll g = G[cap];
                    if (g > NEG / 2) {
                        val = g + pref[p][x];
                    }
                }

                best = max(best, val);
                prefA[x] = best;
            }

            // suffC[y] = max_{y <= z <= m} G[c + p - p*z] + pref[p][z]
            best = NEG;
            suffC[m + 1] = NEG;

            for (int y = m; y >= 0; --y) {
                int cap = c + p - p * y;
                ll val = NEG;

                if (cap >= 0 && cap <= k) {
                    ll g = G[cap];
                    if (g > NEG / 2) {
                        val = g + pref[p][y];
                    }
                }

                best = max(best, val);
                suffC[y] = best;
            }

            // Try every item in class p as the boundary item.
            for (int idx = 0; idx < m; ++idx) {
                int rank = idx + 1;  // 1-based rank in sorted class
                int id = classes[p][idx];
                ll fullBonus = items[id].w[p];

                // Select x < rank items from class p.
                ll excludedBest = prefA[rank - 1];

                // Select x >= rank items from class p after removing this item.
                if (rank + 1 <= m && suffC[rank + 1] > NEG / 2) {
                    ll term = suffC[rank + 1] - fullBonus;
                    excludedBest = max(excludedBest, term);
                }

                if (excludedBest > NEG / 2) {
                    answer = max(answer,
                                 excludedBest + items[id].w[t]);
                }
            }
        }
    }

    // No class with p >= 2 exists: all items have p = 1.
    if (!fullExactComputed) {
        // totalBase > k, so n > k.
        answer = pref[1][k];
    }

    cout << answer << '\n';
    return 0;
}

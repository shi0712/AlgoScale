#include <bits/stdc++.h>
using namespace std;

struct State {
    int B;
    long long W;
};
struct Edge {
    int p;
    long long w;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m;
    long long d;
    if (!(cin >> n >> m >> d)) return 0;
    vector<long long> L(n);
    for (int i = 0; i < n; ++i) cin >> L[i];
    sort(L.begin(), L.end());

    struct Player {
        long long e;
        int t;
        int idx;
    };
    vector<Player> raw(m);
    for (int i = 0; i < m; ++i) {
        cin >> raw[i].e >> raw[i].t;
        raw[i].idx = i;
    }
    sort(raw.begin(), raw.end(), [](const Player& a, const Player& b) {
        if (a.e != b.e) return a.e < b.e;
        if (a.t != b.t) return a.t < b.t;
        return a.idx < b.idx;
    });

    vector<long long> es(m);
    vector<int> typ(m);
    for (int i = 0; i < m; ++i) {
        es[i] = raw[i].e;
        typ[i] = raw[i].t - 1; // 0 = junior, 1 = senior
    }

    // edgeAt[q][c]: canonical edge ending at q with c juniors in the pair.
    // c=0: senior-senior, c=1: mixed, c=2: junior-junior.
    vector<array<Edge, 3>> edgeAt(m);
    int lastOcc[2] = {-1, -1};
    for (int q = 0; q < m; ++q) {
        for (int c = 0; c < 3; ++c) edgeAt[q][c] = {-1, 0};
        int t = typ[q];
        int sameC = (t == 0 ? 2 : 0);
        int p = lastOcc[t];
        if (p >= 0 && es[q] - es[p] <= d) {
            edgeAt[q][sameC] = {p, es[p] + es[q]};
        }
        int o = 1 - t;
        p = lastOcc[o];
        if (p >= 0 && es[q] - es[p] <= d) {
            edgeAt[q][1] = {p, es[p] + es[q]};
        }
        lastOcc[t] = q;
    }

    // le[r][c] = latest (largest q <= r) valid canonical edge of type c.
    vector<array<Edge, 3>> le(m);
    Edge cur[3] = {{-1, 0}, {-1, 0}, {-1, 0}};
    for (int r = 0; r < m; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (edgeAt[r][c].p >= 0) cur[c] = edgeAt[r][c];
            le[r][c] = cur[c];
        }
    }

    // capIdx[i] = number of players with ability <= L[i].
    vector<int> capIdx(n);
    for (int i = 0; i < n; ++i) {
        capIdx[i] = int(upper_bound(es.begin(), es.end(), L[i]) - es.begin());
    }

    // Process pairs from right (largest ability) to left.
    // dp[s] contains nondominated states for suffix of 'step-1' pairs with s juniors.
    // Sorted by B descending, W strictly increasing.
    vector<vector<State>> dp(1);
    dp[0].push_back({m, 0});

    for (int step = 1; step <= n; ++step) {
        int cap = capIdx[n - step];
        int maxOldS = 2 * (step - 1);
        vector<vector<State>> ndp(2 * step + 1);

        for (int s = 0; s <= 2 * step; ++s) {
            int srcSp[3], srcC[3], ns = 0;
            size_t reserveSize = 0;
            for (int c = 0; c < 3; ++c) {
                int sp = s - c;
                if (sp >= 0 && sp <= maxOldS && !dp[sp].empty()) {
                    srcSp[ns] = sp;
                    srcC[ns] = c;
                    reserveSize += dp[sp].size();
                    ++ns;
                }
            }
            if (ns == 0) continue;

            // Build transformed lists per source; each remains nonincreasing in B'.
            vector<State> lists[3];
            int srcCount = 0;
            for (int k = 0; k < ns; ++k) {
                int sp = srcSp[k], c = srcC[k];
                const auto& src = dp[sp];
                auto& dst = lists[srcCount];
                dst.reserve(src.size());
                for (const State& st : src) {
                    int R = min(st.B, cap);
                    if (R <= 0) continue;
                    const Edge& e = le[R - 1][c];
                    if (e.p < 0) continue;
                    // If multiple consecutive source states map to the same B',
                    // keep the best W for identical (B').
                    if (!dst.empty() && dst.back().B == e.p) {
                        long long W = st.W + e.w;
                        if (W > dst.back().W) dst.back().W = W;
                    } else {
                        dst.push_back({e.p, st.W + e.w});
                    }
                }
                if (!dst.empty()) ++srcCount;
            }
            if (srcCount == 0) continue;

            int ptr[3] = {0, 0, 0};
            vector<State> out;
            out.reserve(reserveSize);
            long long bestW = LLONG_MIN;

            while (true) {
                int maxB = INT_MIN;
                for (int k = 0; k < srcCount; ++k) {
                    if (ptr[k] < (int)lists[k].size()) {
                        maxB = max(maxB, lists[k][ptr[k]].B);
                    }
                }
                if (maxB == INT_MIN) break;

                long long maxW = LLONG_MIN;
                for (int k = 0; k < srcCount; ++k) {
                    auto& vec = lists[k];
                    while (ptr[k] < (int)vec.size() && vec[ptr[k]].B == maxB) {
                        maxW = max(maxW, vec[ptr[k]].W);
                        ++ptr[k];
                    }
                }
                if (maxW > bestW) {
                    out.push_back({maxB, maxW});
                    bestW = maxW;
                }
            }
            ndp[s] = move(out);
        }
        dp.swap(ndp);
    }

    for (int t = 0; t <= 2 * n; ++t) {
        long long ans = -1;
        if (!dp[t].empty()) {
            ans = dp[t].back().W;
            for (const State& st : dp[t]) ans = max(ans, st.W);
        }
        if (t) cout << ' ';
        cout << ans;
    }
    cout << '\n';
    return 0;
}

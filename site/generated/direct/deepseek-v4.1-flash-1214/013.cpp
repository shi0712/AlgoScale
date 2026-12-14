#include <bits/stdc++.h>
using namespace std;

using int64 = long long;

static constexpr int K = 64;
static constexpr int W = K + 1;
static constexpr int64 NEG_INF = -(1LL << 62);

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, s;
    cin >> n >> s;
    --s;

    vector<int64> w(n), p(n);
    vector<int> a(n);

    for (auto &x : w) cin >> x;
    for (auto &x : p) cin >> x;
    for (auto &x : a) {
        cin >> x;
        --x;
    }

    // Reverse graph: i -> a[i], so in the reverse graph a[i] -> i.
    vector<int> head(n, -1), to(n), nxtEdge(n);
    for (int i = 0; i < n; ++i) {
        int v = a[i];
        to[i] = i;
        nxtEdge[i] = head[v];
        head[v] = i;
    }

    // Check whether s lies on a cycle.
    vector<char> seen(n, 0);
    int cur = s;
    bool sOnCycle = false;
    while (!seen[cur]) {
        seen[cur] = 1;
        cur = a[cur];
        if (cur == s) {
            sOnCycle = true;
            break;
        }
    }

    auto max3 = [](int64 x, int64 y, int64 z) {
        return max(x, max(y, z));
    };

    if (!sOnCycle) {
        // Relevant part is the reverse tree rooted at s.
        vector<int> order;
        order.reserve(n);
        order.push_back(s);

        for (size_t i = 0; i < order.size(); ++i) {
            int u = order[i];
            for (int e = head[u]; e != -1; e = nxtEdge[e]) {
                order.push_back(to[e]);
            }
        }

        int m = (int)order.size();
        vector<int> row(n, -1);
        for (int i = 0; i < m; ++i) row[order[i]] = i;

        vector<int64> dpC((size_t)m * W, 0);
        vector<int64> dpD((size_t)m * W, 0);

        int64 sumC[W], sumD[W];

        for (int oi = m - 1; oi >= 0; --oi) {
            int u = order[oi];
            fill(sumC, sumC + W, 0);
            fill(sumD, sumD + W, 0);

            for (int e = head[u]; e != -1; e = nxtEdge[e]) {
                int v = to[e];
                int rv = row[v];
                size_t base = (size_t)rv * W;
                for (int h = 1; h <= K; ++h) {
                    sumC[h] += dpC[base + h];
                    sumD[h] += dpD[base + h];
                }
            }

            int ru = row[u];
            size_t bu = (size_t)ru * W;
            int64 c = 2 * p[u];
            int64 q = w[u] + p[u];

            int64 curC = 0;
            dpC[bu] = 0;
            dpD[bu] = 0;

            for (int h = 1; h <= K; ++h) {
                int64 rawA = sumC[h] - c * h;       // final color 0
                int64 rawB = q + sumD[h] - c * h;   // final color 1

                int64 dVal = max(curC, rawB);
                curC = max3(curC, rawA, rawB);

                dpC[bu + h] = curC;
                dpD[bu + h] = dVal;
            }
        }

        // Root s starts with color 1.
        int64 childrenC = 0;
        int64 childrenD = 0;
        for (int e = head[s]; e != -1; e = nxtEdge[e]) {
            int v = to[e];
            int rv = row[v];
            size_t base = (size_t)rv * W;
            childrenC += dpC[base + 1];
            childrenD += dpD[base + 1];
        }

        // Keep s color 1, or clear s (cost p[s]).
        int64 ans = max(w[s] + childrenD, -p[s] + childrenC);
        cout << ans << '\n';
        return 0;
    }

    // s is on a cycle.
    vector<int> fwd;
    cur = s;
    do {
        fwd.push_back(cur);
        cur = a[cur];
    } while (cur != s);

    int L = (int)fwd.size();
    vector<char> onCycle(n, 0);
    for (int u : fwd) onCycle[u] = 1;

    // Propagation order:
    // cyc[0] = s, and a[cyc[i]] = cyc[i-1].
    vector<int> cyc(L);
    cyc[0] = s;
    for (int i = 1; i < L; ++i) cyc[i] = fwd[L - i];

    // Collect all off-cycle nodes belonging to this component.
    vector<int> order;
    order.reserve(n - L);

    for (int u : cyc) {
        for (int e = head[u]; e != -1; e = nxtEdge[e]) {
            int v = to[e];
            if (!onCycle[v]) order.push_back(v);
        }
    }

    for (size_t i = 0; i < order.size(); ++i) {
        int u = order[i];
        for (int e = head[u]; e != -1; e = nxtEdge[e]) {
            int v = to[e];
            // A cycle node can never point into an off-cycle node.
            order.push_back(v);
        }
    }

    int M = (int)order.size();
    vector<int> row(n, -1);
    for (int i = 0; i < M; ++i) row[order[i]] = i;

    vector<int64> dpC((size_t)M * W, 0);
    vector<int64> dpD((size_t)M * W, 0);

    int64 sumC[W], sumD[W];

    for (int oi = M - 1; oi >= 0; --oi) {
        int u = order[oi];
        fill(sumC, sumC + W, 0);
        fill(sumD, sumD + W, 0);

        for (int e = head[u]; e != -1; e = nxtEdge[e]) {
            int v = to[e];
            int rv = row[v];
            size_t base = (size_t)rv * W;
            for (int h = 1; h <= K; ++h) {
                sumC[h] += dpC[base + h];
                sumD[h] += dpD[base + h];
            }
        }

        int ru = row[u];
        size_t bu = (size_t)ru * W;
        int64 c = 2 * p[u];
        int64 q = w[u] + p[u];

        int64 curC = 0;
        dpC[bu] = 0;
        dpD[bu] = 0;

        for (int h = 1; h <= K; ++h) {
            int64 rawA = sumC[h] - c * h;
            int64 rawB = q + sumD[h] - c * h;

            int64 dVal = max(curC, rawB);
            curC = max3(curC, rawA, rawB);

            dpC[bu + h] = curC;
            dpD[bu + h] = dVal;
        }
    }

    // val0[j][t]: contribution at cycle node j if it ends with color 0
    //             and has been active for t intervals.
    // val1[j][t]: contribution at cycle node j if it ends with color 1
    //             and has been active for t intervals.
    vector<int64> val0((size_t)L * W, 0);
    vector<int64> val1((size_t)L * W, 0);

    for (int j = 0; j < L; ++j) {
        int u = cyc[j];
        size_t baseJ = (size_t)j * W;

        for (int t = 1; t <= K; ++t) {
            val0[baseJ + t] = 0;
            val1[baseJ + t] = w[u];
        }

        for (int e = head[u]; e != -1; e = nxtEdge[e]) {
            int v = to[e];
            if (onCycle[v]) continue;

            int rv = row[v];
            size_t baseV = (size_t)rv * W;
            for (int t = 1; t <= K; ++t) {
                val0[baseJ + t] += dpC[baseV + t];
                val1[baseJ + t] += dpD[baseV + t];
            }
        }
    }

    // A 2-cycle cannot be rotated while keeping a nonempty proper block.
    if (L == 2) {
        int64 ans = val1[1]; // do nothing: [1, 0]
        ans = max(ans, val0[1] - p[cyc[0]]); // clear s: [0, 0]
        ans = max(ans, val1[1] + val1[W + 1] - p[cyc[1]]); // [1, 1]
        cout << ans << '\n';
        return 0;
    }

    vector<int64> pc(L);
    for (int j = 0; j < L; ++j) pc[j] = p[cyc[j]];

    /*
       Lifted cycle positions.

       Front boundary advances through positions 1..F.
       Back boundary removes positions 0..B-1.

       For a lifted final position k = q*L + r:
         previous intervals of residue r = q,
         total intervals after final activation = q+1.

       The score separates as X(F) + Y(B).
    */

    const int maxB = K * L;
    const int maxF = maxB + L - 1;

    vector<int> cnt(L, 0);
    vector<int64> yRing(L + 2, 0);

    // Monotone deque for max Y in a sliding window.
    const int cap = L + 10;
    vector<int> dqIdx(cap);
    vector<int64> dqVal(cap);
    int dqHead = 0, dqTail = 0;

    int64 ans = NEG_INF;

    int64 backPrefix = 0;  // sum_{t=0}^{B-1} pc[t % L]
    int64 frontPrefix = 0; // sum_{t=1}^{F} pc[t % L]
    int64 baseFinal0 = 0;  // sum val0 over residues for current B
    int64 wPrefix = 0;     // sum W(k) for positions < current k

    int r = 0;
    int lap = 0;

    for (int k = 0; k <= maxF; ++k) {
        // Empty final configuration: B = k, F = k-1.
        if (k >= 1 && k <= maxB) {
            int64 frontBefore = frontPrefix - pc[r]; // Pfront(k-1)
            int64 candidate = -backPrefix - frontBefore + baseFinal0;
            ans = max(ans, candidate);
        }

        // Y(B=k).
        if (k <= maxB) {
            int64 y = -backPrefix + baseFinal0 - wPrefix;
            yRing[k % L] = y;

            while (dqTail > dqHead &&
                   dqVal[(dqTail - 1) % cap] <= y) {
                --dqTail;
            }
            dqIdx[dqTail % cap] = k;
            dqVal[dqTail % cap] = y;
            ++dqTail;
        }

        // W(k).
        int idx1 = min(lap + 1, K);
        int64 wk = val1[(size_t)r * W + idx1];
        if (lap >= 1) {
            int idx0 = min(lap, K);
            wk -= val0[(size_t)r * W + idx0];
        }

        wPrefix += wk;

        // X(F=k).
        int64 x = -frontPrefix + wPrefix;

        // Proper nonempty block of length 1..L-1.
        int left = max(0, k - L + 2);
        while (dqHead < dqTail && dqIdx[dqHead % cap] < left) {
            ++dqHead;
        }
        if (dqHead < dqTail) {
            ans = max(ans, x + dqVal[dqHead % cap]);
        }

        // All cycle nodes become 1: length L.
        int bAll = k - L + 1;
        if (bAll >= 0 && bAll <= maxB) {
            ans = max(ans, x + yRing[bAll % L]);
        }

        // Prepare state for k+1.
        if (k < maxF) {
            if (k < maxB) {
                backPrefix += pc[r];

                int old = cnt[r];
                if (old < K) {
                    size_t baseR = (size_t)r * W;
                    baseFinal0 += val0[baseR + old + 1] - val0[baseR + old];
                    cnt[r] = old + 1;
                }
            }

            int nextR = r + 1;
            if (nextR == L) nextR = 0;
            frontPrefix += pc[nextR];

            r = nextR;
            if (r == 0) ++lap;
        }
    }

    cout << ans << '\n';
    return 0;
}

#include <bits/stdc++.h>
using namespace std;

constexpr int MAXR = 10;
constexpr int SMALL_MAX = 10;
constexpr int CAP = 16;

bool askLess(int i, int j) {
    cout << "? " << i << ' ' << j << '\n' << flush;
    string s;
    if (!(cin >> s)) exit(0);
    if (s == "<") return true;
    if (s == ">") return false;
    exit(0);
}

struct Pattern {
    array<uint8_t, CAP> ord{};
    array<uint8_t, CAP> rank{};
    array<uint64_t, 2> mask{};
};

struct Node {
    int ch[2] = {-1, -1};
    int pat = -1;
    uint8_t a = 0, b = 0;
};

struct Tree {
    int m = 0;
    int t = 0;
    vector<Pattern> pats;
    vector<Node> nodes;
    double avg = 0.0;
    int maxDepth = 0;
};

struct Builder {
    const vector<Pattern>& pats;
    const vector<pair<int, int>>& pairs;
    const vector<int>& order;
    vector<Node> nodes;

    Builder(const vector<Pattern>& p,
            const vector<pair<int, int>>& pr,
            const vector<int>& o)
        : pats(p), pairs(pr), order(o) {
        nodes.reserve(pats.size() * 2);
    }

    int build(const vector<int>& ids) {
        int n = (int)ids.size();
        if (n == 1) {
            int u = (int)nodes.size();
            nodes.push_back(Node{});
            nodes[u].pat = ids[0];
            return u;
        }

        int bestPair = -1;
        int bestBal = -1;
        int bestCnt = 0;

        for (int pi : order) {
            auto [a, b] = pairs[pi];
            int w = pi >> 6;
            uint64_t bit = 1ULL << (pi & 63);
            int cnt = 0;
            for (int id : ids) {
                cnt += (pats[id].mask[w] & bit) != 0;
            }
            int bal = min(cnt, n - cnt);
            if (bal > bestBal) {
                bestBal = bal;
                bestPair = pi;
                bestCnt = cnt;
            }
            if (bestBal == n / 2) break;
        }

        vector<int> v0, v1;
        v0.reserve(n - bestCnt);
        v1.reserve(bestCnt);

        auto [a, b] = pairs[bestPair];
        int w = bestPair >> 6;
        uint64_t bit = 1ULL << (bestPair & 63);

        for (int id : ids) {
            if (pats[id].mask[w] & bit) v1.push_back(id);
            else v0.push_back(id);
        }

        int u = (int)nodes.size();
        nodes.push_back(Node{});
        nodes[u].a = (uint8_t)a;
        nodes[u].b = (uint8_t)b;

        int c0 = build(v0);
        int c1 = build(v1);
        nodes[u].ch[0] = c0;
        nodes[u].ch[1] = c1;
        return u;
    }

    void stats(int u, int d, long long& sum, int& mx) const {
        if (nodes[u].pat >= 0) {
            sum += d;
            mx = max(mx, d);
            return;
        }
        stats(nodes[u].ch[0], d + 1, sum, mx);
        stats(nodes[u].ch[1], d + 1, sum, mx);
    }
};

Tree makeTree(int m, bool knownDescendingLastTwo) {
    Tree tr;
    tr.m = m;
    tr.t = m - 2;

    int t = m - 2;
    int total = 1;
    for (int i = 0; i < t; ++i) total *= 3;

    vector<Pattern> pats;
    pats.reserve(knownDescendingLastTwo ? total : 2 * total);

    vector<int> cur(m);
    iota(cur.begin(), cur.end(), 0);
    vector<int> chosen(t);

    for (int code = 0; code < total; ++code) {
        iota(cur.begin(), cur.end(), 0);
        int x = code;

        for (int step = 0; step < t; ++step) {
            int digit = x % 3;
            x /= 3;
            int idx = (int)cur.size() - 3 + digit;
            chosen[step] = cur[idx];
            cur.erase(cur.begin() + idx);
        }

        for (int flip = 0; flip < 2; ++flip) {
            Pattern p;
            for (int r = 0; r < t; ++r) p.ord[r] = (uint8_t)chosen[r];
            p.ord[t] = (uint8_t)cur[flip];
            p.ord[t + 1] = (uint8_t)cur[flip ^ 1];

            for (int r = 0; r < m; ++r) {
                p.rank[p.ord[r]] = (uint8_t)r;
            }

            if (knownDescendingLastTwo &&
                p.rank[m - 2] > p.rank[m - 1]) {
                continue;
            }
            pats.push_back(p);
        }
    }

    tr.pats = move(pats);
    int N = (int)tr.pats.size();

    vector<pair<int, int>> pairs;
    for (int i = 0; i < m; ++i) {
        for (int j = i + 1; j < m; ++j) {
            pairs.push_back({i, j});
        }
    }

    for (Pattern& p : tr.pats) {
        for (int pi = 0; pi < (int)pairs.size(); ++pi) {
            auto [a, b] = pairs[pi];
            if (p.rank[a] > p.rank[b]) {
                p.mask[pi >> 6] |= 1ULL << (pi & 63);
            }
        }
    }

    int k = 31 - __builtin_clz((unsigned)N);
    long long lowerSum = 1LL * N * k + 2LL * (N - (1 << k));
    double lowerAvg = (double)lowerSum / N;

    int strategies = (N > 30000 ? 2 : (N > 3000 ? 3 : 4));
    double bestAvg = 1e100;
    int bestMax = INT_MAX;
    vector<Node> bestNodes;

    for (int s = 0; s < strategies; ++s) {
        vector<int> order(pairs.size());
        iota(order.begin(), order.end(), 0);

        if (s == 1) {
            reverse(order.begin(), order.end());
        } else if (s >= 2) {
            mt19937 rng(1234567u + 97u * m + 1009u * s);
            shuffle(order.begin(), order.end(), rng);
        }

        Builder builder(tr.pats, pairs, order);
        vector<int> ids(N);
        iota(ids.begin(), ids.end(), 0);
        builder.build(ids);

        long long sum = 0;
        int mx = 0;
        builder.stats(0, 0, sum, mx);
        double avg = (double)sum / N;

        if (avg < bestAvg - 1e-12 ||
            (fabs(avg - bestAvg) <= 1e-12 && mx < bestMax)) {
            bestAvg = avg;
            bestMax = mx;
            bestNodes = move(builder.nodes);
        }

        if (bestAvg <= lowerAvg + 1e-12) break;
    }

    tr.nodes = move(bestNodes);
    tr.avg = bestAvg;
    tr.maxDepth = bestMax;
    return tr;
}

const Pattern& walk(const Tree& tr, const vector<int>& pos) {
    int u = 0;
    while (tr.nodes[u].pat < 0) {
        const Node& nd = tr.nodes[u];
        bool less = askLess(pos[nd.a], pos[nd.b]);
        u = nd.ch[less ? 1 : 0];
    }
    return tr.pats[tr.nodes[u].pat];
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    vector<int> ans(n + 1);

    if (n == 1) {
        ans[1] = 1;
        cout << "! 1\n" << flush;
        return 0;
    }

    if (n == 2) {
        if (askLess(1, 2)) {
            ans[1] = 1;
            ans[2] = 2;
        } else {
            ans[1] = 2;
            ans[2] = 1;
        }
        cout << "! " << ans[1] << ' ' << ans[2] << '\n' << flush;
        return 0;
    }

    vector<Tree> small(SMALL_MAX + 1);
    int smallLimit = min(n, SMALL_MAX);
    for (int m = 2; m <= smallLimit; ++m) {
        small[m] = makeTree(m, false);
    }

    if (n <= SMALL_MAX) {
        vector<int> pos(n);
        iota(pos.begin(), pos.end(), 1);
        const Pattern& p = walk(small[n], pos);
        for (int r = 0; r < n; ++r) {
            ans[pos[p.ord[r]]] = n - r;
        }
    } else {
        int maxNeed = n - 3;
        int maxT = min(MAXR, maxNeed);

        vector<Tree> block(maxT + 1);
        for (int t = 1; t <= maxT; ++t) {
            block[t] = makeTree(t + 2, true);
        }

        const double INF = 1e100;
        vector<double> dp(maxNeed + 1, INF);
        vector<int> choice(maxNeed + 1, 1);
        dp[0] = 0.0;

        for (int s = 1; s <= maxNeed; ++s) {
            for (int t = 1; t <= maxT && t <= s; ++t) {
                double v = block[t].avg + dp[s - t];
                if (v < dp[s] - 1e-12) {
                    dp[s] = v;
                    choice[s] = t;
                }
            }
        }

        int initialT = 1;
        double bestCost = INF;
        int initialLimit = min(SMALL_MAX - 2, n - 2);

        for (int t0 = 1; t0 <= initialLimit; ++t0) {
            int need = n - t0 - 2;
            double cost = small[t0 + 2].avg + dp[need];
            if (cost < bestCost - 1e-12) {
                bestCost = cost;
                initialT = t0;
            }
        }

        vector<int> active(n);
        iota(active.begin(), active.end(), 1);

        int m0 = initialT + 2;
        vector<int> window(active.end() - m0, active.end());
        const Pattern& p = walk(small[m0], window);

        for (int r = 0; r < initialT; ++r) {
            ans[window[p.ord[r]]] = n - r;
        }

        int larger = window[p.ord[initialT]];
        int smaller = window[p.ord[initialT + 1]];
        active.resize(n - m0);
        active.push_back(larger);
        active.push_back(smaller);

        int need = n - initialT - 2;

        while (need > 0) {
            int t = choice[need];
            int m = t + 2;
            vector<int> w(active.end() - m, active.end());
            const Pattern& q = walk(block[t], w);

            int currentMax = (int)active.size();
            for (int r = 0; r < t; ++r) {
                ans[w[q.ord[r]]] = currentMax - r;
            }

            int largePos = w[q.ord[t]];
            int smallPos = w[q.ord[t + 1]];

            active.resize(active.size() - m);
            active.push_back(largePos);
            active.push_back(smallPos);
            need -= t;
        }

        ans[active[0]] = 2;
        ans[active[1]] = 1;
    }

    cout << '!';
    for (int i = 1; i <= n; ++i) cout << ' ' << ans[i];
    cout << '\n' << flush;
    return 0;
}

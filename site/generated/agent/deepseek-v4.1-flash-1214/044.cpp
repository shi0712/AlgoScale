#include <bits/stdc++.h>
using namespace std;

struct Dinic {
    struct Edge { int to, rev, cap; };
    int n;
    vector<vector<Edge>> g;
    vector<int> level, it;
    Dinic(int n) : n(n), g(n), level(n), it(n) {}
    void add(int s, int t, int cap) {
        Edge a{t, (int)g[t].size(), cap}, b{s, (int)g[s].size(), 0};
        g[s].push_back(a);
        g[t].push_back(b);
    }
    bool bfs(int s, int t) {
        fill(level.begin(), level.end(), -1);
        queue<int> q;
        level[s] = 0;
        q.push(s);
        while (!q.empty()) {
            int u = q.front();
            q.pop();
            for (auto &e : g[u]) {
                if (e.cap > 0 && level[e.to] < 0) {
                    level[e.to] = level[u] + 1;
                    q.push(e.to);
                }
            }
        }
        return level[t] >= 0;
    }
    int dfs(int u, int t, int f) {
        if (u == t) return f;
        for (int &i = it[u]; i < (int)g[u].size(); ++i) {
            auto &e = g[u][i];
            if (e.cap > 0 && level[e.to] == level[u] + 1) {
                int r = dfs(e.to, t, min(f, e.cap));
                if (r) {
                    e.cap -= r;
                    g[e.to][e.rev].cap += r;
                    return r;
                }
            }
        }
        return 0;
    }
    int maxflow(int s, int t) {
        int fl = 0;
        while (bfs(s, t)) {
            fill(it.begin(), it.end(), 0);
            while (int f = dfs(s, t, 1000000000)) fl += f;
        }
        return fl;
    }
};

struct Solver {
    int N, M, K, L;
    vector<pair<int, int>> edges;
    unsigned long long adjw[64];
    int emid[64][64];
    vector<int> pairList[64][64];
    bool pairOk[64][64];

    int diagLen(int s) const { return s < K ? s + 1 : 2 * K - 1 - s; }

    void buildPairCache() {
        for (int x = 0; x < N; ++x)
            for (int y = 0; y < N; ++y) {
                unsigned long long C = adjw[x] & adjw[y];
                pairOk[x][y] = (C != 0);
                auto &vec = pairList[x][y];
                vec.clear();
                if (!C) continue;
                unsigned long long m = C;
                while (m) {
                    int c = __builtin_ctzll(m);
                    m &= m - 1;
                    if (c != x) {
                        int id = emid[c][x];
                        if (id >= 0) vec.push_back(id);
                    }
                    if (y != x && c != y) {
                        int id = emid[c][y];
                        if (id >= 0) vec.push_back(id);
                    }
                }
                sort(vec.begin(), vec.end());
                vec.erase(unique(vec.begin(), vec.end()), vec.end());
            }
    }

    // ---------- capacity-aware greedy ----------
    vector<int> markv;
    int greedyStamp = 0;

    int chooseWindow(int x, int y, int cap, const vector<char> &cov, vector<int> &chosen) {
        chosen.clear();
        unsigned long long C = adjw[x] & adjw[y];
        if (!C) return 0;
        int stamp = ++greedyStamp;
        unsigned long long selMask = 0;
        int gain = 0;
        for (int pass = 2; pass >= 1; --pass) {
            unsigned long long m = C & ~selMask;
            while (m && (int)chosen.size() < cap) {
                int c = __builtin_ctzll(m);
                m &= m - 1;
                int e1 = -1, e2 = -1;
                if (c != x) {
                    int id = emid[c][x];
                    if (id >= 0) e1 = id;
                }
                if (c != y && y != x) {
                    int id = emid[c][y];
                    if (id >= 0) e2 = id;
                }
                int g = 0;
                if (e1 >= 0 && !cov[e1] && markv[e1] != stamp) ++g;
                if (e2 >= 0 && !cov[e2] && markv[e2] != stamp) ++g;
                if (g == pass) {
                    selMask |= 1ULL << c;
                    chosen.push_back(c);
                    if (e1 >= 0 && !cov[e1] && markv[e1] != stamp) {
                        markv[e1] = stamp;
                        ++gain;
                    }
                    if (e2 >= 0 && !cov[e2] && markv[e2] != stamp) {
                        markv[e2] = stamp;
                        ++gain;
                    }
                }
            }
        }
        return gain;
    }

    void applyChoices(int x, int y, const vector<int> &ch, vector<char> &cov, int &unc) {
        for (int c : ch) {
            if (c != x) {
                int id = emid[c][x];
                if (id >= 0 && !cov[id]) {
                    cov[id] = 1;
                    --unc;
                }
            }
            if (y != x && c != y) {
                int id = emid[c][y];
                if (id >= 0 && !cov[id]) {
                    cov[id] = 1;
                    --unc;
                }
            }
        }
    }

    bool greedyTry(vector<int> &outB, vector<vector<int>> &outChoices, int starts, mt19937 &rng) {
        markv.assign(M, 0);
        greedyStamp = 0;
        for (int st = 0; st < starts; ++st) {
            vector<char> cov(M, 0);
            int unc = M;
            vector<int> B;
            vector<vector<int>> choices;
            int v0;
            if (st == 0) {
                int best = -1, bd = -1;
                for (int i = 0; i < N; ++i) {
                    int d = __builtin_popcountll(adjw[i]) - 1;
                    if (d > bd) {
                        bd = d;
                        best = i;
                    }
                }
                v0 = best;
            } else {
                v0 = rng() % N;
            }
            B.push_back(v0);
            {
                vector<int> ch;
                chooseWindow(v0, v0, 1, cov, ch);
                applyChoices(v0, v0, ch, cov, unc);
                choices.push_back(ch);
            }
            bool bad = false;
            while ((int)B.size() < L && unc > 0) {
                int last = B.back();
                int wcur = (int)B.size();
                int cap = diagLen(2 * wcur);
                int bestv = -1, bestgain = -1;
                vector<int> bestch;
                for (int v = 0; v < N; ++v) {
                    if (!pairOk[last][v]) continue;
                    vector<int> ch;
                    int g = chooseWindow(last, v, cap, cov, ch);
                    if (g > bestgain || (g == bestgain && (rng() % 4 == 0))) {
                        bestgain = g;
                        bestv = v;
                        bestch = ch;
                    }
                }
                if (bestv < 0) {
                    bad = true;
                    break;
                }
                B.push_back(bestv);
                applyChoices(last, bestv, bestch, cov, unc);
                choices.push_back(bestch);
            }
            if (bad) continue;
            while ((int)B.size() < L) {
                B.push_back(B.back());
                choices.push_back({});
            }
            {
                int last = B.back();
                vector<int> ch;
                chooseWindow(last, last, 1, cov, ch);
                applyChoices(last, last, ch, cov, unc);
                choices.push_back(ch);
            }
            if (unc == 0) {
                outB = B;
                outChoices = choices;
                return true;
            }
        }
        return false;
    }

    // ---------- local search on B ----------
    vector<int> B;
    vector<int> cntE;
    int uncovered;

    inline void remWin(int t) {
        if (t < 0 || t >= L - 1) return;
        for (int id : pairList[B[t]][B[t + 1]])
            if (--cntE[id] == 0) ++uncovered;
    }
    inline void addWin(int t) {
        if (t < 0 || t >= L - 1) return;
        for (int id : pairList[B[t]][B[t + 1]])
            if (cntE[id]++ == 0) --uncovered;
    }

    bool localSearch(vector<int> &outB, mt19937 &rng, int maxIter) {
        vector<vector<int>> tg(N);
        for (auto [a, b] : edges) {
            tg[a].push_back(b);
            tg[b].push_back(a);
        }
        vector<int> W;
        vector<char> vis(N, 0);
        function<void(int, int)> dfs = [&](int u, int p) {
            vis[u] = 1;
            W.push_back(u);
            for (int v : tg[u])
                if (v != p && !vis[v]) {
                    dfs(v, u);
                    W.push_back(u);
                }
        };
        dfs(0, -1);
        vector<int> seedB;
        for (int i = 0; i < (int)W.size(); i += 2) seedB.push_back(W[i]);
        while ((int)seedB.size() < L) seedB.push_back(seedB.back());
        if ((int)seedB.size() > L) seedB.resize(L);
        B = seedB;
        cntE.assign(M, 0);
        uncovered = M;
        for (int t = 0; t < L - 1; ++t) addWin(t);

        for (int iter = 0; iter < maxIter && uncovered > 0; ++iter) {
            int e = -1;
            {
                int s0 = rng() % M;
                for (int t = 0; t < M; ++t) {
                    int id = (s0 + t) % M;
                    if (cntE[id] == 0) {
                        e = id;
                        break;
                    }
                }
            }
            if (e < 0) break;
            auto [u, v] = edges[e];
            int bestnew = uncovered;
            int bt = -1, ba = -1, bb = -1;
            for (int t = 0; t < L - 1 && bestnew >= uncovered; ++t) {
                for (int ori = 0; ori < 2; ++ori) {
                    int a = ori ? u : v;
                    int b = ori ? v : u;
                    if (t > 0 && !pairOk[B[t - 1]][a]) continue;
                    if (t + 2 < L && !pairOk[b][B[t + 2]]) continue;
                    int oa = B[t], ob = B[t + 1];
                    if (t > 0) remWin(t - 1);
                    remWin(t);
                    if (t + 1 < L - 1) remWin(t + 1);
                    B[t] = a;
                    B[t + 1] = b;
                    if (t > 0) addWin(t - 1);
                    addWin(t);
                    if (t + 1 < L - 1) addWin(t + 1);
                    int nunc = uncovered;
                    if (t > 0) remWin(t - 1);
                    remWin(t);
                    if (t + 1 < L - 1) remWin(t + 1);
                    B[t] = oa;
                    B[t + 1] = ob;
                    if (t > 0) addWin(t - 1);
                    addWin(t);
                    if (t + 1 < L - 1) addWin(t + 1);
                    if (nunc < bestnew) {
                        bestnew = nunc;
                        bt = t;
                        ba = a;
                        bb = b;
                    }
                    if (bestnew < uncovered) break;
                }
            }
            if (bt >= 0 && bestnew < uncovered) {
                int t = bt;
                if (t > 0) remWin(t - 1);
                remWin(t);
                if (t + 1 < L - 1) remWin(t + 1);
                B[t] = ba;
                B[t + 1] = bb;
                if (t > 0) addWin(t - 1);
                addWin(t);
                if (t + 1 < L - 1) addWin(t + 1);
            } else {
                for (int tries = 0; tries < 10; ++tries) {
                    int p = rng() % L;
                    int nv = rng() % N;
                    if (!pairOk[B[p]][nv]) continue;
                    if (p > 0 && !pairOk[B[p - 1]][nv]) continue;
                    if (p + 1 < L && !pairOk[nv][B[p + 1]]) continue;
                    if (p > 0) remWin(p - 1);
                    remWin(p);
                    B[p] = nv;
                    if (p > 0) addWin(p - 1);
                    addWin(p);
                    break;
                }
            }
        }
        if (uncovered == 0) {
            outB = B;
            return true;
        }
        return false;
    }

    // ---------- capacity assignment ----------
    bool assignGreedyOptions(const vector<int> &b, vector<vector<int>> &choices) {
        int W = L + 1;
        struct Opt { int w, c, e1, e2; };
        vector<Opt> opts;
        auto addWin = [&](int w, int x, int y) {
            unsigned long long C = adjw[x] & adjw[y];
            unsigned long long tmp = C;
            while (tmp) {
                int c = __builtin_ctzll(tmp);
                tmp &= tmp - 1;
                int e1 = -1, e2 = -1;
                if (c != x) {
                    int id = emid[c][x];
                    if (id >= 0) e1 = id;
                }
                if (y != x && c != y) {
                    int id = emid[c][y];
                    if (id >= 0) {
                        if (e1 < 0)
                            e1 = id;
                        else if (id != e1)
                            e2 = id;
                    }
                }
                if (e1 >= 0 || e2 >= 0) opts.push_back({w, c, e1, e2});
            }
        };
        addWin(0, b[0], b[0]);
        for (int w = 1; w <= L - 1; ++w) addWin(w, b[w - 1], b[w]);
        addWin(L, b[L - 1], b[L - 1]);
        vector<int> cap(W);
        cap[0] = 1;
        cap[L] = 1;
        for (int w = 1; w <= L - 1; ++w) cap[w] = diagLen(2 * w);
        vector<int> used(W, 0);
        vector<char> cov(M, 0), optUsed(opts.size(), 0);
        int unc = M;
        vector<vector<int>> chosenCenters(W);
        while (unc > 0) {
            int best = -1, bg = 0;
            for (int i = 0; i < (int)opts.size(); ++i) {
                if (optUsed[i]) continue;
                auto &o = opts[i];
                if (used[o.w] >= cap[o.w]) continue;
                int g = 0;
                if (o.e1 >= 0 && !cov[o.e1]) ++g;
                if (o.e2 >= 0 && !cov[o.e2]) ++g;
                if (g > bg) {
                    bg = g;
                    best = i;
                    if (g == 2) break;
                }
            }
            if (best < 0 || bg <= 0) return false;
            auto &o = opts[best];
            optUsed[best] = 1;
            ++used[o.w];
            chosenCenters[o.w].push_back(o.c);
            if (o.e1 >= 0 && !cov[o.e1]) {
                cov[o.e1] = 1;
                --unc;
            }
            if (o.e2 >= 0 && !cov[o.e2]) {
                cov[o.e2] = 1;
                --unc;
            }
        }
        choices.assign(W, {});
        for (int w = 0; w < W; ++w) choices[w] = chosenCenters[w];
        return true;
    }

    bool assignFlow(const vector<int> &b, vector<vector<int>> &choices) {
        int W = L + 1;
        int S = 0, T = M + W + 1;
        Dinic din(T + 1);
        for (int e = 0; e < M; ++e) din.add(S, 1 + e, 1);
        vector<vector<pair<int, int>>> optForEdge(M);
        auto addWin = [&](int w, int x, int y, int cap) {
            din.add(1 + M + w, T, cap);
            unsigned long long C = adjw[x] & adjw[y];
            unsigned long long tmp = C;
            while (tmp) {
                int c = __builtin_ctzll(tmp);
                tmp &= tmp - 1;
                if (c != x) {
                    int id = emid[c][x];
                    if (id >= 0) optForEdge[id].push_back({w, c});
                }
                if (y != x && c != y) {
                    int id = emid[c][y];
                    if (id >= 0) optForEdge[id].push_back({w, c});
                }
            }
        };
        addWin(0, b[0], b[0], 1);
        for (int w = 1; w <= L - 1; ++w) addWin(w, b[w - 1], b[w], diagLen(2 * w));
        addWin(L, b[L - 1], b[L - 1], 1);
        for (int e = 0; e < M; ++e) {
            sort(optForEdge[e].begin(), optForEdge[e].end());
            optForEdge[e].erase(unique(optForEdge[e].begin(), optForEdge[e].end()), optForEdge[e].end());
            for (auto [w, c] : optForEdge[e]) din.add(1 + e, 1 + M + w, 1);
        }
        int f = din.maxflow(S, T);
        if (f < M) return false;
        choices.assign(W, {});
        for (int e = 0; e < M; ++e) {
            int node = 1 + e;
            for (auto &ed : din.g[node]) {
                int to = ed.to;
                if (to >= 1 + M && to <= M + W) {
                    int w = to - (1 + M);
                    bool used = false;
                    for (auto &rev : din.g[to])
                        if (rev.to == node && rev.cap > 0) used = true;
                    if (!used) continue;
                    auto [u, v] = edges[e];
                    int x, y;
                    if (w == 0) {
                        x = y = b[0];
                    } else if (w == L) {
                        x = y = b[L - 1];
                    } else {
                        x = b[w - 1];
                        y = b[w];
                    }
                    unsigned long long C = adjw[x] & adjw[y];
                    int center = -1;
                    if (((u == x) || (u == y)) && ((C >> v) & 1))
                        center = v;
                    else if (((v == x) || (v == y)) && ((C >> u) & 1))
                        center = u;
                    else {
                        for (auto [w2, c] : optForEdge[e])
                            if (w2 == w) {
                                center = c;
                                break;
                            }
                    }
                    if (center >= 0) {
                        auto &vec = choices[w];
                        if (find(vec.begin(), vec.end(), center) == vec.end()) vec.push_back(center);
                    }
                }
            }
        }
        for (int w = 0; w < W; ++w) {
            int cap = (w == 0 || w == L) ? 1 : diagLen(2 * w);
            if ((int)choices[w].size() > cap) return false;
        }
        return true;
    }

    bool buildGrid(const vector<int> &b, const vector<vector<int>> &choices, vector<vector<int>> &grid) {
        grid.assign(K, vector<int>(K, 0));
        for (int r = 0; r < K; ++r)
            for (int c = 0; c < K; ++c) {
                int s = r + c;
                if (s & 1) {
                    int t = (s - 1) / 2;
                    grid[r][c] = b[t];
                }
            }
        for (int s = 0; s <= 2 * K - 2; s += 2) {
            int u = s / 2;
            int w;
            if (u == 0)
                w = 0;
            else if (u == K - 1)
                w = L;
            else
                w = u;
            int x, y;
            if (w == 0) {
                x = y = b[0];
            } else if (w == L) {
                x = y = b[L - 1];
            } else {
                x = b[w - 1];
                y = b[w];
            }
            unsigned long long C = adjw[x] & adjw[y];
            if (!C) return false;
            int def = __builtin_ctzll(C);
            int idx = 0;
            auto &ch = choices[w];
            for (int r = 0; r < K; ++r) {
                int c = s - r;
                if (c < 0 || c >= K) continue;
                if (idx < (int)ch.size())
                    grid[r][c] = ch[idx++];
                else
                    grid[r][c] = def;
            }
        }
        return true;
    }

    bool solve(int n, const vector<pair<int, int>> &ed, vector<vector<int>> &grid) {
        N = n;
        edges = ed;
        M = edges.size();
        for (int i = 0; i < N; ++i) adjw[i] = 1ULL << i;
        memset(emid, -1, sizeof emid);
        for (int i = 0; i < M; ++i) {
            auto [a, b] = edges[i];
            adjw[a] |= 1ULL << b;
            adjw[b] |= 1ULL << a;
            emid[a][b] = emid[b][a] = i;
        }
        if (N == 1) {
            K = 1;
            L = 0;
            grid.assign(1, vector<int>(1, 0));
            return true;
        }
        K = (5 * N) / 4;
        if (K < 2) K = 2;
        L = K - 1;
        buildPairCache();
        mt19937 rng(1234567u ^ ((unsigned)N * 1000003u) ^ ((unsigned)M * 998244353u));

        // deterministic solution for trees
        if (N >= 4 && M == N - 1) {
            vector<vector<int>> tg(N);
            for (auto [a, b] : edges) {
                tg[a].push_back(b);
                tg[b].push_back(a);
            }
            vector<int> W;
            vector<char> vis(N, 0);
            function<void(int, int)> dfs = [&](int u, int p) {
                vis[u] = 1;
                W.push_back(u);
                for (int v : tg[u])
                    if (v != p && !vis[v]) {
                        dfs(v, u);
                        W.push_back(u);
                    }
            };
            dfs(0, -1);
            vector<int> b;
            for (int i = 0; i < (int)W.size(); i += 2) b.push_back(W[i]);
            while ((int)b.size() < L) b.push_back(b.back());
            if ((int)b.size() > L) b.resize(L);
            vector<vector<int>> ch(L + 1);
            for (int w = 1; w <= L - 1 && w <= N - 1; ++w) {
                if (2 * w - 1 < (int)W.size()) ch[w].push_back(W[2 * w - 1]);
            }
            vector<vector<int>> g2;
            if (buildGrid(b, ch, g2)) {
                grid = g2;
                return true;
            }
        }

        vector<int> bestB;
        vector<vector<int>> bestChoices;
        bool ok = false;
        auto tryLocal = [&](int maxIter) -> bool {
            vector<int> b;
            if (!localSearch(b, rng, maxIter)) return false;
            vector<vector<int>> ch;
            if (assignFlow(b, ch) || assignGreedyOptions(b, ch)) {
                bestB = b;
                bestChoices = ch;
                return true;
            }
            return false;
        };
        auto tryGreedy = [&](int starts) -> bool {
            vector<int> b;
            vector<vector<int>> ch;
            if (greedyTry(b, ch, starts, rng)) {
                bestB = b;
                bestChoices = ch;
                return true;
            }
            return false;
        };

        if (N < 4) {
            ok = tryGreedy(2000);
        } else {
            ok = tryGreedy(20);
            if (!ok) ok = tryLocal(60);
            if (!ok) ok = tryGreedy(3000);
            if (!ok) ok = tryLocal(2000);
            if (!ok) ok = tryGreedy(20000);
            if (!ok) ok = tryLocal(20000);
        }
        if (!ok) return false;
        return buildGrid(bestB, bestChoices, grid);
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int T;
    cin >> T;
    while (T--) {
        int n, m;
        cin >> n >> m;
        vector<pair<int, int>> ed;
        ed.reserve(m);
        for (int i = 0; i < m; ++i) {
            int a, b;
            cin >> a >> b;
            --a;
            --b;
            if (a > b) swap(a, b);
            ed.push_back({a, b});
        }
        Solver S;
        vector<vector<int>> grid;
        if (!S.solve(n, ed, grid)) {
            // Should never happen for valid tests.
            grid.assign(1, vector<int>(1, 0));
        }
        int K = grid.size();
        cout << K << '\n';
        for (int r = 0; r < K; ++r) {
            for (int c = 0; c < K; ++c) {
                if (c) cout << ' ';
                cout << grid[r][c] + 1;
            }
            cout << '\n';
        }
    }
    return 0;
}

#include <bits/stdc++.h>
using namespace std;

static int n, LOG;
static vector<int> par, dep, tin, tout;
static vector<vector<int>> up;

static bool isAncestor(int a, int b) {
    return tin[a] <= tin[b] && tin[b] <= tout[a];
}

static int lca(int a, int b) {
    if (isAncestor(a, b)) return a;
    if (isAncestor(b, a)) return b;
    for (int j = LOG - 1; j >= 0; --j) {
        if (up[j][a] != up[j][b]) {
            a = up[j][a];
            b = up[j][b];
        }
    }
    return up[0][a];
}

static inline int distance(int a, int b) {
    return dep[a] + dep[b] - 2 * dep[lca(a, b)];
}

struct Choice {
    bool valid = false;
    int type = 0; // 0: root threshold, 1: ordinary distance ball
    int u = 1, k = 0;
    int yes = 0, no = 0, dy = 0, dn = 0;
    int est = 0, maxcnt = 0, dsum = 0, bal = 0;
};

static bool betterChoice(const Choice& a, const Choice& b) {
    if (!b.valid) return a.valid;
    if (!a.valid) return false;
    if (a.est != b.est) return a.est < b.est;
    if (a.maxcnt != b.maxcnt) return a.maxcnt < b.maxcnt;
    if (a.dsum != b.dsum) return a.dsum < b.dsum;
    if (a.bal != b.bal) return a.bal < b.bal;
    return false;
}

static int ask(int u, int k) {
    cout << "? " << u << ' ' << k << '\n' << flush;
    int o;
    if (!(cin >> o)) return -1;
    if (o != 0 && o != 1) return -1;
    return o;
}

static int exactSolve(const vector<int>& cand) {
    int m = (int)cand.size();
    int full = 1 << m;

    vector<char> seen(full, 0);
    vector<int> queryCenter(full, -1), queryRadius(full, -1);
    vector<int> queries;
    queries.reserve(full);

    vector<pair<int, int>> a;
    a.reserve(m);

    for (int u = 1; u <= n; ++u) {
        a.clear();
        for (int i = 0; i < m; ++i) {
            a.push_back({distance(u, cand[i]), i});
        }
        sort(a.begin(), a.end());

        int mask = 0;
        int p = 0;
        while (p < m) {
            int d = a[p].first;
            while (p < m && a[p].first == d) {
                mask |= 1 << a[p].second;
                ++p;
            }
            if (mask == 0 || mask == full) continue;
            if (seen[mask] || seen[full ^ mask]) continue;
            seen[mask] = 1;
            queryCenter[mask] = u;
            queryRadius[mask] = d;
            queries.push_back(mask);
        }
    }

    const int INF = 1e9;
    vector<int> dp(full, INF), sum(full, INF), choice(full, 0);

    for (int mask = 1; mask < full; ++mask) {
        if ((mask & (mask - 1)) == 0) {
            dp[mask] = 0;
            sum[mask] = 0;
            continue;
        }

        int pc = __builtin_popcount((unsigned)mask);
        int best = pc - 1;
        int bestSum = INF;
        int bestBal = INF;
        int bestQ = 0;

        for (int q : queries) {
            int x = mask & q;
            if (x == 0 || x == mask) continue;
            int y = mask ^ x;

            int val = 1 + max(dp[x], dp[y]);
            int total = sum[x] + sum[y] + pc;
            int bal = abs(__builtin_popcount((unsigned)x) -
                          __builtin_popcount((unsigned)y));

            if (val < best ||
                (val == best &&
                 (total < bestSum ||
                  (total == bestSum && bal < bestBal)))) {
                best = val;
                bestSum = total;
                bestBal = bal;
                bestQ = q;
            }
        }

        dp[mask] = best;
        sum[mask] = bestSum;
        choice[mask] = bestQ;
    }

    int mask = full;
    while ((mask & (mask - 1)) != 0) {
        int q = choice[mask];
        int u, r;

        if (q == 0) {
            q = 1 << __builtin_ctz((unsigned)mask);
            int idx = __builtin_ctz((unsigned)q);
            u = cand[idx];
            r = 0;
        } else {
            u = queryCenter[q];
            r = queryRadius[q];
        }

        int o = ask(u, r);
        if (o < 0) return -1;

        if (o == 1) mask &= q;
        else mask &= ~q;
    }

    return cand[__builtin_ctz((unsigned)mask)];
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;

    par.assign(n + 1, 1);
    dep.assign(n + 1, 0);
    vector<vector<int>> children(n + 1), adj(n + 1);

    for (int i = 2; i <= n; ++i) {
        cin >> par[i];
        dep[i] = dep[par[i]] + 1;
        children[par[i]].push_back(i);
        adj[i].push_back(par[i]);
        adj[par[i]].push_back(i);
    }

    tin.assign(n + 1, 0);
    tout.assign(n + 1, 0);
    vector<int> st;
    st.reserve(n);
    st.push_back(1);
    int timer = 0;

    while (!st.empty()) {
        int v = st.back();
        st.pop_back();
        if (v > 0) {
            tin[v] = ++timer;
            st.push_back(-v);
            for (int i = (int)children[v].size() - 1; i >= 0; --i) {
                st.push_back(children[v][i]);
            }
        } else {
            tout[-v] = timer;
        }
    }

    LOG = 1;
    while ((1 << LOG) <= n) ++LOG;
    up.assign(LOG, vector<int>(n + 1, 1));
    for (int v = 2; v <= n; ++v) up[0][v] = par[v];
    for (int j = 1; j < LOG; ++j) {
        for (int v = 1; v <= n; ++v) {
            up[j][v] = up[j - 1][up[j - 1][v]];
        }
    }

    vector<int> Q(n + 1, 0);
    for (int i = 2; i <= n; ++i) {
        Q[i] = 1 + Q[(2 * i) / 3];
    }

    vector<int> cand(n);
    iota(cand.begin(), cand.end(), 1);

    vector<int> markY(n + 1, 0), markN(n + 1, 0);
    int stamp = 0;

    auto makeChoice = [&](int type, int u, int k, int yes, int no,
                          int dy, int dn) {
        Choice c;
        c.valid = true;
        c.type = type;
        c.u = u;
        c.k = k;
        c.yes = yes;
        c.no = no;
        c.dy = dy;
        c.dn = dn;
        c.est = max(Q[yes] + (dy > 1), Q[no] + (dn > 1));
        c.maxcnt = max(yes, no);
        c.dsum = dy + dn;
        c.bal = abs(yes - no);
        return c;
    };

    const int EXACT = 12;
    int answer = -1;

    while (true) {
        int m = (int)cand.size();
        if (m == 1) {
            answer = cand[0];
            break;
        }
        if (m <= EXACT) {
            answer = exactSolve(cand);
            if (answer < 0) return 0;
            break;
        }

        vector<int> cnt(n + 1, 0), rep(n + 1, -1);
        int minD = n, maxD = 0, distinct = 0;
        int largestD = 0, largestM = 0;

        for (int x : cand) {
            int d = dep[x];
            if (cnt[d] == 0) {
                ++distinct;
                rep[d] = x;
            }
            ++cnt[d];
            if (cnt[d] > largestM) {
                largestM = cnt[d];
                largestD = d;
            }
            minD = min(minD, d);
            maxD = max(maxD, d);
        }

        if (minD == maxD) {
            int d = minD;
            vector<int> w(n + 1, 0);
            for (int x : cand) w[x] = 1;
            for (int v = n; v >= 2; --v) w[par[v]] += w[v];

            int bestV = cand[0];
            int bestCost = INT_MAX, bestDiff = INT_MAX;

            for (int v = 1; v <= n; ++v) {
                if (w[v] == 0 || w[v] == m) continue;
                int cost = max(Q[w[v]], Q[m - w[v]]);
                int diff = abs(2 * w[v] - m);
                if (cost < bestCost ||
                    (cost == bestCost && diff < bestDiff)) {
                    bestCost = cost;
                    bestDiff = diff;
                    bestV = v;
                }
            }

            int k = d - dep[bestV];
            int o = ask(bestV, k);
            if (o < 0) return 0;

            vector<int> nc;
            nc.reserve(m);
            for (int x : cand) {
                if (isAncestor(bestV, x) == (o == 1)) nc.push_back(x);
            }
            if (nc.empty()) return 0;
            cand.swap(nc);
            continue;
        }

        Choice best;

        int prefix = 0, prefDistinct = 0;
        for (int d = 0; d < maxD; ++d) {
            prefix += cnt[d];
            if (cnt[d] > 0) ++prefDistinct;
            if (prefix == 0) continue;

            int no = m - prefix;
            if (no == 0) continue;

            int dn = distinct - prefDistinct;
            Choice c = makeChoice(0, 1, d, prefix, no,
                                  prefDistinct, dn);
            if (betterChoice(c, best)) best = c;
        }

        if (!best.valid) {
            int yes = cnt[minD];
            best = makeChoice(0, 1, minD, yes, m - yes,
                              1, distinct - 1);
        }

        struct NodeCand {
            int v, w, cost, diff;
        };

        auto nodeLess = [](const NodeCand& a, const NodeCand& b) {
            if (a.cost != b.cost) return a.cost < b.cost;
            if (a.diff != b.diff) return a.diff < b.diff;
            return dep[a.v] > dep[b.v];
        };

        vector<NodeCand> top;

        if (largestM * 3 >= m) {
            vector<int> w(n + 1, 0);
            for (int x : cand) {
                if (dep[x] == largestD) w[x] = 1;
            }
            for (int v = n; v >= 2; --v) w[par[v]] += w[v];

            for (int v = 1; v <= n; ++v) {
                if (w[v] == 0 || w[v] == largestM) continue;
                NodeCand cur{
                    v,
                    w[v],
                    max(Q[w[v]], Q[largestM - w[v]]),
                    abs(2 * w[v] - largestM)
                };
                if (top.size() < 4 || nodeLess(cur, top.back())) {
                    top.push_back(cur);
                    sort(top.begin(), top.end(), nodeLess);
                    if (top.size() > 4) top.pop_back();
                }
            }

            Choice groupBest;
            for (const auto& nc : top) {
                int v = nc.v;
                int k = largestD - dep[v];

                ++stamp;
                int yes = 0, no = 0, dy = 0, dn = 0;

                for (int x : cand) {
                    if (distance(v, x) <= k) {
                        ++yes;
                        if (markY[dep[x]] != stamp) {
                            markY[dep[x]] = stamp;
                            ++dy;
                        }
                    } else {
                        ++no;
                        if (markN[dep[x]] != stamp) {
                            markN[dep[x]] = stamp;
                            ++dn;
                        }
                    }
                }

                if (yes == 0 || no == 0) continue;
                Choice c = makeChoice(1, v, k, yes, no, dy, dn);
                if (betterChoice(c, groupBest)) groupBest = c;
            }

            if (betterChoice(groupBest, best)) best = groupBest;
        }

        vector<int> centers;
        vector<int> centerMark(n + 1, 0);
        int centerStamp = 0;

        auto addCenter = [&](int u) {
            if (u < 1 || u > n) return;
            if (centerMark[u] == centerStamp) return;
            centerMark[u] = centerStamp;
            centers.push_back(u);
        };

        ++centerStamp;
        addCenter(1);
        addCenter(lca(cand.front(), cand.back()));

        for (int i = 0; i < 6; ++i) {
            int idx = (int)((long long)i * (m - 1) / 5);
            addCenter(cand[idx]);
            addCenter(par[cand[idx]]);
        }

        addCenter(rep[minD]);
        addCenter(par[rep[minD]]);
        addCenter(rep[maxD]);
        addCenter(par[rep[maxD]]);
        addCenter(rep[largestD]);
        addCenter(par[rep[largestD]]);

        if (!top.empty()) addCenter(top.front().v);

        vector<int> dd(n + 1), cntDist(n), bfs;
        bfs.reserve(n);

        for (int u : centers) {
            fill(dd.begin(), dd.end(), -1);
            bfs.clear();
            bfs.push_back(u);
            dd[u] = 0;

            for (size_t p = 0; p < bfs.size(); ++p) {
                int v = bfs[p];
                for (int to : adj[v]) {
                    if (dd[to] == -1) {
                        dd[to] = dd[v] + 1;
                        bfs.push_back(to);
                    }
                }
            }

            fill(cntDist.begin(), cntDist.end(), 0);
            for (int x : cand) ++cntDist[dd[x]];

            int cumulative = 0;
            int bestR = -1;
            int bestC = INT_MAX, bestMax = m, bestBal = m;

            for (int r = 0; r < n; ++r) {
                cumulative += cntDist[r];
                if (cumulative == 0 || cumulative == m) continue;

                int no = m - cumulative;
                int cost = max(Q[cumulative], Q[no]);
                int mc = max(cumulative, no);
                int bal = abs(cumulative - no);

                if (cost < bestC ||
                    (cost == bestC &&
                     (mc < bestMax ||
                      (mc == bestMax && bal < bestBal)))) {
                    bestC = cost;
                    bestMax = mc;
                    bestBal = bal;
                    bestR = r;
                }
            }

            if (bestR < 0) continue;

            ++stamp;
            int yes = 0, no = 0, dy = 0, dn = 0;
            for (int x : cand) {
                if (dd[x] <= bestR) {
                    ++yes;
                    if (markY[dep[x]] != stamp) {
                        markY[dep[x]] = stamp;
                        ++dy;
                    }
                } else {
                    ++no;
                    if (markN[dep[x]] != stamp) {
                        markN[dep[x]] = stamp;
                        ++dn;
                    }
                }
            }

            Choice c = makeChoice(1, u, bestR, yes, no, dy, dn);
            if (betterChoice(c, best)) best = c;
        }

        int o = ask(best.u, best.k);
        if (o < 0) return 0;

        vector<int> nc;
        nc.reserve(m);

        if (best.type == 0) {
            for (int x : cand) {
                if ((dep[x] <= best.k) == (o == 1)) nc.push_back(x);
            }
        } else {
            for (int x : cand) {
                if ((distance(best.u, x) <= best.k) == (o == 1)) {
                    nc.push_back(x);
                }
            }
        }

        if (nc.empty()) return 0;
        cand.swap(nc);
    }

    cout << "! " << answer << '\n' << flush;
    return 0;
}

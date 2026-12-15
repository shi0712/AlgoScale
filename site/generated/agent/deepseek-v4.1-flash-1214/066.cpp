#include <bits/stdc++.h>
#include <immintrin.h>
using namespace std;

static constexpr uint16_t INF = 0xFFFF;

__attribute__((target("avx2")))
static void relaxAVX2(const uint16_t* __restrict src, uint16_t* __restrict dst, int len, uint16_t w2) {
    int i = 0;
    __m256i addv = _mm256_set1_epi16((short)w2);
    for (; i + 16 <= len; i += 16) {
        __m256i x = _mm256_loadu_si256((const __m256i*)(src + i));
        x = _mm256_adds_epu16(x, addv);
        __m256i y = _mm256_loadu_si256((const __m256i*)(dst + i));
        y = _mm256_min_epu16(x, y);
        _mm256_storeu_si256((__m256i*)(dst + i), y);
    }
    for (; i < len; ++i) {
        int cand = (int)src[i] + (int)w2;
        if (cand > (int)INF) cand = INF;
        if (cand < (int)dst[i]) dst[i] = (uint16_t)cand;
    }
}

__attribute__((target("sse4.1")))
static void relaxSSE41(const uint16_t* __restrict src, uint16_t* __restrict dst, int len, uint16_t w2) {
    int i = 0;
    __m128i addv = _mm_set1_epi16((short)w2);
    for (; i + 8 <= len; i += 8) {
        __m128i x = _mm_loadu_si128((const __m128i*)(src + i));
        x = _mm_adds_epu16(x, addv);
        __m128i y = _mm_loadu_si128((const __m128i*)(dst + i));
        y = _mm_min_epu16(x, y);
        _mm_storeu_si128((__m128i*)(dst + i), y);
    }
    for (; i < len; ++i) {
        int cand = (int)src[i] + (int)w2;
        if (cand > (int)INF) cand = INF;
        if (cand < (int)dst[i]) dst[i] = (uint16_t)cand;
    }
}

static void relaxScalar(const uint16_t* __restrict src, uint16_t* __restrict dst, int len, uint16_t w2) {
    for (int i = 0; i < len; ++i) {
        int cand = (int)src[i] + (int)w2;
        if (cand > (int)INF) cand = INF;
        if (cand < (int)dst[i]) dst[i] = (uint16_t)cand;
    }
}

using RelaxFn = void (*)(const uint16_t*, uint16_t*, int, uint16_t);

struct Edge {
    int u, v, w, w2;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m;
    if (!(cin >> n >> m)) return 0;
    vector<vector<int>> adj(n), radj(n);
    struct RawEdge { int x, y, w; };
    vector<RawEdge> raw(m);
    for (int i = 0; i < m; ++i) {
        int x, y, w;
        cin >> x >> y >> w;
        --x; --y;
        raw[i] = {x, y, w};
        adj[x].push_back(y);
        radj[y].push_back(x);
    }

    auto bfs = [&](int src, const vector<vector<int>>& g, vector<char>& vis) {
        vis.assign(n, 0);
        queue<int> q;
        vis[src] = 1;
        q.push(src);
        while (!q.empty()) {
            int u = q.front(); q.pop();
            for (int v : g[u]) {
                if (!vis[v]) {
                    vis[v] = 1;
                    q.push(v);
                }
            }
        }
    };

    vector<char> reach1, reachN;
    bfs(0, adj, reach1);
    bfs(n - 1, radj, reachN);

    if (!reach1[n - 1]) {
        cout << -1 << '\n';
        return 0;
    }

    // Relevant subgraph
    vector<int> id(n, -1);
    int K = 0;
    for (int i = 0; i < n; ++i) {
        if (reach1[i] && reachN[i]) id[i] = K++;
    }

    vector<Edge> edgesRel;
    edgesRel.reserve(m);
    // Deduplicate identical (u,v,w) edges.
    {
        vector<tuple<int,int,int>> tmp;
        tmp.reserve(m);
        for (auto &e : raw) {
            if (id[e.x] == -1 || id[e.y] == -1) continue;
            tmp.emplace_back(id[e.x], id[e.y], e.w);
        }
        sort(tmp.begin(), tmp.end());
        tmp.erase(unique(tmp.begin(), tmp.end()), tmp.end());
        for (auto &[u, v, w] : tmp) {
            edgesRel.push_back({u, v, w, w * w});
        }
    }

    RelaxFn relax = relaxScalar;
    if (__builtin_cpu_supports("avx2")) relax = relaxAVX2;
    else if (__builtin_cpu_supports("sse4.1")) relax = relaxSSE41;

    double best = 1e300;

    auto consider = [&](int T, int S, int L) {
        long long num = (long long)L * T - (long long)S * S;
        if (num < 0) num = 0; // should not happen
        double val = (double)num / ((double)L * L);
        if (val < best) best = val;
    };

    // ---------- Minimum variance simple path 1 -> n ----------
    // All simple paths have at most K-1 edges.
    {
        int maxLen = max(1, K - 1);
        int maxS = 20 * maxLen;
        int stride = maxS + 1;
        vector<uint16_t> cur((size_t)K * stride, INF), nxt((size_t)K * stride, INF);
        vector<int> lo(K), hi(K), nlo(K), nhi(K);

        int s0 = id[0], t0 = id[n - 1];
        cur[(size_t)s0 * stride] = 0;
        fill(lo.begin(), lo.end(), INT_MAX);
        fill(hi.begin(), hi.end(), -1);
        lo[s0] = hi[s0] = 0;

        for (int l = 0; l < maxLen; ++l) {
            int nxtMax = min(maxS, 20 * (l + 1));
            for (int v = 0; v < K; ++v) {
                auto beg = nxt.begin() + (size_t)v * stride;
                fill(beg, beg + nxtMax + 1, INF);
                nlo[v] = INT_MAX;
                nhi[v] = -1;
            }
            bool any = false;
            for (const auto &e : edgesRel) {
                int u = e.u, v = e.v;
                if (hi[u] < 0) continue;
                any = true;
                int a = lo[u], b = hi[u];
                nlo[v] = min(nlo[v], a + e.w);
                nhi[v] = max(nhi[v], b + e.w);
                const uint16_t* srcp = cur.data() + (size_t)u * stride + a;
                uint16_t* dstp = nxt.data() + (size_t)v * stride + (a + e.w);
                relax(srcp, dstp, b - a + 1, (uint16_t)e.w2);
            }
            cur.swap(nxt);
            lo.swap(nlo);
            hi.swap(nhi);
            if (!any) break;

            int L = l + 1;
            if (hi[t0] >= 0) {
                const uint16_t* row = cur.data() + (size_t)t0 * stride;
                for (int S = lo[t0]; S <= hi[t0]; ++S) {
                    uint16_t T = row[S];
                    if (T != INF) consider((int)T, S, L);
                }
            }
        }
    }

    if (best == 0.0) {
        cout << fixed << setprecision(15) << best << '\n';
        return 0;
    }

    // ---------- Minimum variance simple cycle in relevant subgraph ----------
    // Find SCCs with Kosaraju on compact graph.
    {
        vector<vector<int>> g(K), rg(K);
        for (const auto &e : edgesRel) {
            g[e.u].push_back(e.v);
            rg[e.v].push_back(e.u);
        }
        vector<char> vis(K, 0);
        vector<int> order;
        order.reserve(K);
        function<void(int)> dfs1 = [&](int u) {
            vis[u] = 1;
            for (int v : g[u]) if (!vis[v]) dfs1(v);
            order.push_back(u);
        };
        for (int i = 0; i < K; ++i) if (!vis[i]) dfs1(i);

        vector<int> compId(K, -1);
        vector<vector<int>> comps;
        function<void(int,int)> dfs2 = [&](int u, int c) {
            compId[u] = c;
            comps[c].push_back(u);
            for (int v : rg[u]) if (compId[v] == -1) dfs2(v, c);
        };
        reverse(order.begin(), order.end());
        for (int u : order) {
            if (compId[u] == -1) {
                comps.push_back({});
                dfs2(u, (int)comps.size() - 1);
            }
        }

        vector<int> posInComp(K, -1);
        for (auto &comp : comps) {
            sort(comp.begin(), comp.end());
            for (int i = 0; i < (int)comp.size(); ++i) posInComp[comp[i]] = i;
        }

        for (const auto &comp : comps) {
            int sz = (int)comp.size();
            if (sz < 2) continue; // no self-loops in input
            vector<Edge> compEdges;
            for (const auto &e : edgesRel) {
                if (compId[e.u] == compId[e.v] && compId[e.u] == compId[comp[0]]) {
                    compEdges.push_back({posInComp[e.u], posInComp[e.v], e.w, e.w2});
                }
            }
            for (int p = 0; p < sz && best != 0.0; ++p) {
                int t = sz - p; // allowed vertices are component positions p..sz-1
                if (t < 2) continue;
                // Build local edge list for induced subgraph on positions >= p.
                vector<Edge> es;
                es.reserve(compEdges.size());
                for (const auto &e : compEdges) {
                    if (e.u >= p && e.v >= p) {
                        es.push_back({e.u - p, e.v - p, e.w, e.w2});
                    }
                }
                if (es.empty()) continue;

                int maxS = 20 * t;
                int stride = maxS + 1;
                vector<uint16_t> cur((size_t)t * stride, INF);
                vector<uint16_t> nxt((size_t)t * stride, INF);
                vector<int> lo(t), hi(t), nlo(t), nhi(t);
                cur[0] = 0; // vertex 0 = start (component position p), sum 0, T 0
                fill(lo.begin(), lo.end(), INT_MAX);
                fill(hi.begin(), hi.end(), -1);
                lo[0] = hi[0] = 0;

                for (int l = 0; l < t; ++l) {
                    int nxtMax = min(maxS, 20 * (l + 1));
                    for (int v = 0; v < t; ++v) {
                        auto beg = nxt.begin() + (size_t)v * stride;
                        fill(beg, beg + nxtMax + 1, INF);
                        nlo[v] = INT_MAX;
                        nhi[v] = -1;
                    }
                    bool any = false;
                    for (const auto &e : es) {
                        int u = e.u, v = e.v;
                        if (hi[u] < 0) continue;
                        any = true;
                        int a = lo[u], b = hi[u];
                        nlo[v] = min(nlo[v], a + e.w);
                        nhi[v] = max(nhi[v], b + e.w);
                        const uint16_t* srcp = cur.data() + (size_t)u * stride + a;
                        uint16_t* dstp = nxt.data() + (size_t)v * stride + (a + e.w);
                        relax(srcp, dstp, b - a + 1, (uint16_t)e.w2);
                    }
                    cur.swap(nxt);
                    lo.swap(nlo);
                    hi.swap(nhi);
                    if (!any) break;

                    int L = l + 1;
                    if (hi[0] >= 0) {
                        const uint16_t* row = cur.data(); // vertex 0
                        for (int S = lo[0]; S <= hi[0]; ++S) {
                            uint16_t T = row[S];
                            if (T != INF) consider((int)T, S, L);
                        }
                        if (best == 0.0) break;
                    }
                }
            }
        }
    }

    cout << fixed << setprecision(15) << best << '\n';
    return 0;
}

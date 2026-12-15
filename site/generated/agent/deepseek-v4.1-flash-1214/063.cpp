#include <bits/stdc++.h>
using namespace std;

using int64 = long long;
static const int64 INF64 = (int64)4e18;

struct FastScanner {
    static const int BUFSIZE = 1 << 20;
    int idx, size;
    char buf[BUFSIZE];
    FastScanner() : idx(0), size(0) {}
    inline char getChar() {
        if (idx >= size) {
            size = (int)fread(buf, 1, BUFSIZE, stdin);
            idx = 0;
            if (size == 0) return 0;
        }
        return buf[idx++];
    }
    template <class T>
    bool readInt(T &out) {
        char c;
        do {
            c = getChar();
            if (!c) return false;
        } while (c <= ' ');
        bool neg = false;
        if (c == '-') { neg = true; c = getChar(); }
        T val = 0;
        while (c >= '0' && c <= '9') {
            val = val * 10 + (c - '0');
            c = getChar();
        }
        out = neg ? -val : val;
        return true;
    }
};

struct FastOutput {
    static const int BUFSIZE = 1 << 20;
    int idx;
    char buf[BUFSIZE];
    FastOutput() : idx(0) {}
    ~FastOutput() { flush(); }
    inline void flush() {
        if (idx) { fwrite(buf, 1, idx, stdout); idx = 0; }
    }
    inline void pushChar(char c) {
        if (idx == BUFSIZE) flush();
        buf[idx++] = c;
    }
    void writeLL(int64 x) {
        if (x == 0) { pushChar('0'); return; }
        if (x < 0) { pushChar('-'); x = -x; }
        char tmp[24];
        int len = 0;
        while (x > 0) { tmp[len++] = char('0' + x % 10); x /= 10; }
        while (len--) pushChar(tmp[len]);
    }
};

struct Edge {
    int a, b;
    int64 w;
    int f; // -1: b->a, 0: none, 1: a->b
};

struct Dinic {
    int n;
    vector<int> head, level, cur, to, nxt, cap;
    vector<int> q;

    void init(int n_) {
        n = n_;
        head.assign(n, -1);
        level.resize(n);
        cur.resize(n);
        q.resize(n);
        to.clear();
        nxt.clear();
        cap.clear();
    }
    inline int addEdge(int u, int v, int c) {
        int id = (int)to.size();
        to.push_back(v); cap.push_back(c); nxt.push_back(head[u]); head[u] = id;
        to.push_back(u); cap.push_back(0); nxt.push_back(head[v]); head[v] = id + 1;
        return id;
    }
    bool bfs(int s, int t) {
        fill(level.begin(), level.end(), -1);
        int qh = 0, qt = 0;
        level[s] = 0;
        q[qt++] = s;
        while (qh < qt) {
            int u = q[qh++];
            for (int e = head[u]; e != -1; e = nxt[e]) {
                if (cap[e] > 0) {
                    int v = to[e];
                    if (level[v] < 0) {
                        level[v] = level[u] + 1;
                        if (v == t) return true;
                        q[qt++] = v;
                    }
                }
            }
        }
        return level[t] >= 0;
    }
    int dfs(int u, int t, int pushed) {
        if (u == t || pushed == 0) return pushed;
        for (int &e = cur[u]; e != -1; e = nxt[e]) {
            if (cap[e] > 0) {
                int v = to[e];
                if (level[v] == level[u] + 1) {
                    int tr = dfs(v, t, min(pushed, cap[e]));
                    if (tr) {
                        cap[e] -= tr;
                        cap[e ^ 1] += tr;
                        return tr;
                    }
                }
            }
        }
        return 0;
    }
    int maxflow(int s, int t) {
        int flow = 0;
        while (bfs(s, t)) {
            for (int i = 0; i < n; ++i) cur[i] = head[i];
            while (int pushed = dfs(s, t, 1000000000)) {
                flow += pushed;
            }
        }
        return flow;
    }
};

struct ArcRecord {
    int edgeId;
    int newF;
    int arcIdx;
};

int main() {
    FastScanner fs;
    FastOutput fo;
    int T;
    if (!fs.readInt(T)) return 0;

    vector<int64> r, c;
    vector<Edge> edges;
    vector<int64> H;
    vector<vector<int>> adj;
    vector<int64> distv;
    vector<int> bucketNodes[105];
    vector<ArcRecord> arcInfo;
    Dinic din;

    for (int tc = 0; tc < T; ++tc) {
        int n, m, k;
        fs.readInt(n); fs.readInt(m); fs.readInt(k);
        r.resize((size_t)n * (m - 1));
        for (int i = 0; i < n; ++i)
            for (int j = 0; j < m - 1; ++j)
                fs.readInt(r[(size_t)i * (m - 1) + j]);
        c.resize((size_t)(n - 1) * m);
        for (int i = 0; i < n - 1; ++i)
            for (int j = 0; j < m; ++j)
                fs.readInt(c[(size_t)i * m + j]);

        int N = (m == 2) ? 2 : (2 + (m - 2) * n);

        auto gridId = [&](int i, int j) -> int {
            if (j == 0) return 0;
            if (j == m - 1) return 1;
            return 2 + (j - 1) * n + i;
        };

        edges.clear();
        edges.reserve((size_t)n * (m - 1) + (size_t)(n - 1) * (m - 2) + 4);
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < m - 1; ++j) {
                int u = gridId(i, j);
                int v = gridId(i, j + 1);
                int64 w = r[(size_t)i * (m - 1) + j];
                edges.push_back({u, v, w, 0});
            }
        }
        for (int i = 0; i < n - 1; ++i) {
            for (int j = 1; j < m - 1; ++j) {
                int u = gridId(i, j);
                int v = gridId(i + 1, j);
                int64 w = c[(size_t)i * m + j];
                edges.push_back({u, v, w, 0});
            }
        }

        int E = (int)edges.size();
        adj.assign(N, {});
        for (int e = 0; e < E; ++e) {
            adj[edges[e].a].push_back(e);
            adj[edges[e].b].push_back(e);
        }

        // initial shortest distances from source in the undirected graph
        H.assign(N, INF64);
        {
            priority_queue<pair<int64,int>, vector<pair<int64,int>>,
                           greater<pair<int64,int>>> pq;
            H[0] = 0;
            pq.push({0, 0});
            while (!pq.empty()) {
                auto [d, u] = pq.top(); pq.pop();
                if (d != H[u]) continue;
                for (int eid : adj[u]) {
                    const Edge &ed = edges[eid];
                    int v = (ed.a == u ? ed.b : ed.a);
                    int64 nd = d + ed.w;
                    if (nd < H[v]) {
                        H[v] = nd;
                        pq.push({nd, v});
                    }
                }
            }
        }
        int64 D = H[1];
        int64 L = D + k;

        long long answerOps = 0;
        din.init(N);
        distv.resize(N);

        while (true) {
            int64 t64 = L - H[1];
            if (t64 <= 0) break;
            int lim = (int)t64; // <= k <= 100
            if (lim > 104) lim = 104;

            fill(distv.begin(), distv.end(), INF64);
            for (int d = 0; d <= lim; ++d) bucketNodes[d].clear();

            distv[0] = 0;
            bucketNodes[0].push_back(0);

            bool found = false;
            int C = lim;
            for (int d = 0; d < lim && !found; ++d) {
                auto &vec = bucketNodes[d];
                for (size_t qi = 0; qi < vec.size(); ++qi) {
                    int v = vec[qi];
                    if (distv[v] != d) continue;
                    if (v == 1) {
                        found = true;
                        C = d;
                        break;
                    }
                    for (int eid : adj[v]) {
                        const Edge &ed = edges[eid];
                        int to;
                        int64 cost;
                        if (ed.f == 0) {
                            to = (ed.a == v ? ed.b : ed.a);
                            cost = ed.w;
                        } else if (ed.f == 1) {
                            if (v != ed.b) continue;
                            to = ed.a;
                            cost = -ed.w;
                        } else {
                            if (v != ed.a) continue;
                            to = ed.b;
                            cost = -ed.w;
                        }
                        int64 rc = cost + H[v] - H[to];
                        if (rc < 0) rc = 0;
                        if (rc >= lim - d) continue;
                        int nd = d + (int)rc;
                        if ((int64)nd < distv[to]) {
                            distv[to] = nd;
                            bucketNodes[nd].push_back(to);
                        }
                    }
                }
                if (found) break;
            }

            if (found) {
                for (int v = 0; v < N; ++v) {
                    int64 delta = (distv[v] <= C ? distv[v] : C);
                    H[v] += delta;
                }

                din.init(N);
                arcInfo.clear();
                arcInfo.reserve(E);
                for (int eid = 0; eid < E; ++eid) {
                    const Edge &ed = edges[eid];
                    if (ed.f == 0) {
                        if (ed.w + H[ed.a] - H[ed.b] == 0) {
                            int idx = din.addEdge(ed.a, ed.b, 1);
                            arcInfo.push_back({eid, 1, idx});
                        }
                        if (ed.w + H[ed.b] - H[ed.a] == 0) {
                            int idx = din.addEdge(ed.b, ed.a, 1);
                            arcInfo.push_back({eid, -1, idx});
                        }
                    } else if (ed.f == 1) {
                        if (-ed.w + H[ed.b] - H[ed.a] == 0) {
                            int idx = din.addEdge(ed.b, ed.a, 1);
                            arcInfo.push_back({eid, 0, idx});
                        }
                    } else {
                        if (-ed.w + H[ed.a] - H[ed.b] == 0) {
                            int idx = din.addEdge(ed.a, ed.b, 1);
                            arcInfo.push_back({eid, 0, idx});
                        }
                    }
                }
                int aug = din.maxflow(0, 1);
                for (const auto &rec : arcInfo) {
                    if (din.cap[rec.arcIdx] == 0) {
                        edges[rec.edgeId].f = rec.newF;
                    }
                }
                answerOps += (long long)aug * (L - H[1]);
            } else {
                for (int v = 0; v < N; ++v) {
                    int64 delta = (distv[v] <= lim ? distv[v] : lim);
                    H[v] += delta;
                }
                break;
            }
        }

        // Recover potentials for all original grid vertices.
        auto pot = [&](int i, int j) -> int64 {
            if (j == 0) return H[0];
            if (j == m - 1) return H[1];
            return H[2 + (j - 1) * n + i];
        };

        fo.writeLL(answerOps);
        fo.pushChar('\n');

        // horizontal weights
        for (int i = 0; i < n; ++i) {
            for (int j = 0; j < m - 1; ++j) {
                if (j) fo.pushChar(' ');
                int64 orig = r[(size_t)i * (m - 1) + j];
                int64 diff = llabs(pot(i, j) - pot(i, j + 1));
                int64 val = orig > diff ? orig : diff;
                fo.writeLL(val);
            }
            fo.pushChar('\n');
        }
        // vertical weights
        for (int i = 0; i < n - 1; ++i) {
            for (int j = 0; j < m; ++j) {
                if (j) fo.pushChar(' ');
                int64 orig = c[(size_t)i * m + j];
                int64 diff = llabs(pot(i, j) - pot(i + 1, j));
                int64 val = orig > diff ? orig : diff;
                fo.writeLL(val);
            }
            fo.pushChar('\n');
        }
    }
    return 0;
}

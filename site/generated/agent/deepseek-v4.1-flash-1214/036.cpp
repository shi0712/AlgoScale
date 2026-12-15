#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

struct FastScanner {
    static const int BUFSIZE = 1 << 20;
    char buf[BUFSIZE];
    int idx, size;
    FastScanner() : idx(0), size(0) {}
    inline char read() {
        if (idx >= size) {
            size = (int)fread(buf, 1, BUFSIZE, stdin);
            idx = 0;
            if (size <= 0) return 0;
        }
        return buf[idx++];
    }
    template <class T>
    bool nextInt(T &out) {
        char c;
        do {
            c = read();
            if (!c) return false;
        } while (c <= ' ');
        T val = 0;
        while (c >= '0' && c <= '9') {
            val = (T)(val * 10 + (c - '0'));
            c = read();
        }
        out = val;
        return true;
    }
};

struct DSU {
    vector<int> p, sz;
    DSU(int n) : p(n), sz(n, 1) {
        for (int i = 0; i < n; i++) p[i] = i;
    }
    int find(int x) {
        while (p[x] != x) {
            p[x] = p[p[x]];
            x = p[x];
        }
        return x;
    }
    int unite(int a, int b) {
        a = find(a);
        b = find(b);
        if (a == b) return a;
        if (sz[a] < sz[b]) swap(a, b);
        p[b] = a;
        sz[a] += sz[b];
        return a;
    }
};

struct Edge {
    int u, v, w;
};

int main() {
    FastScanner fs;
    int n, m, k;
    if (!fs.nextInt(n)) return 0;
    fs.nextInt(m);
    fs.nextInt(k);

    vector<Edge> edges(m);
    for (int i = 0; i < m; i++) {
        int u, v, w;
        fs.nextInt(u);
        fs.nextInt(v);
        fs.nextInt(w);
        edges[i] = {u - 1, v - 1, w};
    }

    int totalNodes = 2 * n - 1;
    vector<int> v((size_t)totalNodes * k);
    vector<ll> c(k);
    ll maxA = 0;
    for (int j = 0; j < k; j++) {
        ll cj;
        fs.nextInt(cj);
        c[j] = cj;
        for (int i = 0; i < n; i++) {
            int a;
            fs.nextInt(a);
            v[(size_t)i * k + j] = a;
            if ((ll)a > maxA) maxA = (ll)a;
        }
    }

    // Build MST T of the original graph.
    sort(edges.begin(), edges.end(), [](const Edge &A, const Edge &B) {
        return A.w < B.w;
    });
    vector<array<int, 3>> tedges;
    tedges.reserve(n > 0 ? n - 1 : 0);
    ll W0 = 0;
    ll maxT = 0;
    {
        DSU d2(n);
        tedges.clear();
        W0 = 0;
        maxT = 0;
        int need = n - 1;
        for (int i = 0; i < m && need > 0; i++) {
            const Edge &e = edges[i];
            int ru = d2.find(e.u), rv = d2.find(e.v);
            if (ru != rv) {
                d2.unite(ru, rv);
                tedges.push_back({e.u, e.v, e.w});
                W0 += e.w;
                if ((ll)e.w > maxT) maxT = (ll)e.w;
                need--;
            }
        }
    }
    edges.clear();
    edges.shrink_to_fit();

    if (k == 0) {
        printf("%lld\n", W0);
        return 0;
    }

    // Build Kruskal reconstruction tree of T.
    vector<int> par(totalNodes, -1), birth(totalNodes, 0);
    DSU dsu2(n);
    vector<int> compNode(n);
    for (int i = 0; i < n; i++) compNode[i] = i;
    int nxt = n;
    for (auto &e : tedges) {
        int ru = dsu2.find(e[0]);
        int rv = dsu2.find(e[1]);
        int l = compNode[ru];
        int r = compNode[rv];
        int id = nxt++;
        birth[id] = e[2];
        par[l] = id;
        par[r] = id;
        const int *vl = &v[(size_t)l * k];
        const int *vr = &v[(size_t)r * k];
        int *vi = &v[(size_t)id * k];
        for (int j = 0; j < k; j++) vi[j] = min(vl[j], vr[j]);
        int nr = dsu2.unite(ru, rv);
        compNode[nr] = id;
    }
    tedges.clear();
    tedges.shrink_to_fit();

    ll Wmax = max(maxT, maxA);

    int SZ = 1 << k;
    int full = SZ - 1;
    vector<ll> F(SZ, 0);
    int pv[20], pj[20];
    for (int id = 0; id < nxt; id++) {
        ll b = birth[id];
        ll d = (par[id] == -1) ? Wmax : min((ll)birth[par[id]], Wmax);
        if (d <= b) continue;
        const int *vv = &v[(size_t)id * k];
        int cnt = 0;
        int sigma = 0;
        for (int j = 0; j < k; j++) {
            int val = vv[j];
            if ((ll)val <= b) {
                sigma |= (1 << j);
            } else if ((ll)val < d) {
                pv[cnt] = val;
                pj[cnt] = j;
                cnt++;
            }
        }
        for (int i = 1; i < cnt; i++) {
            int val = pv[i], jj = pj[i], t2 = i - 1;
            while (t2 >= 0 && pv[t2] > val) {
                pv[t2 + 1] = pv[t2];
                pj[t2 + 1] = pj[t2];
                t2--;
            }
            pv[t2 + 1] = val;
            pj[t2 + 1] = jj;
        }
        ll cur = b;
        for (int i = 0; i < cnt; i++) {
            ll val = pv[i];
            if (val > cur) {
                F[sigma] += val - cur;
                cur = val;
            }
            sigma |= (1 << pj[i]);
        }
        if (d > cur) F[sigma] += d - cur;
    }

    // Compute t[j][j'] = minimum threshold where hubs j and j' share a cluster.
    vector<int> t(k * k, INT_MAX);
    for (int id = 0; id < nxt; id++) {
        int b = birth[id];
        const int *vv = &v[(size_t)id * k];
        for (int j = 0; j < k; j++) {
            int vj = vv[j];
            for (int j2 = j + 1; j2 < k; j2++) {
                int val = b;
                if (vj > val) val = vj;
                if (vv[j2] > val) val = vv[j2];
                if (val < t[j * k + j2]) {
                    t[j * k + j2] = val;
                    t[j2 * k + j] = val;
                }
            }
        }
    }

    // MST weight on every subset of hubs using edge weights t.
    vector<ll> mst(SZ, 0);
    int dist[20];
    for (int mask = 1; mask < SZ; mask++) {
        if ((mask & (mask - 1)) == 0) {
            mst[mask] = 0;
            continue;
        }
        int start = __builtin_ctz((unsigned)mask);
        int inTree = 1 << start;
        ll cost = 0;
        for (int j = 0; j < k; j++) {
            if ((mask >> j & 1) && j != start) dist[j] = t[start * k + j];
        }
        int need = __builtin_popcount((unsigned)mask) - 1;
        while (need > 0) {
            int best = -1, bd = INT_MAX;
            for (int j = 0; j < k; j++) {
                if ((mask >> j & 1) && !(inTree >> j & 1)) {
                    if (dist[j] < bd) {
                        bd = dist[j];
                        best = j;
                    }
                }
            }
            inTree |= (1 << best);
            cost += bd;
            for (int j = 0; j < k; j++) {
                if ((mask >> j & 1) && !(inTree >> j & 1)) {
                    int w = t[best * k + j];
                    if (w < dist[j]) dist[j] = w;
                }
            }
            need--;
        }
        mst[mask] = cost;
    }

    // SOS / zeta transform over F
    vector<ll> Z = F;
    for (int bit = 0; bit < k; bit++) {
        for (int mask = 0; mask < SZ; mask++) {
            if (mask >> bit & 1) Z[mask] += Z[mask ^ (1 << bit)];
        }
    }

    vector<ll> sumC(SZ, 0);
    for (int mask = 1; mask < SZ; mask++) {
        int lb = mask & (-mask);
        int j = __builtin_ctz((unsigned)lb);
        sumC[mask] = sumC[mask ^ lb] + c[j];
    }

    ll ans = W0;
    for (int mask = 1; mask < SZ; mask++) {
        ll cand = sumC[mask] + mst[mask] + Z[full ^ mask];
        if (cand < ans) ans = cand;
    }
    printf("%lld\n", ans);
    return 0;
}

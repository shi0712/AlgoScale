#include <algorithm>
#include <cstdint>
#include <functional>
#include <iostream>
#include <queue>
#include <utility>
#include <vector>

using namespace std;

static constexpr uint32_t MOD = 998244353;

struct Mat {
    uint32_t a00, a01, a10, a11;
};

inline Mat mul(const Mat& A, const Mat& B) {
    return {
        uint32_t(((uint64_t)A.a00 * B.a00 + (uint64_t)A.a01 * B.a10) % MOD),
        uint32_t(((uint64_t)A.a00 * B.a01 + (uint64_t)A.a01 * B.a11) % MOD),
        uint32_t(((uint64_t)A.a10 * B.a00 + (uint64_t)A.a11 * B.a10) % MOD),
        uint32_t(((uint64_t)A.a10 * B.a01 + (uint64_t)A.a11 * B.a11) % MOD)
    };
}

int n;
vector<vector<int>> adj;
vector<int> par, sz, heavy, light_sz;

// GBBT storage:
// Nodes 1..n are Compress nodes (original tree vertices).
// Nodes (n+1)..tot are Rake internal nodes.
int tot;
vector<int> fa, rake_root;
vector<int> ch0, ch1;
vector<Mat> mat;
vector<uint32_t> rake_p, rake_q;
vector<uint8_t> in_S;

inline pair<uint32_t, uint32_t> get_pq(int x) {
    if (x <= n) return {mat[x].a00, mat[x].a10};
    return {rake_p[x], rake_q[x]};
}

inline void pull_rake(int x) {
    auto [p1, q1] = get_pq(ch0[x]);
    auto [p2, q2] = get_pq(ch1[x]);
    rake_p[x] = uint32_t((uint64_t)p1 * p2 % MOD);
    rake_q[x] = uint32_t(((uint64_t)p1 * q2 + (uint64_t)q1 * p2) % MOD);
}

inline void pull_compress(int u) {
    uint32_t p = 1, q = 0;
    int rr = rake_root[u];
    if (rr) {
        auto [rp, rq] = get_pq(rr);
        p = rp;
        q = rq;
    }
    Mat cur;
    if (!in_S[u]) {
        cur = {p, 0, p, 0};
    } else {
        uint32_t pq = p + q;
        if (pq >= MOD) pq -= MOD;
        cur = {pq, p, q, p};
    }
    if (ch0[u]) cur = mul(mat[ch0[u]], cur);
    if (ch1[u]) cur = mul(cur, mat[ch1[u]]);
    mat[u] = cur;
}

int build_compress_range(const vector<int>& path, const vector<int>& pref, int l, int r) {
    int total_w = pref[r + 1] - pref[l];
    int target = pref[l] + (total_w + 1) / 2;
    auto it = lower_bound(pref.begin() + l + 1, pref.begin() + r + 1, target);
    int m = int(it - pref.begin()) - 1;
    int u = path[m];
    if (l <= m - 1) {
        int lc = build_compress_range(path, pref, l, m - 1);
        ch0[u] = lc;
        fa[lc] = u;
    }
    if (m + 1 <= r) {
        int rc = build_compress_range(path, pref, m + 1, r);
        ch1[u] = rc;
        fa[rc] = u;
    }
    pull_compress(u);
    return u;
}

int build_compress(int top) {
    vector<int> path;
    for (int u = top; u != 0; u = heavy[u]) {
        path.push_back(u);
    }

    for (int u : path) {
        using P = pair<int, int>;
        priority_queue<P, vector<P>, greater<P>> pq;
        for (int v : adj[u]) {
            if (v == par[u] || v == heavy[u]) continue;
            int r = build_compress(v);
            pq.push({sz[v], r});
        }
        if (pq.empty()) {
            rake_root[u] = 0;
        } else {
            while (pq.size() > 1) {
                auto [w1, x1] = pq.top();
                pq.pop();
                auto [w2, x2] = pq.top();
                pq.pop();
                int id = ++tot;
                ch0[id] = x1;
                ch1[id] = x2;
                fa[x1] = id;
                fa[x2] = id;
                pull_rake(id);
                pq.push({w1 + w2, id});
            }
            int rr = pq.top().second;
            rake_root[u] = rr;
            fa[rr] = u;
        }
    }

    int k = (int)path.size();
    vector<int> pref(k + 1, 0);
    for (int i = 0; i < k; ++i) {
        pref[i + 1] = pref[i] + light_sz[path[i]];
    }
    return build_compress_range(path, pref, 0, k - 1);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;
    if (n == 1) return 0;

    adj.assign(n + 1, {});
    for (int i = 0; i < n - 1; ++i) {
        int u, v;
        cin >> u >> v;
        adj[u].push_back(v);
        adj[v].push_back(u);
    }

    vector<int> seq(n - 1);
    for (int i = 0; i < n - 1; ++i) {
        cin >> seq[i];
    }

    // Iterative HLD preprocessing rooted at vertex 1
    par.assign(n + 1, 0);
    sz.assign(n + 1, 1);
    heavy.assign(n + 1, 0);
    light_sz.assign(n + 1, 0);

    vector<int> order;
    order.reserve(n);
    order.push_back(1);
    for (int i = 0; i < n; ++i) {
        int u = order[i];
        for (int v : adj[u]) {
            if (v == par[u]) continue;
            par[v] = u;
            order.push_back(v);
        }
    }

    for (int i = n - 1; i >= 0; --i) {
        int u = order[i];
        int max_c = 0;
        for (int v : adj[u]) {
            if (v == par[u]) continue;
            sz[u] += sz[v];
            if (sz[v] > max_c) {
                max_c = sz[v];
                heavy[u] = v;
            }
        }
        light_sz[u] = sz[u] - max_c;
    }

    int max_nodes = 2 * n + 5;
    tot = n;
    fa.assign(max_nodes, 0);
    ch0.assign(max_nodes, 0);
    ch1.assign(max_nodes, 0);
    rake_root.assign(n + 1, 0);
    mat.assign(n + 1, {1, 0, 0, 1});
    rake_p.assign(max_nodes, 1);
    rake_q.assign(max_nodes, 0);
    in_S.assign(n + 1, 0);

    int global_root = build_compress(1);
    fa[global_root] = 0;

    vector<uint32_t> pow2(n + 1, 1);
    for (int i = 1; i <= n; ++i) {
        pow2[i] = pow2[i - 1] * 2;
        if (pow2[i] >= MOD) pow2[i] -= MOD;
    }

    int exp2 = 0;
    for (int x : seq) {
        int unproc_neighbors = 0;
        for (int v : adj[x]) {
            if (!in_S[v]) ++unproc_neighbors;
        }
        exp2 += unproc_neighbors - 1;

        in_S[x] = 1;
        for (int cur = x; cur != 0; cur = fa[cur]) {
            if (cur <= n) pull_compress(cur);
            else pull_rake(cur);
        }

        uint32_t ans = uint32_t((uint64_t)pow2[exp2] * mat[global_root].a10 % MOD);
        cout << ans << '\n';
    }

    return 0;
}

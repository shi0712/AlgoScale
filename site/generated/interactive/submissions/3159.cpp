#include <bits/stdc++.h>
using namespace std;

using ll = long long;

int n, root;
vector<vector<int>> adj, children;
vector<int> depthv, preorder, value;
vector<char> known;

ll ask(const vector<int>& nodes) {
    cout << "? 1 " << nodes.size();
    for (int u : nodes) cout << ' ' << u;
    cout << '\n' << flush;

    ll x;
    if (!(cin >> x)) exit(0);
    if (x == -1) exit(0);
    return x;
}

void toggle(int u) {
    cout << "? 2 " << u << '\n' << flush;
}

int find_root() {
    vector<char> in(n + 1, 1);
    in[0] = 0;
    int start = 1;

    while (true) {
        int total = 0;
        for (int v = 1; v <= n; v++) total += in[v];
        if (total == 1) return start;

        vector<int> p(n + 1, 0), ord;
        vector<char> seen(n + 1, 0);
        vector<int> st;
        st.push_back(start);
        seen[start] = 1;

        while (!st.empty()) {
            int v = st.back();
            st.pop_back();
            ord.push_back(v);
            for (int y : adj[v]) {
                if (in[y] && !seen[y]) {
                    seen[y] = 1;
                    p[y] = v;
                    st.push_back(y);
                }
            }
        }

        vector<int> sz(n + 1, 0);
        for (int v : ord) sz[v] = 1;
        for (int i = (int)ord.size() - 1; i >= 0; i--) {
            int v = ord[i];
            if (p[v] != 0) sz[p[v]] += sz[v];
        }

        int x = ord[0];
        for (int v : ord) {
            int mx = total - sz[v];
            for (int y : adj[v]) {
                if (in[y] && p[y] == v) mx = max(mx, sz[y]);
            }
            if (mx * 2 <= total) {
                x = v;
                break;
            }
        }

        vector<int> cid(n + 1, -1);
        vector<vector<int>> comps;
        vector<int> reps;
        cid[x] = -2;

        for (int y : adj[x]) {
            if (!in[y] || cid[y] != -1) continue;
            int id = (int)comps.size();
            comps.emplace_back();
            reps.push_back(y);

            vector<int> st2;
            st2.push_back(y);
            cid[y] = id;
            while (!st2.empty()) {
                int v = st2.back();
                st2.pop_back();
                comps[id].push_back(v);
                for (int z : adj[v]) {
                    if (in[z] && z != x && cid[z] == -1) {
                        cid[z] = id;
                        st2.push_back(z);
                    }
                }
            }
        }

        int d = (int)comps.size();
        vector<vector<int>> qs;
        vector<ll> base;
        vector<int> add;
        vector<int> codes;
        bool weighted = (1LL * d * (d + 1) <= n);

        if (weighted) {
            vector<int> nodes;
            for (int i = 0; i < d; i++) {
                int w = i + 1;
                for (int t = 0; t < 2 * w; t++) nodes.push_back(reps[i]);
            }
            int a = 0;
            if ((int)nodes.size() + 2 <= n) {
                nodes.push_back(x);
                nodes.push_back(x);
                a = 1;
            }
            qs.push_back(nodes);
            base.push_back(1LL * d * (d + 1) / 2);
            add.push_back(a);
        } else {
            int bits = 1;
            while ((1LL << bits) <= d) bits++;
            codes.resize(d);
            for (int i = 0; i < d; i++) codes[i] = i + 1;

            vector<vector<int>> qv(bits);
            vector<ll> bbase(bits);
            for (int j = 0; j < bits; j++) {
                for (int i = 0; i < d; i++) {
                    if ((codes[i] >> j) & 1) {
                        qv[j].push_back(reps[i]);
                        qv[j].push_back(reps[i]);
                    }
                }
                bbase[j] = (ll)qv[j].size() / 2;
            }

            int bestBit = 0;
            for (int j = 1; j < bits; j++) {
                if (qv[j].size() < qv[bestBit].size()) bestBit = j;
            }

            vector<int> a(bits, 0);
            if ((int)qv[bestBit].size() + 2 <= n) {
                qv[bestBit].push_back(x);
                qv[bestBit].push_back(x);
                a[bestBit] = 1;
            }

            qs = qv;
            base = bbase;
            add = a;
        }

        vector<ll> before(qs.size()), after(qs.size());
        for (int j = 0; j < (int)qs.size(); j++) before[j] = ask(qs[j]);

        toggle(x);

        for (int j = 0; j < (int)qs.size(); j++) after[j] = ask(qs[j]);

        vector<ll> cnt(qs.size());
        for (int j = 0; j < (int)qs.size(); j++) {
            ll diff = after[j] - before[j];
            if (diff < 0) diff = -diff;
            cnt[j] = diff / 4;
            if (after[j] != before[j]) {
                known[x] = 1;
                value[x] = (after[j] > before[j] ? 1 : -1);
            }
        }

        int chosen = -2;
        for (int opt = -1; opt < d; opt++) {
            bool ok = true;
            for (int j = 0; j < (int)qs.size(); j++) {
                ll e;
                if (weighted) {
                    e = base[j];
                    if (opt >= 0) e -= opt + 1;
                } else {
                    e = base[j];
                    if (opt >= 0 && ((codes[opt] >> j) & 1)) e -= 1;
                }
                e += add[j];
                if (e != cnt[j]) {
                    ok = false;
                    break;
                }
            }
            if (ok) {
                chosen = opt;
                break;
            }
        }

        if (chosen == -2) exit(0);
        if (chosen == -1) return x;

        fill(in.begin(), in.end(), 0);
        for (int v : comps[chosen]) in[v] = 1;
        start = reps[chosen];
    }
}

void build_tree(int r) {
    vector<int> parentv(n + 1, 0);
    depthv.assign(n + 1, 0);
    preorder.clear();
    children.assign(n + 1, vector<int>());

    vector<int> st;
    st.push_back(r);
    parentv[r] = 0;

    while (!st.empty()) {
        int v = st.back();
        st.pop_back();
        preorder.push_back(v);
        for (int y : adj[v]) {
            if (y == parentv[v]) continue;
            parentv[y] = v;
            depthv[y] = depthv[v] + 1;
            st.push_back(y);
        }
    }

    for (int v = 1; v <= n; v++) {
        if (parentv[v] != 0) children[parentv[v]].push_back(v);
    }
}

struct Chunk {
    vector<int> sel;
    vector<ll> c, mult, coeff;
    vector<int> nodes;
    ll k = 0;
};

bool make_chunk(const vector<int>& unk, int pos, int len, Chunk& out, bool needNodes) {
    vector<char> is(n + 1, 0);
    vector<ll> code(n + 1, 0);

    out.sel.clear();
    out.coeff.clear();
    out.nodes.clear();

    for (int i = 0; i < len; i++) {
        int v = unk[pos + i];
        is[v] = 1;
        out.sel.push_back(v);
    }

    int rank = 0;
    for (int i = len - 1; i >= 0; i--) {
        int v = unk[pos + i];
        code[v] = 1LL << rank;
        rank++;
    }

    vector<ll> c(n + 1, 0), m(n + 1, 0);

    for (int i = n - 1; i >= 0; i--) {
        int v = preorder[i];
        ll sum = 0;
        for (int u : children[v]) sum += c[u];
        c[v] = is[v] ? code[v] : sum;
    }

    for (int i = n - 1; i >= 0; i--) {
        int v = preorder[i];
        ll sum = 0;
        for (int u : children[v]) sum += c[u];
        m[v] = c[v] - sum;
    }

    for (int v = 1; v <= n; v++) {
        if (m[v] < 0) return false;
    }

    int parity = 0;
    for (int v = 1; v <= n; v++) {
        if ((m[v] & 1LL) && ((depthv[v] + 1) & 1)) parity ^= 1;
    }

    if (parity) {
        c[root]++;
        m[root]++;
    }

    ll k = 0;
    for (int v = 1; v <= n; v++) {
        if (m[v] < 0) return false;
        k += m[v];
    }
    if (k < 1 || k > n) return false;

    out.c.swap(c);
    out.mult.swap(m);
    out.k = k;
    for (int v : out.sel) out.coeff.push_back(out.c[v]);

    if (needNodes) {
        out.nodes.reserve((size_t)k);
        for (int v = 1; v <= n; v++) {
            for (ll t = 0; t < out.mult[v]; t++) out.nodes.push_back(v);
        }
    }

    return true;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;
    adj.assign(n + 1, vector<int>());
    for (int i = 0; i < n - 1; i++) {
        int u, v;
        cin >> u >> v;
        adj[u].push_back(v);
        adj[v].push_back(u);
    }

    known.assign(n + 1, 0);
    value.assign(n + 1, 0);

    root = find_root();
    if (root < 1) return 0;

    build_tree(root);

    vector<int> unk;
    for (int v : preorder) {
        if (!known[v]) unk.push_back(v);
    }

    int U = (int)unk.size();
    const int MAXL = 16;
    const int INF = 1000000000;

    vector<int> dp(U + 1, INF), choice(U + 1, -1);
    dp[0] = 0;

    for (int pos = 0; pos < U; pos++) {
        if (dp[pos] >= INF) continue;
        int lim = min(MAXL, U - pos);
        for (int len = 1; len <= lim; len++) {
            Chunk tmp;
            if (!make_chunk(unk, pos, len, tmp, false)) continue;
            int to = pos + len;
            int cand = dp[pos] + 1;
            if (cand < dp[to] || (cand == dp[to] && len > choice[to])) {
                dp[to] = cand;
                choice[to] = len;
            }
        }
    }

    int pos = 0;
    while (pos < U) {
        int len = choice[pos];
        if (len < 1) len = 1;

        Chunk ch;
        while (len > 0 && !make_chunk(unk, pos, len, ch, true)) len--;
        if (len == 0) return 0;

        ll response = ask(ch.nodes);
        ll residual = response;

        for (int v = 1; v <= n; v++) {
            if (known[v]) residual -= ch.c[v] * value[v];
        }

        int s = (int)ch.sel.size();
        vector<int> best;
        int matches = 0;

        for (int mask = 0; mask < (1 << s); mask++) {
            ll sum = 0;
            for (int i = 0; i < s; i++) {
                int sign = ((mask >> i) & 1) ? 1 : -1;
                sum += sign * ch.coeff[i];
            }
            if (sum == residual) {
                matches++;
                best.clear();
                for (int i = 0; i < s; i++) {
                    best.push_back(((mask >> i) & 1) ? 1 : -1);
                }
            }
        }

        if (matches != 1) return 0;

        for (int i = 0; i < s; i++) {
            known[ch.sel[i]] = 1;
            value[ch.sel[i]] = best[i];
        }

        pos += len;
    }

    cout << "!";
    for (int v = 1; v <= n; v++) cout << ' ' << value[v];
    cout << '\n' << flush;
    return 0;
}

#include <bits/stdc++.h>
using namespace std;

struct Cand {
    int u, v, s;
};

struct Group {
    vector<int> ids;
    vector<Cand> c;
};

struct Edge {
    int to, id, s;
};

struct DSU {
    vector<int> p;
    explicit DSU(int n) : p(n) {
        iota(p.begin(), p.end(), 0);
    }
    int find(int x) {
        return p[x] == x ? x : p[x] = find(p[x]);
    }
    void unite(int a, int b) {
        a = find(a);
        b = find(b);
        if (a != b) p[b] = a;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;
    int m = n - 1;

    auto ask = [&](int v, const string& bits) {
        cout << "? " << v + 1 << ' ' << bits << '\n' << flush;
        int r;
        if (!(cin >> r)) std::exit(0);
        if (r < 0) std::exit(0);
        return r;
    };

    if (n == 2) {
        int r = ask(0, "0");
        cout << "! ";
        if (r == 1) cout << "1 2\n";
        else cout << "2 1\n";
        cout << flush;
        return 0;
    }

    DSU dsu(n);
    vector<vector<Edge>> adj(n);
    vector<char> usedPair(n * n, 0);
    vector<char> done(m, 0);
    vector<Cand> answer(m);

    vector<Group> groups(1);
    groups[0].ids.resize(m);
    iota(groups[0].ids.begin(), groups[0].ids.end(), 0);
    groups[0].c.reserve(n * (n - 1) / 2);
    for (int u = 0; u < n; ++u) {
        for (int v = u + 1; v < n; ++v) {
            groups[0].c.push_back({u, v, 0});
        }
    }

    auto prune = [&]() {
        vector<Group> next;
        for (auto& g : groups) {
            bool allDone = true;
            for (int id : g.ids) {
                if (!done[id]) {
                    allDone = false;
                    break;
                }
            }
            if (allDone) continue;

            vector<Cand> keep;
            keep.reserve(g.c.size());
            for (const Cand& c : g.c) {
                if (usedPair[c.u * n + c.v]) continue;
                if (dsu.find(c.u) == dsu.find(c.v)) continue;
                keep.push_back(c);
            }
            g.c.swap(keep);
            if (!g.c.empty()) next.push_back(std::move(g));
        }
        groups.swap(next);
    };

    auto settle = [&]() {
        while (true) {
            prune();

            int rid = -1;
            Cand rc{};
            for (const auto& g : groups) {
                if (g.ids.size() == 1 && g.c.size() == 1) {
                    rid = g.ids[0];
                    rc = g.c[0];
                    break;
                }
            }
            if (rid < 0) break;

            done[rid] = 1;
            answer[rid] = rc;
            usedPair[rc.u * n + rc.v] = 1;
            dsu.unite(rc.u, rc.v);
            adj[rc.u].push_back({rc.v, rid, rc.s});
            adj[rc.v].push_back({rc.u, rid, -rc.s});
        }
    };

    auto step = [&](const vector<int>& x) {
        vector<int> val(n, INT_MIN);
        vector<char> active(n, 0);

        for (const auto& g : groups) {
            for (const auto& c : g.c) {
                active[c.u] = 1;
                active[c.v] = 1;
            }
        }

        string bits(m, '0');
        for (int i = 0; i < m; ++i) {
            if (x[i] > 0) bits[i] = '1';
        }

        vector<char> seen(n, 0);
        vector<int> st;
        for (int v = 0; v < n; ++v) {
            if (!active[v] || seen[v]) continue;

            int r = ask(v, bits);
            val[v] = 2 * r - m;
            seen[v] = 1;
            st.push_back(v);

            while (!st.empty()) {
                int cur = st.back();
                st.pop_back();
                for (const Edge& e : adj[cur]) {
                    if (seen[e.to]) continue;
                    seen[e.to] = 1;
                    val[e.to] = val[cur] - 2 * x[e.id] * e.s;
                    st.push_back(e.to);
                }
            }
        }

        vector<Group> next;
        for (const auto& g : groups) {
            Group h[2];
            for (int id : g.ids) {
                h[x[id] > 0].ids.push_back(id);
            }

            for (const Cand& c : g.c) {
                int d = val[c.u] - val[c.v];
                if (d != 2 && d != -2) continue;

                for (int k = 0; k < 2; ++k) {
                    if (h[k].ids.empty()) continue;
                    int xb = k ? 1 : -1;
                    Cand q = c;
                    if (c.s == 0) {
                        q.s = d / (2 * xb);
                    } else if (d != 2 * c.s * xb) {
                        continue;
                    }
                    h[k].c.push_back(q);
                }
            }

            for (int k = 0; k < 2; ++k) {
                if (!h[k].ids.empty()) next.push_back(std::move(h[k]));
            }
        }
        groups.swap(next);
        settle();
    };

    vector<int> perm(m);
    iota(perm.begin(), perm.end(), 0);
    mt19937_64 rng(0x9E3779B97F4A7C15ULL);
    shuffle(perm.begin(), perm.end(), rng);

    vector<string> code(m);
    if (m == 1) {
        code[0] = "0";
    } else {
        function<void(int, int, string)> build = [&](int l, int r, string pref) {
            if (r - l == 1) {
                code[perm[l]] = pref;
                return;
            }
            int mid = (l + r) / 2;
            build(l, mid, pref + "0");
            build(mid, r, pref + "1");
        };
        build(0, m, "");
    }

    int maxDepth = 0;
    for (const string& s : code) {
        maxDepth = max(maxDepth, (int)s.size());
    }

    vector<int> x(m);
    for (int t = 0; t < maxDepth && !groups.empty(); ++t) {
        for (int i = 0; i < m; ++i) {
            bool bit = t < (int)code[i].size() && code[i][t] == '1';
            x[i] = bit ? 1 : -1;
        }
        step(x);
    }

    const int RANDOM_ROUNDS = 60;
    for (int round = 0; round < RANDOM_ROUNDS && !groups.empty(); ++round) {
        for (int i = 0; i < m; ++i) {
            x[i] = (rng() & 1ULL) ? 1 : -1;
        }
        step(x);
    }

    for (int id : perm) {
        if (groups.empty()) break;
        fill(x.begin(), x.end(), -1);
        x[id] = 1;
        step(x);
    }

    cout << "!";
    for (int i = 0; i < m; ++i) {
        int s, f;
        if (answer[i].s > 0) {
            s = answer[i].v + 1;
            f = answer[i].u + 1;
        } else {
            s = answer[i].u + 1;
            f = answer[i].v + 1;
        }
        cout << ' ' << s << ' ' << f;
    }
    cout << '\n' << flush;
    return 0;
}

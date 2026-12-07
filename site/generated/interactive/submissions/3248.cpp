#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    mt19937_64 rng(
        (uint64_t)chrono::steady_clock::now().time_since_epoch().count()
    );

    set<pair<int, int>> edges;

    auto addEdge = [&](int u, int v) {
        if (u > v) swap(u, v);
        if (u != v) edges.insert({u, v});
    };

    auto ask = [&](const vector<int>& d) -> string {
        cout << '?';
        for (int x : d) cout << ' ' << x;
        cout << '\n' << flush;

        string s;
        if (!(cin >> s)) exit(0);
        if (s == "-1" || (int)s.size() != n) exit(0);
        return s;
    };

    vector<int> d(n, 0);

    // A tree can be reconstructed by querying all but two vertices.
    auto baseline = [&]() {
        edges.clear();
        for (int v = 0; v + 2 < n; ++v) {
            fill(d.begin(), d.end(), 0);
            d[v] = 1;
            string s = ask(d);
            for (int u = v + 1; u < n; ++u) {
                if (s[u] == '1') addEdge(v, u);
            }
        }
        if ((int)edges.size() == n - 2) addEdge(n - 2, n - 1);
    };

    if (n <= 100) {
        baseline();
    } else {
        vector<char> active(n, 1);
        int remaining = n;

        auto makeCodes = [&](const vector<int>& verts, int k,
                             vector<uint64_t>& code) -> uint64_t {
            uint64_t mask = (1ULL << k) - 1;
            unordered_set<uint64_t> used;
            used.reserve(verts.size() * 2 + 10);

            for (int v : verts) {
                while (true) {
                    uint64_t x = rng() & mask;
                    if (used.insert(x).second) {
                        code[v] = x;
                        break;
                    }
                }
            }
            return mask;
        };

        // One peeling round. Returns the number of leaves at the round start.
        auto runRound = [&](int k) -> int {
            vector<int> verts;
            for (int v = 0; v < n; ++v)
                if (active[v]) verts.push_back(v);

            vector<uint64_t> code(n, 0);
            uint64_t mask = makeCodes(verts, k, code);

            vector<uint64_t> A(n, 0), B(n, 0);

            for (int b = 0; b < k; ++b) {
                fill(d.begin(), d.end(), 0);
                for (int v : verts)
                    if ((code[v] >> b) & 1ULL) d[v] = 1;

                string s = ask(d);
                for (int v : verts)
                    if (s[v] == '1') A[v] |= (1ULL << b);

                fill(d.begin(), d.end(), 0);
                for (int v : verts)
                    if (((code[v] >> b) & 1ULL) == 0) d[v] = 1;

                s = ask(d);
                for (int v : verts)
                    if (s[v] == '1') B[v] |= (1ULL << b);
            }

            vector<uint64_t> seen0(n, 0), seen1(n, 0);
            vector<uint64_t> req0(n, 0), req1(n, 0);
            vector<int> cnt(n, 0);
            vector<char> inQueue(n, 0);

            auto recomputeReq = [&](int v) {
                req0[v] = (~A[v]) & (~seen1[v]) & mask;
                req1[v] = (~B[v]) & (~seen0[v]) & mask;
            };

            auto matches = [&](int v, int w) {
                return ((code[w] & req0[v]) == 0) &&
                       ((code[w] & req1[v]) == req1[v]);
            };

            for (int v : verts) recomputeReq(v);

            for (int v : verts) {
                for (int w : verts) {
                    if (w != v && matches(v, w)) ++cnt[v];
                }
            }

            queue<int> q;
            int leaves = 0;
            for (int v : verts) {
                if (cnt[v] == 1) {
                    ++leaves;
                    inQueue[v] = 1;
                    q.push(v);
                }
            }

            int rem = remaining;

            while (!q.empty() && rem > 2) {
                int v = q.front();
                q.pop();
                inQueue[v] = 0;

                if (!active[v] || cnt[v] != 1) continue;

                int u = -1;
                for (int w : verts) {
                    if (active[w] && w != v && matches(v, w)) {
                        u = w;
                        break;
                    }
                }
                if (u == -1) continue;

                addEdge(v, u);
                active[v] = 0;
                --rem;

                if (rem <= 2) break;

                for (int x : verts) {
                    if (active[x] && matches(x, v)) --cnt[x];
                }

                seen0[u] |= (~code[v]) & mask;
                seen1[u] |= code[v] & mask;
                recomputeReq(u);

                cnt[u] = 0;
                for (int w : verts) {
                    if (active[w] && w != u && matches(u, w)) ++cnt[u];
                }

                for (int x : verts) {
                    if (active[x] && cnt[x] == 1 && !inQueue[x]) {
                        inQueue[x] = 1;
                        q.push(x);
                    }
                }
            }

            if (rem == 2) {
                int a = -1, b = -1;
                for (int v : verts) {
                    if (active[v]) {
                        if (a == -1) a = v;
                        else b = v;
                    }
                }
                if (a != -1 && b != -1) addEdge(a, b);
                rem = 0;
            } else if (rem == 1) {
                rem = 0;
            }

            if (rem == 0) {
                for (int v : verts) active[v] = 0;
            }

            remaining = rem;
            return leaves;
        };

        // Used only when the remaining tree is known to be a path.
        auto tryPathSolver = [&]() -> bool {
            vector<int> verts;
            for (int v = 0; v < n; ++v)
                if (active[v]) verts.push_back(v);

            int m = (int)verts.size();
            if (m <= 2) return false;

            int L = 0;
            while ((1 << L) < m) ++L;
            int k = 4 * L + 6;

            vector<uint64_t> code(n, 0);
            makeCodes(verts, k, code);

            vector<uint64_t> observation(n, 0);
            for (int b = 0; b < k; ++b) {
                fill(d.begin(), d.end(), 0);
                for (int v : verts)
                    if ((code[v] >> b) & 1ULL) d[v] = 1;

                string s = ask(d);
                for (int v : verts)
                    if (s[v] == '1') observation[v] |= (1ULL << b);
            }

            struct Candidate {
                int a1, b1, a2, b2, cnt;
            };

            unordered_map<uint64_t, Candidate> mp;
            mp.reserve((size_t)m * m + 10);

            auto addCandidate = [&](uint64_t value, int a, int b) {
                auto it = mp.find(value);
                if (it == mp.end()) {
                    mp.emplace(value, Candidate{a, b, -1, -1, 1});
                    return;
                }

                Candidate& c = it->second;
                if (c.cnt == 1) {
                    if (c.a1 == a && c.b1 == b) return;
                    c.a2 = a;
                    c.b2 = b;
                    c.cnt = 2;
                } else if (c.cnt == 2) {
                    if ((c.a1 == a && c.b1 == b) ||
                        (c.a2 == a && c.b2 == b)) return;
                    c.cnt = 3;
                }
            };

            for (int v : verts) addCandidate(code[v], v, -1);
            for (int i = 0; i < m; ++i) {
                for (int j = i + 1; j < m; ++j) {
                    int u = verts[i], v = verts[j];
                    addCandidate(code[u] | code[v], u, v);
                }
            }

            vector<vector<int>> neigh(n);

            for (int v : verts) {
                auto it = mp.find(observation[v]);
                if (it == mp.end() || it->second.cnt != 1) return false;

                const Candidate& c = it->second;
                int a = c.a1, b = c.b1;
                if (a == v || b == v) return false;

                neigh[v].push_back(a);
                if (b != -1) neigh[v].push_back(b);
            }

            int edgeCount = 0;
            for (int v : verts) {
                if (neigh[v].empty() || neigh[v].size() > 2) return false;
                for (int u : neigh[v]) {
                    if (u < 0 || u >= n || !active[u] || u == v)
                        return false;
                    if (find(neigh[u].begin(), neigh[u].end(), v) ==
                        neigh[u].end()) return false;
                    if (v < u) ++edgeCount;
                }
            }

            if (edgeCount != m - 1) return false;

            vector<char> vis(n, 0);
            vector<int> st;
            st.push_back(verts[0]);
            vis[verts[0]] = 1;

            for (size_t i = 0; i < st.size(); ++i) {
                int v = st[i];
                for (int u : neigh[v]) {
                    if (!vis[u]) {
                        vis[u] = 1;
                        st.push_back(u);
                    }
                }
            }
            if ((int)st.size() != m) return false;

            for (int v : verts) {
                for (int u : neigh[v]) {
                    if (v < u) addEdge(v, u);
                }
                active[v] = 0;
            }

            remaining = 0;
            return true;
        };

        bool knownPath = false;
        bool boostNext = false;

        while (remaining > 2) {
            if (knownPath) {
                if (tryPathSolver()) break;
                knownPath = false;
                boostNext = true;
            }

            int L = 0;
            while ((1 << L) < remaining) ++L;

            bool useBoost = boostNext;
            int k = useBoost ? (4 * L + 2) : (2 * L + 2);

            if (2 * k >= remaining - 2) break;

            int oldRemaining = remaining;
            int leaves = runRound(k);

            bool lowReduction =
                (oldRemaining - remaining) * 5 < oldRemaining;

            knownPath = (leaves == 2);

            if (useBoost) {
                boostNext = false;
                if (lowReduction && remaining > 2) break;
            } else {
                boostNext = lowReduction;
            }
        }

        if (remaining == 2) {
            int a = -1, b = -1;
            for (int v = 0; v < n; ++v) {
                if (active[v]) {
                    if (a == -1) a = v;
                    else b = v;
                }
            }
            if (a != -1 && b != -1) addEdge(a, b);
            for (int v = 0; v < n; ++v) active[v] = 0;
            remaining = 0;
        } else if (remaining == 1) {
            for (int v = 0; v < n; ++v) active[v] = 0;
            remaining = 0;
        } else if (remaining > 2) {
            vector<int> verts;
            for (int v = 0; v < n; ++v)
                if (active[v]) verts.push_back(v);

            int skip1 = verts[0];
            int skip2 = verts[1];

            for (int i = 2; i < (int)verts.size(); ++i) {
                int v = verts[i];
                fill(d.begin(), d.end(), 0);
                d[v] = 1;
                string s = ask(d);

                for (int u : verts) {
                    if (u != v && s[u] == '1') addEdge(v, u);
                }
            }

            int knownEdges = 0;
            for (auto [u, v] : edges) {
                if (active[u] && active[v]) ++knownEdges;
            }

            if (knownEdges == (int)verts.size() - 2)
                addEdge(skip1, skip2);

            for (int v : verts) active[v] = 0;
            remaining = 0;
        }

        if ((int)edges.size() != n - 1) baseline();
    }

    cout << "!\n";
    for (auto [u, v] : edges) {
        cout << u + 1 << ' ' << v + 1 << '\n';
    }
    cout << flush;

    return 0;
}

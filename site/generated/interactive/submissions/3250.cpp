#include <bits/stdc++.h>
using namespace std;

struct RNG {
    uint64_t state;
    RNG(uint64_t seed = 0) : state(seed) {}
    uint64_t next() {
        uint64_t z = (state += 0x9e3779b97f4a7c15ULL);
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        return z ^ (z >> 31);
    }
};

int n, m;
RNG rng;

[[noreturn]] void finishProgram() {
    exit(0);
}

int ask(int root, const string& bits) {
    cout << "? " << root + 1 << ' ' << bits << '\n' << flush;
    int x;
    if (!(cin >> x)) finishProgram();
    if (x < 0 || x > m) finishProgram();
    return x;
}

struct SmallConfig {
    array<unsigned char, 5> s{}, f{};
};

void outputSmall(const SmallConfig& c) {
    cout << '!';
    for (int i = 0; i < m; ++i) {
        cout << ' ' << static_cast<int>(c.s[i]) + 1
             << ' ' << static_cast<int>(c.f[i]) + 1;
    }
    cout << '\n' << flush;
    finishProgram();
}

void solveSmall() {
    vector<SmallConfig> configs;

    int pruferCount = 1;
    for (int i = 0; i < n - 2; ++i) pruferCount *= n;

    for (int tc = 0; tc < pruferCount; ++tc) {
        vector<int> seq(n - 2);
        int x = tc;
        for (int i = 0; i < n - 2; ++i) {
            seq[i] = x % n;
            x /= n;
        }

        vector<int> deg(n, 1);
        for (int v : seq) ++deg[v];
        priority_queue<int, vector<int>, greater<int>> pq;
        for (int i = 0; i < n; ++i)
            if (deg[i] == 1) pq.push(i);

        vector<pair<int, int>> treeEdges;
        for (int v : seq) {
            int leaf = pq.top();
            pq.pop();
            treeEdges.push_back({leaf, v});
            --deg[leaf];
            --deg[v];
            if (deg[v] == 1) pq.push(v);
        }
        int a = pq.top(); pq.pop();
        int b = pq.top(); pq.pop();
        treeEdges.push_back({a, b});

        vector<int> perm(m);
        iota(perm.begin(), perm.end(), 0);
        do {
            for (int mask = 0; mask < (1 << m); ++mask) {
                SmallConfig c;
                for (int pos = 0; pos < m; ++pos) {
                    auto [u, v] = treeEdges[perm[pos]];
                    if ((mask >> pos) & 1) {
                        c.s[pos] = static_cast<unsigned char>(u);
                        c.f[pos] = static_cast<unsigned char>(v);
                    } else {
                        c.s[pos] = static_cast<unsigned char>(v);
                        c.f[pos] = static_cast<unsigned char>(u);
                    }
                }
                configs.push_back(c);
            }
        } while (next_permutation(perm.begin(), perm.end()));
    }

    int C = static_cast<int>(configs.size());
    vector<unsigned char> dist(static_cast<size_t>(C) * n * n, 255);

    for (int ci = 0; ci < C; ++ci) {
        vector<vector<int>> adj(n);
        for (int i = 0; i < m; ++i) {
            int u = configs[ci].s[i];
            int v = configs[ci].f[i];
            adj[u].push_back(v);
            adj[v].push_back(u);
        }
        for (int root = 0; root < n; ++root) {
            auto at = [&](int r, int v) -> unsigned char& {
                return dist[(static_cast<size_t>(ci) * n + r) * n + v];
            };
            queue<int> q;
            q.push(root);
            at(root, root) = 0;
            while (!q.empty()) {
                int v = q.front(); q.pop();
                for (int to : adj[v]) {
                    if (at(root, to) == 255) {
                        at(root, to) = static_cast<unsigned char>(at(root, v) + 1);
                        q.push(to);
                    }
                }
            }
        }
    }

    int B = 1 << m;
    int Q = n * B;
    vector<unsigned char> table(static_cast<size_t>(Q) * C);

    for (int q = 0; q < Q; ++q) {
        int root = q / B;
        int bits = q % B;
        for (int ci = 0; ci < C; ++ci) {
            int answer = 0;
            for (int i = 0; i < m; ++i) {
                int from, to;
                if ((bits >> i) & 1) {
                    from = configs[ci].s[i];
                    to = configs[ci].f[i];
                } else {
                    from = configs[ci].f[i];
                    to = configs[ci].s[i];
                }
                int df = dist[(static_cast<size_t>(ci) * n + root) * n + from];
                int dt = dist[(static_cast<size_t>(ci) * n + root) * n + to];
                if (df > dt) ++answer;
            }
            table[static_cast<size_t>(q) * C + ci] =
                static_cast<unsigned char>(answer);
        }
    }

    if (n == 3) {
        unordered_map<int, int> memo, choiceMap;
        function<int(int)> solve = [&](int mask) -> int {
            if (mask == 0 || (mask & (mask - 1)) == 0) return 0;
            auto it = memo.find(mask);
            if (it != memo.end()) return it->second;

            int best = 100, bestQ = -1;
            for (int q = 0; q < Q; ++q) {
                int p[3] = {0, 0, 0};
                for (int z = mask; z; z &= z - 1) {
                    int ci = __builtin_ctz(static_cast<unsigned>(z));
                    int ans = table[static_cast<size_t>(q) * C + ci];
                    p[ans] |= (1 << ci);
                }
                if (p[0] == mask || p[1] == mask || p[2] == mask) continue;
                int cost = 1 + max({solve(p[0]), solve(p[1]), solve(p[2])});
                if (cost < best) {
                    best = cost;
                    bestQ = q;
                }
            }
            memo[mask] = best;
            choiceMap[mask] = bestQ;
            return best;
        };

        int mask = (1 << C) - 1;
        solve(mask);
        while ((mask & (mask - 1)) != 0) {
            int q = choiceMap[mask];
            int root = q / B;
            int bits = q % B;
            string b(m, '0');
            for (int i = 0; i < m; ++i)
                if ((bits >> i) & 1) b[i] = '1';
            int ans = ask(root, b);

            int nextMask = 0;
            for (int z = mask; z; z &= z - 1) {
                int ci = __builtin_ctz(static_cast<unsigned>(z));
                if (table[static_cast<size_t>(q) * C + ci] == ans)
                    nextMask |= (1 << ci);
            }
            mask = nextMask;
        }
        outputSmall(configs[__builtin_ctz(static_cast<unsigned>(mask))]);
    }

    vector<int> candidates(C);
    iota(candidates.begin(), candidates.end(), 0);

    while (candidates.size() > 1) {
        int bestQ = -1;
        int bestMax = INT_MAX;
        long long bestSum = LLONG_MAX;

        for (int q = 0; q < Q; ++q) {
            array<int, 6> cnt{};
            for (int ci : candidates)
                ++cnt[table[static_cast<size_t>(q) * C + ci]];

            int mx = 0;
            long long sum = 0;
            for (int a = 0; a <= m; ++a) {
                mx = max(mx, cnt[a]);
                sum += 1LL * cnt[a] * cnt[a];
            }
            if (mx == static_cast<int>(candidates.size())) continue;
            if (mx < bestMax || (mx == bestMax && sum < bestSum)) {
                bestMax = mx;
                bestSum = sum;
                bestQ = q;
            }
        }

        if (bestQ == -1) bestQ = 0;
        int root = bestQ / B;
        int bits = bestQ % B;
        string b(m, '0');
        for (int i = 0; i < m; ++i)
            if ((bits >> i) & 1) b[i] = '1';
        int ans = ask(root, b);

        vector<int> nextCandidates;
        for (int ci : candidates)
            if (table[static_cast<size_t>(bestQ) * C + ci] == ans)
                nextCandidates.push_back(ci);
        candidates.swap(nextCandidates);
    }

    outputSmall(configs[candidates[0]]);
}

struct EdgeCand {
    int u, v, id, dir;
};

struct VecHash {
    size_t operator()(const vector<int>& a) const noexcept {
        uint64_t h = 0xcbf29ce484222325ULL;
        for (int x : a) {
            h ^= static_cast<uint64_t>(x + 2);
            h *= 0x100000001b3ULL;
        }
        return static_cast<size_t>(h);
    }
};

vector<vector<int>> answersF;
vector<vector<int>> codes;

void queryPattern(const string& b) {
    int q = static_cast<int>(answersF.size());
    answersF.emplace_back(n);
    for (int v = 0; v < n; ++v)
        answersF[q][v] = ask(v, b);
}

void addRandomPattern() {
    string b(m, '0');
    for (int i = 0; i < m; ++i)
        if (rng.next() & 1ULL) b[i] = '1';
    for (int i = 0; i < m; ++i)
        codes[i].push_back(b[i] == '1' ? 1 : -1);
    queryPattern(b);
}

void addOneHotPattern(int j) {
    string b(m, '0');
    b[j] = '1';
    for (int i = 0; i < m; ++i)
        codes[i].push_back(i == j ? 1 : -1);
    queryPattern(b);
}

struct Collected {
    vector<EdgeCand> edges;
    bool overflow = false;
};

Collected collectCandidates() {
    int k = static_cast<int>(answersF.size());
    unordered_map<vector<int>, pair<int, int>, VecHash> mp;
    mp.reserve(static_cast<size_t>(4 * m + 10));

    for (int i = 0; i < m; ++i) {
        mp.emplace(codes[i], make_pair(i, 1));
        vector<int> neg = codes[i];
        for (int& x : neg) x = -x;
        mp.emplace(neg, make_pair(i, -1));
    }

    Collected result;
    vector<int> diff(k);
    for (int u = 0; u < n; ++u) {
        for (int v = u + 1; v < n; ++v) {
            for (int q = 0; q < k; ++q)
                diff[q] = answersF[q][v] - answersF[q][u];
            auto it = mp.find(diff);
            if (it != mp.end()) {
                result.edges.push_back({u, v, it->second.first, it->second.second});
                if (result.edges.size() > static_cast<size_t>(m)) {
                    result.overflow = true;
                    return result;
                }
            }
        }
    }
    return result;
}

bool validTree(const vector<EdgeCand>& edges) {
    if (edges.size() != static_cast<size_t>(m)) return false;
    vector<int> p(n);
    iota(p.begin(), p.end(), 0);
    vector<char> used(m, 0);
    int components = n;

    auto find = [&](int x) {
        while (p[x] != x) {
            p[x] = p[p[x]];
            x = p[x];
        }
        return x;
    };

    for (const auto& e : edges) {
        if (used[e.id]++) return false;
        int a = find(e.u), b = find(e.v);
        if (a == b) return false;
        p[a] = b;
        --components;
    }
    return components == 1;
}

void outputEdges(const vector<EdgeCand>& edges) {
    vector<int> s(m), f(m);
    for (const auto& e : edges) {
        if (e.dir == 1) {
            s[e.id] = e.u + 1;
            f[e.id] = e.v + 1;
        } else {
            s[e.id] = e.v + 1;
            f[e.id] = e.u + 1;
        }
    }
    cout << '!';
    for (int i = 0; i < m; ++i)
        cout << ' ' << s[i] << ' ' << f[i];
    cout << '\n' << flush;
    finishProgram();
}

bool verifyTree(const vector<EdgeCand>& edges) {
    vector<EdgeCand> byId(m);
    vector<vector<pair<int, int>>> adj(n);
    for (const auto& e : edges) {
        byId[e.id] = e;
        adj[e.u].push_back({e.v, e.id});
        adj[e.v].push_back({e.u, e.id});
    }

    for (int root = 0; root < n; ++root) {
        vector<int> par(n, -1), parentEdge(n, -1), st;
        par[root] = root;
        st.push_back(root);
        for (size_t h = 0; h < st.size(); ++h) {
            int v = st[h];
            for (auto [to, id] : adj[v]) {
                if (par[to] == -1) {
                    par[to] = v;
                    parentEdge[to] = id;
                    st.push_back(to);
                }
            }
        }

        string b(m, '0');
        for (int v = 0; v < n; ++v) {
            if (v == root) continue;
            int p = par[v];
            int id = parentEdge[v];
            int s = (byId[id].dir == 1 ? byId[id].u : byId[id].v);
            b[id] = (s == p ? '1' : '0');
        }
        if (ask(root, b) != 0) return false;
    }
    return true;
}

struct RollbackDSU {
    vector<int> p, sz;
    vector<tuple<int, int, int>> history;

    explicit RollbackDSU(int n) : p(n), sz(n, 1) {
        iota(p.begin(), p.end(), 0);
    }
    int find(int x) const {
        while (p[x] != x) x = p[x];
        return x;
    }
    bool unite(int a, int b) {
        a = find(a);
        b = find(b);
        if (a == b) return false;
        if (sz[a] < sz[b]) swap(a, b);
        history.push_back({b, a, sz[a]});
        p[b] = a;
        sz[a] += sz[b];
        return true;
    }
    int snapshot() const {
        return static_cast<int>(history.size());
    }
    void rollback(int snap) {
        while (static_cast<int>(history.size()) > snap) {
            auto [b, a, oldSize] = history.back();
            history.pop_back();
            p[b] = b;
            sz[a] = oldSize;
        }
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;
    m = n - 1;

    uint64_t seed = static_cast<uint64_t>(
        chrono::steady_clock::now().time_since_epoch().count());
    seed ^= 0xd1b54a32d192ed03ULL ^ static_cast<uint64_t>(n);
    rng.state = seed;

    if (n <= 5) {
        solveSmall();
        return 0;
    }

    int k0 = 1;
    while ((1ULL << (k0 - 1)) < static_cast<unsigned>(m)) ++k0;
    int canonicalCount = 1 << (k0 - 1);

    vector<int> values(canonicalCount);
    iota(values.begin(), values.end(), 0);
    for (int i = canonicalCount - 1; i > 0; --i) {
        int j = static_cast<int>(rng.next() % static_cast<uint64_t>(i + 1));
        swap(values[i], values[j]);
    }

    codes.assign(m, vector<int>(k0));
    for (int i = 0; i < m; ++i) {
        int value = values[i];
        bool flip = (rng.next() & 1ULL);
        for (int q = 0; q < k0; ++q) {
            int bit = (q == 0 ? 0 : ((value >> (q - 1)) & 1));
            bit ^= static_cast<int>(flip);
            codes[i][q] = bit ? 1 : -1;
        }
    }

    for (int q = 0; q < k0; ++q) {
        string b(m, '0');
        for (int i = 0; i < m; ++i)
            if (codes[i][q] == 1) b[i] = '1';
        queryPattern(b);
    }

    int extraRandom = 0;
    int nextOneHot = 0;
    const int RANDOM_LIMIT = 20;
    const int SOLUTION_LIMIT = 8;
    const int NODE_LIMIT = 100000;

    while (true) {
        Collected col = collectCandidates();

        if (!col.overflow && col.edges.size() == static_cast<size_t>(m)) {
            if (validTree(col.edges)) outputEdges(col.edges);
        }

        if (!col.overflow && col.edges.size() > static_cast<size_t>(m)) {
            vector<vector<EdgeCand>> groups(m);
            for (const auto& e : col.edges) groups[e.id].push_back(e);

            bool ok = true;
            vector<EdgeCand> fixedEdges;
            RollbackDSU dsu(n);

            for (int i = 0; i < m; ++i) {
                if (groups[i].empty()) ok = false;
                if (groups[i].size() == 1) {
                    fixedEdges.push_back(groups[i][0]);
                    if (!dsu.unite(groups[i][0].u, groups[i][0].v)) ok = false;
                }
            }

            if (ok) {
                vector<int> ambiguous;
                vector<int> viable(m, 0);

                for (int i = 0; i < m; ++i) {
                    if (groups[i].size() <= 1) continue;
                    ambiguous.push_back(i);
                    for (const auto& e : groups[i])
                        if (dsu.find(e.u) != dsu.find(e.v)) ++viable[i];
                    if (viable[i] == 0) ok = false;
                }

                if (ok) {
                    sort(ambiguous.begin(), ambiguous.end(), [&](int a, int b) {
                        if (viable[a] != viable[b]) return viable[a] < viable[b];
                        return groups[a].size() < groups[b].size();
                    });

                    int A = static_cast<int>(ambiguous.size());
                    vector<EdgeCand> chosen(A);
                    vector<vector<EdgeCand>> solutions;
                    int nodes = 0;
                    bool aborted = false;
                    bool hitLimit = false;

                    function<void(int)> dfs = [&](int pos) {
                        if (aborted || hitLimit) return;
                        if (++nodes > NODE_LIMIT) {
                            aborted = true;
                            return;
                        }
                        if (pos == A) {
                            solutions.push_back(chosen);
                            if (solutions.size() >= static_cast<size_t>(SOLUTION_LIMIT))
                                hitLimit = true;
                            return;
                        }

                        int id = ambiguous[pos];
                        for (const auto& e : groups[id]) {
                            if (dsu.find(e.u) == dsu.find(e.v)) continue;
                            int snap = dsu.snapshot();
                            dsu.unite(e.u, e.v);
                            chosen[pos] = e;
                            dfs(pos + 1);
                            dsu.rollback(snap);
                            if (aborted || hitLimit) return;
                        }
                    };

                    dfs(0);
                    bool completed = !aborted && !hitLimit;

                    if (completed && solutions.size() == 1) {
                        vector<EdgeCand> edges = fixedEdges;
                        edges.insert(edges.end(), solutions[0].begin(), solutions[0].end());
                        outputEdges(edges);
                    }

                    for (const auto& sol : solutions) {
                        vector<EdgeCand> edges = fixedEdges;
                        edges.insert(edges.end(), sol.begin(), sol.end());
                        if (verifyTree(edges)) outputEdges(edges);
                    }
                }
            }
        }

        if (extraRandom < RANDOM_LIMIT) {
            addRandomPattern();
            ++extraRandom;
        } else if (nextOneHot < m) {
            addOneHotPattern(nextOneHot++);
        } else {
            addRandomPattern();
        }
    }
}

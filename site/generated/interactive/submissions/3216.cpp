#include <bits/stdc++.h>
using namespace std;

struct DSU {
    vector<int> parent, sz, xr;

    DSU() {}
    explicit DSU(int n) : parent(n), sz(n, 1), xr(n, 0) {
        iota(parent.begin(), parent.end(), 0);
    }

    int find(int v) {
        if (parent[v] != v) {
            int p = parent[v];
            parent[v] = find(p);
            xr[v] ^= xr[p];
        }
        return parent[v];
    }

    void unite(int a, int b, int different) {
        int ra = find(a);
        int rb = find(b);
        if (ra == rb) return;

        int pa = xr[a];
        int pb = xr[b];
        int relation = pa ^ pb ^ different;

        if (sz[ra] < sz[rb]) swap(ra, rb);
        parent[rb] = ra;
        xr[rb] = relation;
        sz[ra] += sz[rb];
    }
};

struct Component {
    int root;
    int a, b;
    array<int, 2> rep;
};

struct Analysis {
    vector<Component> comps;
    vector<int> mask;
    int total = 0;
    int refCoin = -1;
};

int N, M;
DSU dsu;
mt19937 rng((uint32_t)chrono::steady_clock::now().time_since_epoch().count());

int anyCoin(const Component& c) {
    return c.rep[0] != -1 ? c.rep[0] : c.rep[1];
}

Analysis analyze() {
    vector<array<int, 2>> cnt(N, array<int, 2>{0, 0});
    vector<array<int, 2>> rep(N, array<int, 2>{-1, -1});

    for (int i = 0; i < N; ++i) {
        int r = dsu.find(i);
        int p = dsu.xr[i];
        ++cnt[r][p];
        if (rep[r][p] == -1) rep[r][p] = i;
    }

    Analysis res;
    for (int i = 0; i < N; ++i) {
        if (dsu.parent[i] == i) {
            res.comps.push_back({i, cnt[i][0], cnt[i][1], rep[i]});
        }
    }

    int c = (int)res.comps.size();
    vector<vector<unsigned char>> f(
        c + 1, vector<unsigned char>(M + 1, 0)
    );
    vector<vector<unsigned char>> b(
        c + 1, vector<unsigned char>(M + 1, 0)
    );

    f[0][0] = 1;
    for (int i = 0; i < c; ++i) {
        for (int o = 0; o < 2; ++o) {
            int w = (o == 0 ? res.comps[i].a : res.comps[i].b);
            if (w > M) continue;
            for (int s = 0; s + w <= M; ++s) {
                if (!f[i][s]) continue;
                int nv = int(f[i + 1][s + w]) + int(f[i][s]);
                if (nv > 2) nv = 2;
                f[i + 1][s + w] = (unsigned char)nv;
            }
        }
    }

    b[c][0] = 1;
    for (int i = c - 1; i >= 0; --i) {
        for (int o = 0; o < 2; ++o) {
            int w = (o == 0 ? res.comps[i].a : res.comps[i].b);
            if (w > M) continue;
            for (int s = w; s <= M; ++s) {
                if (b[i + 1][s - w]) b[i][s] = 1;
            }
        }
    }

    res.total = f[c][M];
    res.mask.assign(c, 0);

    for (int i = 0; i < c; ++i) {
        for (int o = 0; o < 2; ++o) {
            int w = (o == 0 ? res.comps[i].a : res.comps[i].b);
            if (w > M) continue;
            for (int s = 0; s + w <= M; ++s) {
                if (f[i][s] && b[i + 1][M - w - s]) {
                    res.mask[i] |= (1 << o);
                    break;
                }
            }
        }
    }

    int fakeRef = -1;
    for (int i = 0; i < c; ++i) {
        if (res.mask[i] == 1 || res.mask[i] == 2) {
            int fakeParity = (res.mask[i] == 1 ? 0 : 1);
            int p = res.comps[i].rep[0] != -1 ? 0 : 1;
            int coin = res.comps[i].rep[p];
            int type = (p == fakeParity ? 1 : 0);

            if (type == 0) {
                res.refCoin = coin;
                break;
            }
            if (fakeRef == -1) fakeRef = coin;
        }
    }
    if (res.refCoin == -1) res.refCoin = fakeRef;

    return res;
}

pair<int, int> chooseSameWeightActive(const Analysis& an) {
    vector<vector<int>> groups(N + 1);

    for (int i = 0; i < (int)an.comps.size(); ++i) {
        const auto& c = an.comps[i];
        if (an.mask[i] == 3 && (c.a == 0 || c.b == 0)) {
            groups[c.a + c.b].push_back(i);
        }
    }

    for (int w = 1; w <= N; ++w) {
        if (groups[w].size() >= 2) {
            shuffle(groups[w].begin(), groups[w].end(), rng);
            int i = groups[w][0];
            int j = groups[w][1];
            return {anyCoin(an.comps[i]), anyCoin(an.comps[j])};
        }
    }
    return {-1, -1};
}

pair<int, int> chooseTwo(const Analysis& an, vector<int>& v) {
    shuffle(v.begin(), v.end(), rng);
    return {anyCoin(an.comps[v[0]]), anyCoin(an.comps[v[1]])};
}

void ask(int x, int y) {
    cout << "? " << x + 1 << ' ' << y + 1 << '\n' << flush;
    int d;
    if (!(cin >> d)) exit(0);
    if (d == -1) exit(0);
    dsu.unite(x, y, d);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> N >> M)) return 0;
    dsu = DSU(N);

    while (true) {
        Analysis an = analyze();

        if (an.total == 1) {
            vector<int> fakeParity(N, -1);
            for (int i = 0; i < (int)an.comps.size(); ++i) {
                if (an.mask[i] == 1) {
                    fakeParity[an.comps[i].root] = 0;
                } else if (an.mask[i] == 2) {
                    fakeParity[an.comps[i].root] = 1;
                }
            }

            vector<int> answer;
            for (int i = 0; i < N; ++i) {
                int r = dsu.find(i);
                int p = dsu.xr[i];
                if (fakeParity[r] == p) answer.push_back(i + 1);
            }

            cout << '!';
            for (int x : answer) cout << ' ' << x;
            cout << '\n' << flush;
            return 0;
        }

        if (an.total == 0) return 0;

        pair<int, int> query = {-1, -1};

        if (an.refCoin != -1) {
            for (int i = 0; i < (int)an.comps.size(); ++i) {
                const auto& c = an.comps[i];
                if (an.mask[i] == 3 && c.a > 0 && c.a == c.b) {
                    query = {an.refCoin, anyCoin(c)};
                    break;
                }
            }

            if (query.first == -1) {
                query = chooseSameWeightActive(an);
            }

            if (query.first == -1) {
                for (int i = 0; i < (int)an.comps.size(); ++i) {
                    if (an.mask[i] == 3) {
                        query = {an.refCoin, anyCoin(an.comps[i])};
                        break;
                    }
                }
            }
        } else {
            query = chooseSameWeightActive(an);

            if (query.first == -1) {
                vector<int> relevant, balanced;

                for (int i = 0; i < (int)an.comps.size(); ++i) {
                    if (an.mask[i] != 3) continue;
                    const auto& c = an.comps[i];
                    if (c.a != c.b) {
                        relevant.push_back(i);
                    } else if (c.a > 0) {
                        balanced.push_back(i);
                    }
                }

                if (relevant.size() >= 2) {
                    query = chooseTwo(an, relevant);
                } else if (relevant.size() == 1 && !balanced.empty()) {
                    shuffle(balanced.begin(), balanced.end(), rng);
                    query = {
                        anyCoin(an.comps[relevant[0]]),
                        anyCoin(an.comps[balanced[0]])
                    };
                } else if (balanced.size() >= 2) {
                    query = chooseTwo(an, balanced);
                } else {
                    vector<int> all;
                    for (int i = 0; i < (int)an.comps.size(); ++i) {
                        if (an.mask[i] == 3) all.push_back(i);
                    }
                    if (all.size() >= 2) query = chooseTwo(an, all);
                }
            }
        }

        if (query.first == -1) return 0;
        ask(query.first, query.second);
    }
}

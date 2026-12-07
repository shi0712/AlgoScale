#include <bits/stdc++.h>
using namespace std;

using ll = long long;

struct Triple {
    int a, b, c;
};

struct Edge {
    int to;
    ll w;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    vector<Triple> triples;
    for (int i = 0; i < 5; ++i)
        for (int j = i + 1; j < 5; ++j)
            for (int k = j + 1; k < 5; ++k)
                triples.push_back({i, j, k});

    vector<array<int, 5>> permutations;
    array<int, 5> p = {0, 1, 2, 3, 4};
    do {
        permutations.push_back(p);
    } while (next_permutation(p.begin(), p.end()));

    static ll answer[5][5][5];
    memset(answer, -1, sizeof(answer));

    auto askBase = [&](int id) {
        const auto &t = triples[id];
        cout << "? " << t.a + 1 << ' ' << t.b + 1 << ' ' << t.c + 1 << '\n';
        cout.flush();
        ll x;
        if (!(cin >> x) || x < 0) exit(0);
        answer[t.a][t.b][t.c] = x;
    };

    auto ask = [&](int a, int b, int c) -> ll {
        cout << "? " << a << ' ' << b << ' ' << c << '\n';
        cout.flush();
        ll x;
        if (!(cin >> x) || x < 0) exit(0);
        return x;
    };

    auto fullRankMask = [&](int mask) -> bool {
        for (const auto &perm : permutations) {
            int pos[5];
            for (int i = 0; i < 5; ++i) pos[perm[i]] = i;

            vector<int> adj[5];
            for (int id = 0; id < 10; ++id) {
                if (!(mask & (1 << id))) continue;
                const auto &t = triples[id];
                int x = pos[t.a], y = pos[t.b], z = pos[t.c];
                int u = min({x, y, z});
                int v = max({x, y, z});
                adj[u].push_back(v);
                adj[v].push_back(u);
            }

            int color[5];
            fill(color, color + 5, -1);
            queue<int> q;
            color[0] = 0;
            q.push(0);
            int used = 1;
            bool odd = false;

            while (!q.empty()) {
                int u = q.front();
                q.pop();
                for (int v : adj[u]) {
                    if (color[v] == -1) {
                        color[v] = color[u] ^ 1;
                        ++used;
                        q.push(v);
                    } else if (color[v] == color[u]) {
                        odd = true;
                    }
                }
            }

            if (used != 5 || !odd) return false;
        }
        return true;
    };

    auto signatureDiversity = [&](int mask) -> int {
        set<vector<pair<int, int>>> signatures;

        for (const auto &perm : permutations) {
            int pos[5];
            for (int i = 0; i < 5; ++i) pos[perm[i]] = i;

            vector<pair<int, int>> edges;
            for (int id = 0; id < 10; ++id) {
                if (!(mask & (1 << id))) continue;
                const auto &t = triples[id];
                int x = pos[t.a], y = pos[t.b], z = pos[t.c];
                int u = min({x, y, z});
                int v = max({x, y, z});
                if (u > v) swap(u, v);
                edges.push_back({u, v});
            }
            sort(edges.begin(), edges.end());
            edges.erase(unique(edges.begin(), edges.end()), edges.end());
            signatures.insert(edges);
        }

        return (int)signatures.size();
    };

    const int TOTAL = 1 << 10;
    vector<char> good(TOTAL, false);
    int minSize = 11;

    for (int mask = 1; mask < TOTAL; ++mask) {
        if (fullRankMask(mask)) {
            good[mask] = true;
            minSize = min(minSize, __builtin_popcount((unsigned)mask));
        }
    }

    int baseMask = -1;
    int bestSignature = -1;

    for (int mask = 1; mask < TOTAL; ++mask) {
        if (!good[mask]) continue;
        if (__builtin_popcount((unsigned)mask) != minSize) continue;

        int sig = signatureDiversity(mask);
        if (sig > bestSignature || (sig == bestSignature && (baseMask == -1 || mask < baseMask))) {
            bestSignature = sig;
            baseMask = mask;
        }
    }

    if (baseMask == -1) baseMask = TOTAL - 1;

    for (int id = 0; id < 10; ++id)
        if (baseMask & (1 << id)) askBase(id);

    auto solveForPermutation = [&](const array<int, 5> &perm, int mask)
            -> optional<array<ll, 5>> {
        int pos[5];
        for (int i = 0; i < 5; ++i) pos[perm[i]] = i;

        vector<Edge> adj[5];

        for (int id = 0; id < 10; ++id) {
            if (!(mask & (1 << id))) continue;
            const auto &t = triples[id];
            int x = pos[t.a], y = pos[t.b], z = pos[t.c];
            int u = min({x, y, z});
            int v = max({x, y, z});
            ll w = 2LL * answer[t.a][t.b][t.c];
            adj[u].push_back({v, w});
            adj[v].push_back({u, w});
        }

        int sign[5] = {0, 0, 0, 0, 0};
        ll offset[5] = {0, 0, 0, 0, 0};
        queue<int> q;
        sign[0] = 1;
        q.push(0);

        bool ok = true;
        bool odd = false;
        ll twiceRoot = 0;

        while (!q.empty() && ok) {
            int u = q.front();
            q.pop();

            for (const auto &e : adj[u]) {
                int v = e.to;

                if (sign[v] == 0) {
                    sign[v] = -sign[u];
                    offset[v] = e.w - offset[u];
                    q.push(v);
                } else if (sign[v] == sign[u]) {
                    ll candidate = sign[u] * (e.w - offset[u] - offset[v]);
                    if (!odd) {
                        twiceRoot = candidate;
                        odd = true;
                    } else if (twiceRoot != candidate) {
                        ok = false;
                    }
                } else {
                    if (offset[u] + offset[v] != e.w) ok = false;
                }
            }
        }

        if (!ok || !odd) return nullopt;
        for (int i = 0; i < 5; ++i)
            if (sign[i] == 0) return nullopt;

        array<ll, 5> rankScore;
        for (int i = 0; i < 5; ++i) {
            ll numerator = sign[i] * twiceRoot + 2LL * offset[i];
            if (numerator % 4 != 0) return nullopt;
            rankScore[i] = numerator / 4;
            if (rankScore[i] < 0 || rankScore[i] > 1000000000LL) return nullopt;
        }

        for (int i = 1; i < 5; ++i)
            if (rankScore[i - 1] > rankScore[i]) return nullopt;

        array<ll, 5> byLabel;
        for (int i = 0; i < 5; ++i) byLabel[perm[i]] = rankScore[i];

        for (int id = 0; id < 10; ++id) {
            if (!(mask & (1 << id))) continue;
            const auto &t = triples[id];
            ll mn = min({byLabel[t.a], byLabel[t.b], byLabel[t.c]});
            ll mx = max({byLabel[t.a], byLabel[t.b], byLabel[t.c]});
            if (mn + mx != answer[t.a][t.b][t.c]) return nullopt;
        }

        return byLabel;
    };

    auto getCandidates = [&](int mask) {
        set<array<ll, 5>> uniqueCandidates;
        for (const auto &perm : permutations) {
            auto candidate = solveForPermutation(perm, mask);
            if (candidate) uniqueCandidates.insert(*candidate);
        }
        return vector<array<ll, 5>>(uniqueCandidates.begin(), uniqueCandidates.end());
    };

    vector<array<ll, 5>> candidates = getCandidates(baseMask);

    while (candidates.size() != 1 && baseMask != TOTAL - 1) {
        int bestTriple = -1;
        int bestDistinct = -1;

        for (int id = 0; id < 10; ++id) {
            if (baseMask & (1 << id)) continue;
            const auto &t = triples[id];

            set<ll> values;
            for (const auto &c : candidates) {
                ll mn = min({c[t.a], c[t.b], c[t.c]});
                ll mx = max({c[t.a], c[t.b], c[t.c]});
                values.insert(mn + mx);
            }

            int distinct = (int)values.size();
            if (distinct > bestDistinct) {
                bestDistinct = distinct;
                bestTriple = id;
            }
        }

        if (bestTriple == -1) break;
        askBase(bestTriple);
        baseMask |= (1 << bestTriple);
        candidates = getCandidates(baseMask);
    }

    if (candidates.empty()) {
        for (int id = 0; id < 10; ++id)
            if (!(baseMask & (1 << id))) askBase(id);
        baseMask = TOTAL - 1;
        candidates = getCandidates(baseMask);
    }

    if (candidates.empty()) return 0;

    array<ll, 5> initial = candidates[0];
    vector<ll> score(n + 1);

    vector<pair<ll, int>> known;
    for (int i = 0; i < 5; ++i) {
        score[i + 1] = initial[i];
        known.push_back({initial[i], i + 1});
    }
    sort(known.begin(), known.end());

    bool hasDuplicate = false;
    int duplicate1 = -1, duplicate2 = -1;

    for (int i = 1; i < (int)known.size(); ++i) {
        if (known[i].first == known[i - 1].first) {
            hasDuplicate = true;
            duplicate1 = known[i - 1].second;
            duplicate2 = known[i].second;
            break;
        }
    }

    auto addKnown = [&](ll value, int index) {
        known.push_back({value, index});
        sort(known.begin(), known.end());

        if (!hasDuplicate) {
            for (int i = 1; i < (int)known.size(); ++i) {
                if (known[i].first == known[i - 1].first) {
                    hasDuplicate = true;
                    duplicate1 = known[i - 1].second;
                    duplicate2 = known[i].second;
                    break;
                }
            }
        }
    };

    for (int index = 6; index <= n; ++index) {
        ll value;

        if (hasDuplicate) {
            ll equalValue = score[duplicate1];
            ll response = ask(duplicate1, duplicate2, index);
            value = response - equalValue;
        } else {
            int bestGapIndex = 0;
            ll bestGap = LLONG_MAX;

            for (int i = 0; i + 1 < (int)known.size(); ++i) {
                ll gap = known[i + 1].first - known[i].first;
                if (gap < bestGap) {
                    bestGap = gap;
                    bestGapIndex = i;
                }
            }

            ll u = known[bestGapIndex].first;
            ll v = known[bestGapIndex + 1].first;
            int iu = known[bestGapIndex].second;
            int iv = known[bestGapIndex + 1].second;

            ll response = ask(iu, iv, index);
            ll plateau = u + v;

            if (response < plateau) {
                value = response - v;
            } else if (response > plateau) {
                value = response - u;
            } else {
                if (known.back().first > v) {
                    ll w = known.back().first;
                    int iw = known.back().second;
                    ll secondResponse = ask(iv, iw, index);
                    value = secondResponse - w;
                } else {
                    ll z = known.front().first;
                    int iz = known.front().second;
                    ll secondResponse = ask(iz, iu, index);
                    value = secondResponse - z;
                }
            }
        }

        score[index] = value;
        if (!hasDuplicate) addKnown(value, index);
    }

    cout << '!';
    for (int i = 1; i <= n; ++i) cout << ' ' << score[i];
    cout << '\n';
    cout.flush();

    return 0;
}

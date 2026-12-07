#include <bits/stdc++.h>
using namespace std;

struct HistQuery {
    int a, b, c;
    long long r;
};

struct LocalQuery {
    int a, b, c;
    long long r;
};

struct Edge {
    int from, to;
    long long w;
};

static int n;
static vector<char> safeLabel;
static vector<HistQuery> historyQueries;
static map<array<int, 3>, long long> queryCache;
static vector<int> location;
static const int MAX_HISTORY = 20;
static const long long INF = (1LL << 60);

long long ask(int a, int b, int c) {
    array<int, 3> key = {a, b, c};
    sort(key.begin(), key.end());

    auto it = queryCache.find(key);
    if (it != queryCache.end()) return it->second;

    cout << "? " << key[0] << ' ' << key[1] << ' ' << key[2] << endl;

    long long r;
    if (!(cin >> r) || r < 0) exit(0);

    queryCache[key] = r;
    historyQueries.push_back({key[0], key[1], key[2], r});

    if (r == 0) {
        safeLabel[key[0]] = 1;
        safeLabel[key[1]] = 1;
        safeLabel[key[2]] = 1;
    }

    return r;
}

bool feasibleOrder(int m, const vector<LocalQuery>& qs, const vector<int>& pos) {
    Edge edges[256];
    int ec = 0;

    auto addEdge = [&](int from, int to, long long w) {
        edges[ec++] = {from, to, w};
    };

    int source = m;

    for (int i = 0; i < m; ++i) {
        long long low = (i == 0 ? 0 : 1);
        long long high = (i == 0 ? 0 : 1000000000LL);
        addEdge(i, source, -low);
        addEdge(source, i, high);
    }

    for (int i = 0; i + 1 < m; ++i) {
        addEdge(i + 1, i, 0);
    }

    for (const auto& q : qs) {
        int mn = m, mx = -1;
        mn = min(mn, pos[q.a]);
        mn = min(mn, pos[q.b]);
        mn = min(mn, pos[q.c]);
        mx = max(mx, pos[q.a]);
        mx = max(mx, pos[q.b]);
        mx = max(mx, pos[q.c]);

        addEdge(mn, mx, q.r);
        addEdge(mx, mn, -q.r);
    }

    long long dist[10];
    for (int i = 0; i <= m; ++i) dist[i] = INF;
    dist[source] = 0;

    for (int it = 0; it <= m; ++it) {
        bool changed = false;
        for (int e = 0; e < ec; ++e) {
            if (dist[edges[e].from] == INF) continue;
            long long nd = dist[edges[e].from] + edges[e].w;
            if (nd < dist[edges[e].to]) {
                dist[edges[e].to] = nd;
                changed = true;
            }
        }
        if (!changed) return true;
        if (it == m) return false;
    }

    return true;
}

vector<int> possibleLabels(const vector<int>& labels) {
    int m = (int)labels.size();

    vector<LocalQuery> qs;
    for (int i = 0; i < m; ++i) location[labels[i]] = i;

    for (int h = (int)historyQueries.size() - 1;
         h >= 0 && (int)qs.size() < MAX_HISTORY; --h) {
        const auto& q = historyQueries[h];
        if (location[q.a] < 0 || location[q.b] < 0 || location[q.c] < 0) continue;
        qs.push_back({location[q.a], location[q.b], location[q.c], q.r});
    }

    for (int i = 0; i < m; ++i) location[labels[i]] = -1;

    vector<int> result;
    vector<int> rest;
    vector<int> pos(m);

    for (int z = 0; z < m; ++z) {
        if (safeLabel[labels[z]]) continue;

        rest.clear();
        for (int i = 0; i < m; ++i) {
            if (i != z) rest.push_back(i);
        }
        sort(rest.begin(), rest.end());

        bool ok = false;
        do {
            pos[z] = 0;
            for (int i = 0; i < (int)rest.size(); ++i) pos[rest[i]] = i + 1;
            if (feasibleOrder(m, qs, pos)) {
                ok = true;
                break;
            }
        } while (next_permutation(rest.begin(), rest.end()));

        if (ok) result.push_back(z);
    }

    return result;
}

void markSafe(const vector<int>& labels, const vector<int>& possible) {
    vector<char> in(labels.size(), 0);
    for (int p : possible) in[p] = 1;
    for (int i = 0; i < (int)labels.size(); ++i) {
        if (!in[i]) safeLabel[labels[i]] = 1;
    }
}

vector<int> makeCandidates(const vector<int>& possible, const vector<int>& labels) {
    vector<int> result;

    auto add = [&](int p) {
        if (find(result.begin(), result.end(), p) == result.end()) {
            result.push_back(p);
        }
    };

    for (int p : possible) {
        if ((int)result.size() < 2) add(p);
    }
    for (int i = 0; i < (int)labels.size() && (int)result.size() < 2; ++i) {
        if (safeLabel[labels[i]]) add(i);
    }
    for (int i = 0; i < (int)labels.size() && (int)result.size() < 2; ++i) {
        add(i);
    }

    return result;
}

vector<int> reduce4(const vector<int>& group, const vector<int>& sub,
                    const vector<char>& allowed) {
    vector<int> actual;
    for (int p : sub) actual.push_back(group[p]);

    auto queryExcluding = [&](int excluded) {
        vector<int> t;
        for (int i = 0; i < 4; ++i) {
            if (i != excluded) t.push_back(actual[i]);
        }
        return ask(t[0], t[1], t[2]);
    };

    vector<int> possible;
    vector<int> filtered;

    auto finish = [&](vector<int> candidates) {
        vector<int> result;
        for (int p : candidates) {
            if (find(result.begin(), result.end(), p) == result.end()) {
                result.push_back(p);
            }
        }
        for (int p : sub) {
            if ((int)result.size() >= 2) break;
            if (allowed[p] && find(result.begin(), result.end(), p) == result.end()) {
                result.push_back(p);
            }
        }
        for (int p : sub) {
            if ((int)result.size() >= 2) break;
            if (find(result.begin(), result.end(), p) == result.end()) {
                result.push_back(p);
            }
        }
        return result;
    };

    auto evaluate = [&]() {
        possible = possibleLabels(actual);
        markSafe(actual, possible);
        filtered.clear();
        for (int p : possible) {
            if (allowed[sub[p]]) filtered.push_back(sub[p]);
        }
        return (int)filtered.size() <= 2;
    };

    long long r0 = queryExcluding(0);
    if (evaluate()) return finish(filtered);

    long long r1 = queryExcluding(1);
    if (evaluate()) return finish(filtered);

    long long r2 = queryExcluding(2);
    if (evaluate()) return finish(filtered);

    long long mx = max({r0, r1, r2});
    vector<int> bad;
    if (r0 == mx) bad.push_back(0);
    if (r1 == mx) bad.push_back(1);
    if (r2 == mx) bad.push_back(2);

    vector<int> candidates;
    if (bad.size() == 1) {
        for (int i = 0; i < 4; ++i) {
            if (i != bad[0] && i != 3) candidates.push_back(sub[i]);
        }
    } else {
        for (int i = 0; i < 4; ++i) {
            if (find(bad.begin(), bad.end(), i) == bad.end()) {
                candidates.push_back(sub[i]);
            }
        }
        if (candidates.size() < 2) candidates.push_back(sub[bad[0]]);
    }

    for (int b : bad) safeLabel[actual[b]] = 1;
    if (bad.size() == 1) safeLabel[actual[3]] = 1;

    return finish(candidates);
}

vector<int> shrinkBy4(const vector<int>& group, vector<int> possible) {
    int m = (int)group.size();

    while (possible.size() > 2) {
        vector<int> sub;
        vector<char> inSub(m, 0);

        for (int p : possible) {
            if ((int)sub.size() < 4) {
                sub.push_back(p);
                inSub[p] = 1;
            }
        }
        for (int i = 0; i < m && (int)sub.size() < 4; ++i) {
            if (!inSub[i]) {
                sub.push_back(i);
                inSub[i] = 1;
            }
        }

        vector<char> allowed(m, 0);
        for (int p : possible) allowed[p] = 1;

        vector<int> local = reduce4(group, sub, allowed);

        vector<int> nextPossible;
        for (int p : possible) {
            if (!inSub[p]) nextPossible.push_back(p);
        }
        for (int p : local) nextPossible.push_back(p);

        sort(nextPossible.begin(), nextPossible.end());
        nextPossible.erase(unique(nextPossible.begin(), nextPossible.end()),
                           nextPossible.end());

        possible = nextPossible;
        markSafe(group, possible);
    }

    return possible;
}

vector<int> reduceGroup(const vector<int>& group) {
    int m = (int)group.size();

    if (m == 4) {
        vector<int> sub = {0, 1, 2, 3};
        vector<char> allowed(4, 1);
        return reduce4(group, sub, allowed);
    }

    vector<int> possible;

    auto run = [&](const array<int, 3>& t) {
        ask(group[t[0]], group[t[1]], group[t[2]]);
        possible = possibleLabels(group);
        markSafe(group, possible);
    };

    vector<array<int, 3>> usedTests;
    usedTests.push_back({0, 1, 2});
    usedTests.push_back({0, 3, 4});

    run(usedTests[0]);
    if (possible.size() <= 2) return makeCandidates(possible, group);

    run(usedTests[1]);
    if (possible.size() <= 2) return makeCandidates(possible, group);

    array<int, 3> best = {-1, -1, -1};
    int bestScore = INT_MAX;
    int bestCached = INT_MAX;
    int bestCount = -1;

    for (int a = 0; a < m; ++a) {
        for (int b = a + 1; b < m; ++b) {
            for (int c = b + 1; c < m; ++c) {
                array<int, 3> t = {a, b, c};
                bool duplicate = false;
                for (const auto& old : usedTests) {
                    if (old == t) duplicate = true;
                }
                if (duplicate) continue;

                array<int, 3> key = {group[a], group[b], group[c]};
                sort(key.begin(), key.end());
                bool cached = queryCache.find(key) != queryCache.end();

                int cnt = 0;
                for (int p : possible) {
                    if (p == a || p == b || p == c) ++cnt;
                }

                int score = abs(2 * cnt - (int)possible.size());
                if (score < bestScore ||
                    (score == bestScore && cached < bestCached) ||
                    (score == bestScore && cached == bestCached && cnt > bestCount)) {
                    bestScore = score;
                    bestCached = cached;
                    bestCount = cnt;
                    best = t;
                }
            }
        }
    }

    if (best[0] != -1) {
        run(best);
        if (possible.size() <= 2) return makeCandidates(possible, group);
    }

    possible = shrinkBy4(group, possible);
    return makeCandidates(possible, group);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;

    safeLabel.assign(n + 1, 0);
    location.assign(n + 1, -1);

    vector<char> used(n + 1, 0);
    int usedCount = 0;
    vector<int> candidates;

    while (true) {
        vector<int> group;
        vector<char> inGroup(n + 1, 0);

        for (int x : candidates) {
            group.push_back(x);
            inGroup[x] = 1;
        }

        for (int i = 1; i <= n && (int)group.size() < 7; ++i) {
            if (!used[i]) {
                group.push_back(i);
                inGroup[i] = 1;
                used[i] = 1;
                ++usedCount;
            }
        }

        for (int i = 1; i <= n && (int)group.size() < 7; ++i) {
            if (!inGroup[i] && safeLabel[i]) {
                group.push_back(i);
                inGroup[i] = 1;
                if (!used[i]) {
                    used[i] = 1;
                    ++usedCount;
                }
            }
        }

        for (int i = 1; i <= n && (int)group.size() < 7; ++i) {
            if (!inGroup[i]) {
                group.push_back(i);
                inGroup[i] = 1;
                if (!used[i]) {
                    used[i] = 1;
                    ++usedCount;
                }
            }
        }

        vector<int> local = reduceGroup(group);
        candidates.clear();
        for (int p : local) candidates.push_back(group[p]);

        for (int i = 1; i <= n && (int)candidates.size() < 2; ++i) {
            if (find(candidates.begin(), candidates.end(), i) == candidates.end()) {
                candidates.push_back(i);
            }
        }

        if (usedCount == n) break;
    }

    cout << "! " << candidates[0] << ' ' << candidates[1] << endl;
    return 0;
}

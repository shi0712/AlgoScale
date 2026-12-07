#include <bits/stdc++.h>
using namespace std;

using Key = tuple<long long, int, int>;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    auto answer = [&](int a, int b) {
        cout << "! " << a + 1 << ' ' << b + 1 << endl;
        int verdict;
        if (!(cin >> verdict)) exit(0);
        if (verdict < 0) exit(0);
    };

    if (n <= 2) {
        if (n == 1) answer(0, 0);
        else answer(0, 1);
        return 0;
    }

    mt19937 rng(static_cast<unsigned>(
        chrono::steady_clock::now().time_since_epoch().count()));

    vector<vector<pair<int, int>>> adj(n);
    vector<long long> lcmValue(n, 1);
    vector<char> possible(n, 1);
    vector<char> exhausted(n, 0);
    vector<char> blocked(n, 0);
    vector<int> possibleList;
    vector<int> position(n);
    vector<int> noChange(n, 0);
    vector<int> tie(n);

    possibleList.reserve(n);
    for (int i = 0; i < n; ++i) {
        position[i] = i;
        possibleList.push_back(i);
        tie[i] = static_cast<int>(rng());
    }

    set<Key> active;
    for (int i = 0; i < n; ++i) {
        active.insert(Key{lcmValue[i], tie[i], i});
    }

    unordered_set<long long> asked;
    asked.reserve(static_cast<size_t>(n) * 4);

    auto keyOf = [&](int i) {
        return Key{lcmValue[i], tie[i], i};
    };

    auto askedKey = [&](int a, int b) {
        if (a > b) swap(a, b);
        return static_cast<long long>(a) * n + b;
    };

    auto ask = [&](int a, int b) {
        cout << "? " << a + 1 << ' ' << b + 1 << endl;
        int g;
        if (!(cin >> g)) exit(0);
        if (g < 0) exit(0);
        return g;
    };

    auto capLcm = [&](long long a, int b) {
        long long gg = std::gcd(a, static_cast<long long>(b));
        __int128 value = static_cast<__int128>(a / gg) * b;
        if (value >= n) return static_cast<long long>(n);
        return static_cast<long long>(value);
    };

    int zeroIndex = -1;

    auto eliminate = [&](int x) {
        if (!possible[x]) return;
        int p = position[x];
        int last = possibleList.back();
        possibleList[p] = last;
        position[last] = p;
        possibleList.pop_back();
        possible[x] = 0;
    };

    auto filterFrom = [&](int x) {
        if (lcmValue[x] == 1) return;
        for (const auto &edge : adj[x]) {
            int to = edge.first;
            int g = edge.second;
            if (possible[to] && g % lcmValue[x] != 0) {
                eliminate(to);
            }
        }
    };

    auto updateLcm = [&](int x, int g) {
        long long next = capLcm(lcmValue[x], g);
        if (next == lcmValue[x]) return false;

        active.erase(keyOf(x));
        lcmValue[x] = next;

        if (next >= n) {
            zeroIndex = x;
            return true;
        }

        blocked[x] = 0;
        noChange[x] = 0;
        if (!exhausted[x]) active.insert(keyOf(x));
        return true;
    };

    auto query = [&](int u, int v) {
        int g = ask(u, v);
        adj[u].push_back({v, g});
        adj[v].push_back({u, g});

        bool changed = updateLcm(u, g);
        if (zeroIndex < 0) changed |= updateLcm(v, g);
        if (zeroIndex >= 0) return true;

        filterFrom(u);
        filterFrom(v);
        return changed;
    };

    auto pickCandidate = [&](int u) {
        int sz = static_cast<int>(possibleList.size());
        if (sz == 0) return -1;

        for (int attempt = 0; attempt < 40; ++attempt) {
            int v = possibleList[static_cast<int>(rng() % static_cast<unsigned>(sz))];
            if (v == u) continue;
            if (!asked.count(askedKey(u, v))) return v;
        }

        int start = static_cast<int>(rng() % static_cast<unsigned>(sz));
        for (int k = 0; k < sz; ++k) {
            int v = possibleList[(start + k) % sz];
            if (v == u) continue;
            if (!asked.count(askedKey(u, v))) return v;
        }
        return -1;
    };

    long long patience = 2;
    bool fullMode = false;

    while (true) {
        if (zeroIndex >= 0) {
            answer(zeroIndex, zeroIndex);
            return 0;
        }

        if (possibleList.size() <= 2) {
            if (possibleList.empty()) {
                answer(0, 0);
            } else if (possibleList.size() == 1) {
                answer(possibleList[0], possibleList[0]);
            } else {
                answer(possibleList[0], possibleList[1]);
            }
            return 0;
        }

        if (active.empty()) {
            bool any = false;
            for (int i = 0; i < n; ++i) {
                if (!exhausted[i]) {
                    blocked[i] = 0;
                    noChange[i] = 0;
                    active.insert(keyOf(i));
                    any = true;
                }
            }

            if (!any) {
                answer(possibleList[0], possibleList[1]);
                return 0;
            }

            if (!fullMode) {
                patience *= 2;
                if (patience >= 32) fullMode = true;
            }
        }

        auto it = prev(active.end());
        int u = get<2>(*it);

        int v = pickCandidate(u);
        if (v < 0) {
            exhausted[u] = 1;
            active.erase(keyOf(u));
            continue;
        }

        int before = static_cast<int>(possibleList.size());
        bool changed = query(u, v);

        if (zeroIndex >= 0) {
            answer(zeroIndex, zeroIndex);
            return 0;
        }

        if (changed || static_cast<int>(possibleList.size()) != before) {
            noChange[u] = 0;
        } else {
            ++noChange[u];
            if (!fullMode) {
                long long limit = patience;
                long long z = lcmValue[u];
                int lg = 0;
                while (z > 1) {
                    z >>= 1;
                    ++lg;
                }
                limit += 2LL * lg;
                if (noChange[u] >= limit) {
                    active.erase(keyOf(u));
                    blocked[u] = 1;
                }
            }
        }
    }
}

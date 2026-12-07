#include <bits/stdc++.h>
using namespace std;

struct ClassInfo {
    vector<uint16_t> x;
    vector<uint16_t> rm;
    uint16_t s = 0;
    int count = 0;
    int next = -1;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    auto ask = [&](int i, int j) -> int {
        cout << "? " << i << ' ' << j << '\n' << flush;
        int v;
        if (!(cin >> v)) exit(0);
        if (v == -1) exit(0);
        return v;
    };

    if (n == 1) {
        cout << "!\n1\n0\n" << flush;
        return 0;
    }

    int k = 1;
    for (int cand = min(n - 1, 8); cand >= 1; --cand) {
        long long f = 1;
        for (int t = 2; t <= cand + 1; ++t) f *= t;
        long long estimated = 1LL * n * f;
        long long ops = f * 1LL * n * n;
        long long bytes = 2LL * estimated * n;
        if (estimated <= 200000LL && ops <= 60000000LL && bytes <= 120000000LL) {
            k = cand;
            break;
        }
    }

    vector<int> knownR(n, -1);
    for (int j = k + 1; j < n; ++j) {
        knownR[j] = ask(0, j);
    }

    vector<ClassInfo> classes;
    unordered_map<uint64_t, int> firstClass;
    firstClass.reserve(400000);

    vector<int> b(n), p(n), seen(n, 0);

    for (int s = 0; s < n; ++s) {
        int stamp = s + 1;
        bool ok = true;

        for (int j = k + 1; j < n; ++j) {
            int v = knownR[j] ^ s;
            if (v >= n || seen[v] == stamp) {
                ok = false;
                break;
            }
            seen[v] = stamp;
            b[j] = v;
        }
        if (!ok) continue;

        vector<int> rem;
        for (int v = 0; v < n; ++v) {
            if (seen[v] != stamp) rem.push_back(v);
        }

        if (s > k && b[s] != 0) continue;
        if (s <= k && find(rem.begin(), rem.end(), 0) == rem.end()) continue;

        sort(rem.begin(), rem.end());
        do {
            for (int j = 0; j <= k; ++j) b[j] = rem[j];
            if (b[s] != 0) continue;

            vector<uint16_t> rm(k + 1), x(n);
            for (int j = 0; j <= k; ++j) rm[j] = uint16_t(s ^ b[j]);
            for (int j = 0; j < n; ++j) p[b[j]] = j;
            for (int i = 0; i < n; ++i) x[i] = uint16_t(p[i] ^ s);

            uint64_t h = 0xcbf29ce484222325ULL;
            auto mix = [&](uint32_t v) {
                h = (h ^ (uint64_t(v) + 0x9e3779b9u)) * 0x100000001b3ULL;
            };
            for (uint16_t v : rm) mix(v);
            for (uint16_t v : x) mix(v);

            auto it = firstClass.find(h);
            int oldHead = (it == firstClass.end() ? -1 : it->second);
            int found = -1;
            for (int id = oldHead; id != -1; id = classes[id].next) {
                if (classes[id].rm == rm && classes[id].x == x) {
                    found = id;
                    break;
                }
            }

            if (found != -1) {
                ++classes[found].count;
            } else {
                ClassInfo c;
                c.rm = move(rm);
                c.x = move(x);
                c.s = uint16_t(s);
                c.count = 1;
                c.next = oldHead;
                classes.push_back(move(c));
                firstClass[h] = int(classes.size()) - 1;
            }
        } while (next_permutation(rem.begin(), rem.end()));
    }

    vector<int> possible;
    possible.reserve(classes.size());
    for (int i = 0; i < (int)classes.size(); ++i) possible.push_back(i);

    auto rValue = [&](int id, int col) -> int {
        if (knownR[col] != -1) return knownR[col];
        return classes[id].rm[col];
    };

    auto prediction = [&](int id, int row, int col) -> int {
        int rv = rValue(id, col);
        if (row == 0) return rv;
        return int(classes[id].x[row]) ^ rv;
    };

    auto filterAsk = [&](int row, int col) {
        int answer = ask(row, col);
        vector<int> np;
        np.reserve(possible.size());
        for (int id : possible) {
            if (prediction(id, row, col) == answer) np.push_back(id);
        }
        possible.swap(np);
        if (row == 0) knownR[col] = answer;
    };

    auto getKnownColumn = [&]() -> int {
        for (int j = 0; j < n; ++j) {
            if (knownR[j] != -1) return j;
        }
        return 0;
    };

    auto tryOneShot = [&]() -> bool {
        if (possible.size() == 1) return true;
        if (possible.size() > 500) return false;

        vector<pair<int, int>> queries;
        for (int col = 0; col <= k; ++col) {
            if (knownR[col] == -1) queries.push_back({0, col});
        }

        int xcol = getKnownColumn();
        for (int row = 1; row < n; ++row) {
            if (knownR[0] == -1) queries.push_back({row, 0});
            if (!(xcol == 0 && knownR[0] == -1)) queries.push_back({row, xcol});
        }

        vector<int> mark(8192, -1);
        int token = 0;
        for (auto [row, col] : queries) {
            ++token;
            bool unique = true;
            for (int id : possible) {
                int v = prediction(id, row, col);
                if (mark[v] == token) {
                    unique = false;
                    break;
                }
                mark[v] = token;
            }
            if (unique) {
                filterAsk(row, col);
                return possible.size() == 1;
            }
        }
        return false;
    };

    const int MAXV = 8192;
    vector<int> cnt(MAXV, 0), stamp(MAXV, 0);
    int stampCounter = 0;

    while (possible.size() > 1) {
        if (possible.size() <= 500 && tryOneShot()) break;

        int m = int(possible.size());
        int bestCol = -1, bestMax = m + 1, bestDistinct = -1;

        for (int col = 1; col <= k; ++col) {
            if (knownR[col] != -1) continue;
            int cur = ++stampCounter;
            int mx = 0, distinct = 0;
            for (int id : possible) {
                int v = prediction(id, 0, col);
                if (stamp[v] != cur) {
                    stamp[v] = cur;
                    cnt[v] = 0;
                    ++distinct;
                }
                mx = max(mx, ++cnt[v]);
            }
            if (mx < bestMax || (mx == bestMax && distinct > bestDistinct)) {
                bestMax = mx;
                bestDistinct = distinct;
                bestCol = col;
            }
        }

        if (bestCol == -1 || bestMax == m) break;
        filterAsk(0, bestCol);
    }

    while (possible.size() > 1) {
        vector<pair<int, int>> queries;
        for (int col = 0; col <= k; ++col) {
            if (knownR[col] == -1) queries.push_back({0, col});
        }

        int xcol = getKnownColumn();
        for (int row = 1; row < n; ++row) {
            if (knownR[0] == -1) queries.push_back({row, 0});
            if (!(xcol == 0 && knownR[0] == -1)) queries.push_back({row, xcol});
        }

        int m = int(possible.size());
        int bestRow = -1, bestCol = -1;
        int bestMax = m + 1, bestDistinct = -1;

        for (auto [row, col] : queries) {
            int cur = ++stampCounter;
            int mx = 0, distinct = 0;
            bool useless = false;

            for (int id : possible) {
                int v = prediction(id, row, col);
                if (stamp[v] != cur) {
                    stamp[v] = cur;
                    cnt[v] = 0;
                    ++distinct;
                }
                mx = max(mx, ++cnt[v]);
                if (mx > bestMax) {
                    useless = true;
                    break;
                }
            }

            if (!useless && (mx < bestMax || (mx == bestMax && distinct > bestDistinct))) {
                bestMax = mx;
                bestDistinct = distinct;
                bestRow = row;
                bestCol = col;
            }
            if (bestMax == 1) break;
        }

        if (bestRow == -1) {
            if (knownR[0] == -1) {
                bestRow = 0;
                bestCol = 0;
            } else {
                bestRow = 1;
                bestCol = 0;
            }
        }

        filterAsk(bestRow, bestCol);
    }

    const ClassInfo &ans = classes[possible[0]];
    cout << "!\n";
    cout << ans.count << '\n';
    for (int i = 0; i < n; ++i) {
        if (i) cout << ' ';
        cout << (int(ans.x[i]) ^ int(ans.s));
    }
    cout << '\n' << flush;
    return 0;
}

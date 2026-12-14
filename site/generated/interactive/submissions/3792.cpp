#include <bits/stdc++.h>
using namespace std;

using ull = unsigned long long;
using ld = long double;

static ld combVal(int n, int k) {
    if (k < 0 || k > n) return 0;
    k = min(k, n - k);
    ld r = 1;
    for (int i = 1; i <= k; ++i) {
        r *= (ld)(n - k + i);
        r /= (ld)i;
    }
    return r;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    vector<vector<unsigned char>> knownEdge(n + 1, vector<unsigned char>(n + 1, 0));
    vector<pair<int, int>> answerEdges;
    answerEdges.reserve(n - 1);

    auto addEdge = [&](int u, int v) {
        if (u > v) swap(u, v);
        if (!knownEdge[u][v]) {
            knownEdge[u][v] = knownEdge[v][u] = 1;
            answerEdges.emplace_back(u, v);
        }
    };

    vector<unsigned char> inActive(n + 1, 1);

    mt19937_64 rng(
        (unsigned long long)chrono::steady_clock::now().time_since_epoch().count()
        ^ (unsigned long long)(uintptr_t)&rng
    );

    auto sendQuery = [&](const vector<int>& d, string& response) -> bool {
        cout << '?';
        for (int i = 1; i <= n; ++i) {
            cout << ' ' << d[i];
        }
        cout << '\n' << flush;
        if (!(cin >> response)) return false;
        if (response == "-1") return false;
        return true;
    };

    auto chooseWeight = [&](int q, int m) -> pair<int, ld> {
        int bestW = -1;
        ld bestLambda = 1e100L;
        ld capNeed = 20.0L * (ld)m;

        for (int w = 1; w <= q / 2; ++w) {
            ld cap = combVal(q, w);
            if (cap < capNeed) continue;

            ld alpha = (ld)w / (ld)q;
            ld covered = 1.0L - powl(1.0L - alpha, 3.0L);
            int u = (int)ceill((ld)q * covered);
            u = max(u, w);
            u = min(u, q);

            ld lambda = (ld)m * combVal(u, w) / combVal(q, w);
            if (lambda < bestLambda) {
                bestLambda = lambda;
                bestW = w;
            }
        }
        return {bestW, bestLambda};
    };

    auto chooseCodeParameters = [&](int m, int minQ) -> pair<int, int> {
        int baseQ = 45;
        for (int q = 5; q <= 60; ++q) {
            auto [w, lambda] = chooseWeight(q, m);
            if (w != -1 && lambda <= 0.70L) {
                baseQ = q;
                break;
            }
        }

        int q = max(baseQ, minQ);
        q = min(q, 60);

        while (q < 60) {
            auto [w, lambda] = chooseWeight(q, m);
            if (w != -1) break;
            ++q;
        }

        auto [w, lambda] = chooseWeight(q, m);
        if (w == -1) {
            q = 60;
            w = 10;
        }
        return {q, w};
    };

    auto makeCodes = [&](int m, int q, int w) -> vector<ull> {
        vector<ull> codes;
        codes.reserve(m);
        unordered_set<ull> used;
        used.reserve(m * 2 + 10);

        vector<int> positions(q);
        iota(positions.begin(), positions.end(), 0);

        while ((int)codes.size() < m) {
            shuffle(positions.begin(), positions.end(), rng);
            ull mask = 0;
            for (int i = 0; i < w; ++i) {
                mask |= (1ULL << positions[i]);
            }
            if (used.insert(mask).second) {
                codes.push_back(mask);
            }
        }
        return codes;
    };

    int bonusQ = 0;

    while (true) {
        vector<int> active;
        active.reserve(n);
        for (int v = 1; v <= n; ++v) {
            if (inActive[v]) active.push_back(v);
        }

        if (active.empty()) break;

        if ((int)answerEdges.size() == n - 1) {
            for (int v : active) inActive[v] = 0;
            break;
        }

        int m = (int)active.size();

        auto [baseQ, baseW] = chooseCodeParameters(m, bonusQ);
        int q = baseQ;
        int w = baseW;

        // Direct singleton queries are better for small residual sets.
        if (m - 1 <= q) {
            bool ok = true;
            vector<int> d(n + 1, 0);

            for (int i = 0; i + 1 < m && ok; ++i) {
                fill(d.begin(), d.end(), 0);
                int center = active[i];
                d[center] = 1;

                string response;
                if (!sendQuery(d, response)) return 0;

                for (int j = 0; j < m; ++j) {
                    if (j == i) continue;
                    int other = active[j];
                    if (response[other - 1] == '1') {
                        addEdge(center, other);
                    }
                }
            }

            if (!ok) return 0;
            for (int v : active) inActive[v] = 0;
            bonusQ = 0;
            continue;
        }

        vector<ull> codes = makeCodes(m, q, w);
        vector<ull> observation(m, 0);
        vector<int> d(n + 1, 0);

        bool protocolOk = true;
        for (int bit = 0; bit < q && protocolOk; ++bit) {
            fill(d.begin(), d.end(), 0);

            for (int i = 0; i < m; ++i) {
                if ((codes[i] >> bit) & 1ULL) {
                    d[active[i]] = 1;
                }
            }

            string response;
            if (!sendQuery(d, response)) return 0;

            for (int i = 0; i < m; ++i) {
                if (response[active[i] - 1] == '1') {
                    observation[i] |= (1ULL << bit);
                }
            }
        }

        if (!protocolOk) return 0;

        vector<unsigned char> decoded(m, 0);
        int decodedCount = 0;

        for (int i = 0; i < m; ++i) {
            ull y = observation[i];
            int ids[3];
            int cnt = 0;
            bool tooMany = false;

            for (int j = 0; j < m; ++j) {
                if (i == j) continue;

                // codes[j] is a subset of the observed union.
                if ((codes[j] & ~y) == 0ULL) {
                    if (cnt == 3) {
                        tooMany = true;
                        break;
                    }
                    ids[cnt++] = j;
                }
            }

            if (tooMany) continue;

            ull uni = 0;
            for (int t = 0; t < cnt; ++t) {
                uni |= codes[ids[t]];
            }
            if (uni != y) continue;

            // Every codeword in the candidate set must be indispensable.
            bool essential = true;
            for (int a = 0; a < cnt; ++a) {
                ull others = 0;
                for (int b = 0; b < cnt; ++b) {
                    if (a != b) others |= codes[ids[b]];
                }
                if ((codes[ids[a]] & ~others) == 0ULL) {
                    essential = false;
                    break;
                }
            }
            if (!essential) continue;

            decoded[i] = 1;
            ++decodedCount;

            int v = active[i];
            for (int t = 0; t < cnt; ++t) {
                int u = active[ids[t]];
                addEdge(v, u);
            }
        }

        if (decodedCount == 0) {
            // Safety fallback; in a nonempty forest this should not be needed.
            vector<int> d2(n + 1, 0);
            for (int i = 0; i + 1 < m; ++i) {
                fill(d2.begin(), d2.end(), 0);
                int center = active[i];
                d2[center] = 1;

                string response;
                if (!sendQuery(d2, response)) return 0;

                for (int j = 0; j < m; ++j) {
                    if (j == i) continue;
                    int other = active[j];
                    if (response[other - 1] == '1') {
                        addEdge(center, other);
                    }
                }
            }
            for (int v : active) inActive[v] = 0;
            bonusQ = 0;
            continue;
        }

        for (int i = 0; i < m; ++i) {
            if (decoded[i]) {
                inActive[active[i]] = 0;
            }
        }

        if (decodedCount < max(2, m / 20)) {
            bonusQ = min(20, bonusQ + 8);
        } else {
            bonusQ = 0;
        }
    }

    cout << "!\n";
    for (auto [u, v] : answerEdges) {
        cout << u << ' ' << v << '\n';
    }
    cout << flush;

    return 0;
}

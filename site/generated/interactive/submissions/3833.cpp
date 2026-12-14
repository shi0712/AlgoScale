#include <bits/stdc++.h>
using namespace std;

struct Candidate {
    int u, v;
    int edgeIndex;
    int sign;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    const int m = n - 1;

    auto ask = [&](int vertex, const string& bits) -> int {
        cout << "? " << vertex << ' ' << bits << '\n' << flush;
        int answer;
        if (!(cin >> answer)) return -1;
        if (answer < 0) return -1;
        return answer;
    };

    if (n == 2) {
        string b = "0";
        int answer = ask(1, b);
        if (answer < 0) return 0;

        if (answer == 1) {
            cout << "! 1 2\n" << flush;
        } else {
            cout << "! 2 1\n" << flush;
        }
        return 0;
    }

    mt19937_64 rng(
        (uint64_t)chrono::steady_clock::now().time_since_epoch().count()
    );

    int initialBits = 0;
    while ((1LL << initialBits) < m) ++initialBits;

    vector<uint64_t> codeword(m);

    if (initialBits == 0) {
        codeword[0] = 0;
    } else {
        int totalMasks = 1 << initialBits;
        vector<uint64_t> masks(totalMasks);
        iota(masks.begin(), masks.end(), 0ULL);
        shuffle(masks.begin(), masks.end(), rng);
        for (int i = 0; i < m; ++i) {
            codeword[i] = masks[i];
        }
    }

    unordered_map<uint64_t, int> codewordIndex;
    codewordIndex.reserve(m * 2 + 10);
    for (int i = 0; i < m; ++i) {
        codewordIndex[codeword[i]] = i;
    }

    vector<int> q0(n);
    vector<int> weight(n);
    vector<vector<int>> selectedCount(initialBits, vector<int>(n));

    string zeroBits(m, '0');

    for (int v = 0; v < n; ++v) {
        int answer = ask(v + 1, zeroBits);
        if (answer < 0) return 0;
        q0[v] = answer;
        weight[v] = m - answer;
    }

    for (int bit = 0; bit < initialBits; ++bit) {
        string b(m, '0');
        int selected = 0;

        for (int i = 0; i < m; ++i) {
            if ((codeword[i] >> bit) & 1ULL) {
                b[i] = '1';
                ++selected;
            }
        }

        for (int v = 0; v < n; ++v) {
            int answer = ask(v + 1, b);
            if (answer < 0) return 0;

            selectedCount[bit][v] =
                (answer - q0[v] + selected) / 2;
        }
    }

    vector<Candidate> candidates;
    candidates.reserve(n * n);

    for (int u = 0; u < n; ++u) {
        for (int v = u + 1; v < n; ++v) {
            int sign = weight[v] - weight[u];
            if (sign != 1 && sign != -1) continue;

            bool valid = true;
            uint64_t mask = 0;

            for (int bit = 0; bit < initialBits; ++bit) {
                int difference =
                    selectedCount[bit][v] - selectedCount[bit][u];

                if (sign == 1) {
                    if (difference != 0 && difference != 1) {
                        valid = false;
                        break;
                    }
                    if (difference == 1) {
                        mask |= (1ULL << bit);
                    }
                } else {
                    if (difference != 0 && difference != -1) {
                        valid = false;
                        break;
                    }
                    if (difference == -1) {
                        mask |= (1ULL << bit);
                    }
                }
            }

            if (!valid) continue;

            auto it = codewordIndex.find(mask);
            if (it == codewordIndex.end()) continue;

            candidates.push_back({u, v, it->second, sign});
        }
    }

    int round = 0;

    while (true) {
        vector<int> countPerEdge(m, 0);
        for (const Candidate& c : candidates) {
            ++countPerEdge[c.edgeIndex];
        }

        bool finished = true;
        for (int i = 0; i < m; ++i) {
            if (countPerEdge[i] != 1) {
                finished = false;
                break;
            }
        }
        if (finished) break;

        vector<char> neededVertex(n, false);
        for (const Candidate& c : candidates) {
            if (countPerEdge[c.edgeIndex] > 1) {
                neededVertex[c.u] = true;
                neededVertex[c.v] = true;
            }
        }

        vector<int> subsetBit(m, 0);

        if (round < 80) {
            for (int i = 0; i < m; ++i) {
                subsetBit[i] = (int)(rng() & 1ULL);
            }
        } else {
            int singleton = (round - 80) % m;
            subsetBit[singleton] = 1;
        }

        string queryBits(m, '0');
        for (int i = 0; i < m; ++i) {
            if (subsetBit[i]) queryBits[i] = '1';
        }

        vector<int> queriedAnswer(n, 0);

        for (int v = 0; v < n; ++v) {
            if (!neededVertex[v]) continue;
            int answer = ask(v + 1, queryBits);
            if (answer < 0) return 0;
            queriedAnswer[v] = answer;
        }

        vector<Candidate> filtered;
        filtered.reserve(candidates.size());

        for (const Candidate& c : candidates) {
            if (countPerEdge[c.edgeIndex] == 1) {
                filtered.push_back(c);
                continue;
            }

            int expectedDifference =
                c.sign * (2 * subsetBit[c.edgeIndex] - 1);

            int actualDifference =
                queriedAnswer[c.v] - queriedAnswer[c.u];

            if (actualDifference == expectedDifference) {
                filtered.push_back(c);
            }
        }

        candidates.swap(filtered);
        ++round;
    }

    vector<int> s(m), f(m);

    for (const Candidate& c : candidates) {
        int edge = c.edgeIndex;

        if (c.sign == 1) {
            s[edge] = c.u + 1;
            f[edge] = c.v + 1;
        } else {
            s[edge] = c.v + 1;
            f[edge] = c.u + 1;
        }
    }

    cout << '!';
    for (int i = 0; i < m; ++i) {
        cout << ' ' << s[i] << ' ' << f[i];
    }
    cout << '\n' << flush;

    return 0;
}

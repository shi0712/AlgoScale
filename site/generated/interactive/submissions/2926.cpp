#include <bits/stdc++.h>
using namespace std;

static int n;
static unordered_map<long long, int> memo;

static int area16(int a, int b, int c) {
    if (a + b <= c || a + c <= b || b + c <= a) return 0;
    return (a + b + c) * (-a + b + c) *
           (a - b + c) * (a + b - c);
}

static long long queryKey(int i, int j, int k) {
    int x[3] = {i, j, k};
    sort(x, x + 3);
    long long base = n + 1LL;
    return (x[0] * base + x[1]) * base + x[2];
}

static int ask(int i, int j, int k) {
    int x[3] = {i, j, k};
    sort(x, x + 3);

    long long key = queryKey(x[0], x[1], x[2]);
    auto it = memo.find(key);
    if (it != memo.end()) return it->second;

    cout << "? " << x[0] << ' ' << x[1] << ' ' << x[2] << '\n';
    cout.flush();

    long long response;
    if (!(cin >> response) || response < 0) exit(0);

    memo[key] = static_cast<int>(response);
    return static_cast<int>(response);
}

[[noreturn]] static void answer(const vector<int>& values) {
    cout << '!';
    for (int i = 1; i <= n; ++i) cout << ' ' << values[i];
    cout << '\n';
    cout.flush();
    exit(0);
}

[[noreturn]] static void impossible() {
    cout << "! -1\n";
    cout.flush();
    exit(0);
}

static bool goodAnchorValues(int a, int b) {
    if (a < 2 || b < 2) return false;
    return !((a == 2 && b == 4) || (a == 4 && b == 2));
}

[[noreturn]] static void decodeWithAnchor(
    vector<int> values, int p, int q
) {
    int a = values[p];
    int b = values[q];

    for (int i = 1; i <= n; ++i) {
        if (values[i] != 0) continue;

        int response = ask(p, q, i);
        int found = 0;

        for (int x = 1; x <= 4; ++x) {
            if (area16(a, b, x) == response) {
                if (found != 0) exit(0);
                found = x;
            }
        }

        if (found == 0) exit(0);
        values[i] = found;
    }

    answer(values);
}

[[noreturn]] static void decodeFromTwoOnes(
    vector<int> values, int oneA, int oneB
) {
    vector<char> nonOneFlag(n + 1, false);

    for (int i = 1; i <= n; ++i) {
        if (values[i] == 1) continue;

        if (values[i] >= 2) {
            nonOneFlag[i] = true;
            continue;
        }

        int response = ask(oneA, oneB, i);
        if (response == 3) {
            values[i] = 1;
        } else if (response == 0) {
            nonOneFlag[i] = true;
        } else {
            exit(0);
        }
    }

    bool complete = true;
    for (int i = 1; i <= n; ++i) {
        if (values[i] == 0) {
            complete = false;
            break;
        }
    }
    if (complete) answer(values);

    vector<int> nonOnes;
    for (int i = 1; i <= n; ++i) {
        if (nonOneFlag[i] || values[i] >= 2) nonOnes.push_back(i);
    }

    for (int x = 0; x < (int)nonOnes.size(); ++x) {
        int i = nonOnes[x];
        if (values[i] < 2) continue;

        for (int y = x + 1; y < (int)nonOnes.size(); ++y) {
            int j = nonOnes[y];
            if (values[j] >= 2 &&
                goodAnchorValues(values[i], values[j])) {
                decodeWithAnchor(values, i, j);
            }
        }
    }

    int limit = min<int>(4, nonOnes.size());

    for (int x = 0; x < limit; ++x) {
        for (int y = x + 1; y < limit; ++y) {
            int i = nonOnes[x];
            int j = nonOnes[y];

            if (values[i] >= 2 && values[j] >= 2) {
                if (values[i] == values[j]) {
                    decodeWithAnchor(values, i, j);
                }
                continue;
            }

            int response = ask(oneA, i, j);
            int common = 0;

            if (response == 15) common = 2;
            else if (response == 35) common = 3;
            else if (response == 63) common = 4;
            else if (response != 0) exit(0);

            if (common != 0) {
                if (values[i] != 0 && values[i] != common) exit(0);
                if (values[j] != 0 && values[j] != common) exit(0);
                values[i] = values[j] = common;
                decodeWithAnchor(values, i, j);
            }
        }
    }

    impossible();
}

static inline int packedValue(uint32_t state, int position) {
    return int((state >> (2 * position)) & 3U) + 1;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;

    memo.reserve(3 * n + 256);
    memo.max_load_factor(0.7f);

    vector<int> responseValues;
    for (int a = 1; a <= 4; ++a) {
        for (int b = 1; b <= 4; ++b) {
            for (int c = 1; c <= 4; ++c) {
                responseValues.push_back(area16(a, b, c));
            }
        }
    }
    sort(responseValues.begin(), responseValues.end());
    responseValues.erase(
        unique(responseValues.begin(), responseValues.end()),
        responseValues.end()
    );

    int responseId[5][5][5] = {};
    for (int a = 1; a <= 4; ++a) {
        for (int b = 1; b <= 4; ++b) {
            for (int c = 1; c <= 4; ++c) {
                responseId[a][b][c] = int(
                    lower_bound(
                        responseValues.begin(),
                        responseValues.end(),
                        area16(a, b, c)
                    ) - responseValues.begin()
                );
            }
        }
    }

    int sampleSize = min(n, 9);
    uint32_t stateCount = 1U << (2 * sampleSize);

    vector<uint32_t> candidates(stateCount);
    iota(candidates.begin(), candidates.end(), 0U);

    struct Triple {
        int i, j, k;
    };

    vector<Triple> triples;
    for (int i = 0; i < sampleSize; ++i) {
        for (int j = i + 1; j < sampleSize; ++j) {
            for (int k = j + 1; k < sampleSize; ++k) {
                triples.push_back({i, j, k});
            }
        }
    }

    vector<vector<uint8_t>> predicted(
        triples.size(), vector<uint8_t>(stateCount)
    );

    for (int t = 0; t < (int)triples.size(); ++t) {
        auto [i, j, k] = triples[t];
        for (uint32_t state = 0; state < stateCount; ++state) {
            predicted[t][state] = static_cast<uint8_t>(
                responseId[
                    packedValue(state, i)
                ][
                    packedValue(state, j)
                ][
                    packedValue(state, k)
                ]
            );
        }
    }

    vector<char> queried(triples.size(), false);

    while (true) {
        vector<int> fixed(sampleSize, 0);

        for (int p = 0; p < sampleSize; ++p) {
            int value = packedValue(candidates[0], p);
            bool same = true;

            for (uint32_t state : candidates) {
                if (packedValue(state, p) != value) {
                    same = false;
                    break;
                }
            }

            if (same) fixed[p] = value;
        }

        vector<int> values(n + 1, 0);
        for (int i = 0; i < sampleSize; ++i) {
            values[i + 1] = fixed[i];
        }

        for (int i = 0; i < sampleSize; ++i) {
            if (fixed[i] == 0) continue;

            for (int j = i + 1; j < sampleSize; ++j) {
                if (fixed[j] != 0 &&
                    goodAnchorValues(fixed[i], fixed[j])) {
                    decodeWithAnchor(values, i + 1, j + 1);
                }
            }
        }

        int firstOne = -1;
        for (int i = 0; i < sampleSize; ++i) {
            if (fixed[i] != 1) continue;

            if (firstOne == -1) {
                firstOne = i;
            } else {
                decodeFromTwoOnes(values, firstOne + 1, i + 1);
            }
        }

        if (n == sampleSize && candidates.size() == 1) {
            for (int i = 0; i < sampleSize; ++i) {
                values[i + 1] = packedValue(candidates[0], i);
            }
            answer(values);
        }

        int bestTriple = -1;
        size_t bestMaximum = numeric_limits<size_t>::max();
        unsigned long long bestSquareSum =
            numeric_limits<unsigned long long>::max();

        for (int t = 0; t < (int)triples.size(); ++t) {
            if (queried[t]) continue;

            array<int, 16> count{};
            for (uint32_t state : candidates) {
                ++count[predicted[t][state]];
            }

            size_t maximum = 0;
            unsigned long long squareSum = 0;
            int nonempty = 0;

            for (int amount : count) {
                if (amount != 0) ++nonempty;
                maximum = max(maximum, (size_t)amount);
                squareSum +=
                    (unsigned long long)amount * (unsigned long long)amount;
            }

            if (nonempty < 2) continue;

            if (maximum < bestMaximum ||
                (maximum == bestMaximum &&
                 squareSum < bestSquareSum)) {
                bestMaximum = maximum;
                bestSquareSum = squareSum;
                bestTriple = t;
            }
        }

        if (bestTriple == -1) impossible();

        queried[bestTriple] = true;
        auto [i, j, k] = triples[bestTriple];

        int response = ask(i + 1, j + 1, k + 1);
        auto it = lower_bound(
            responseValues.begin(), responseValues.end(), response
        );
        if (it == responseValues.end() || *it != response) exit(0);

        int wantedId = int(it - responseValues.begin());

        vector<uint32_t> nextCandidates;
        nextCandidates.reserve(candidates.size());

        for (uint32_t state : candidates) {
            if (predicted[bestTriple][state] == wantedId) {
                nextCandidates.push_back(state);
            }
        }

        if (nextCandidates.empty()) exit(0);
        candidates.swap(nextCandidates);
    }
}

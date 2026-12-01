#include <bits/stdc++.h>
using namespace std;

int ask(const vector<int>& indices) {
    cout << "? " << indices.size();
    for (int index : indices) cout << ' ' << index;
    cout << '\n';
    cout.flush();

    int response;
    if (!(cin >> response) || response == -1) exit(0);
    return response;
}

bool buildFillers(
    const vector<int>& known,
    const vector<int>& answer,
    const vector<int>& moduli,
    vector<vector<vector<int>>>& fillers
) {
    fillers.clear();
    fillers.resize(moduli.size());

    for (int mi = 0; mi < (int)moduli.size(); ++mi) {
        int mod = moduli[mi];
        int need = mod - 1;

        if ((int)known.size() < need || known.size() >= 64) return false;

        const uint64_t NONE = numeric_limits<uint64_t>::max();
        vector<vector<uint64_t>> dp(need + 1, vector<uint64_t>(mod, NONE));
        dp[0][0] = 0;

        for (int j = 0; j < (int)known.size(); ++j) {
            int value = answer[known[j]] % mod;
            for (int count = min(need - 1, j); count >= 0; --count) {
                for (int residue = 0; residue < mod; ++residue) {
                    if (dp[count][residue] == NONE) continue;

                    int nextResidue = (residue + value) % mod;
                    if (dp[count + 1][nextResidue] == NONE) {
                        dp[count + 1][nextResidue] =
                            dp[count][residue] | (uint64_t(1) << j);
                    }
                }
            }
        }

        fillers[mi].resize(mod);

        for (int targetResidue = 0; targetResidue < mod; ++targetResidue) {
            int requiredSum = (mod - targetResidue) % mod;
            uint64_t mask = dp[need][requiredSum];
            if (mask == NONE) return false;

            for (int j = 0; j < (int)known.size(); ++j) {
                if ((mask >> j) & 1ULL) {
                    fillers[mi][targetResidue].push_back(known[j]);
                }
            }

            if ((int)fillers[mi][targetResidue].size() != need) return false;
        }
    }

    return true;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n) || n == -1) return 0;

    uint64_t seed =
        chrono::steady_clock::now().time_since_epoch().count() ^
        uint64_t(reinterpret_cast<uintptr_t>(&n));
    mt19937_64 rng(seed);

    const vector<int> moduli = {3, 5, 7, 11};

    vector<int> answer(n + 1, 0);
    vector<int> remaining(n);
    iota(remaining.begin(), remaining.end(), 1);

    vector<int> known;
    vector<vector<vector<int>>> fillers;
    int anchor = -1;
    int layer = 0;

    while (!remaining.empty()) {
        int m = (int)remaining.size();

        vector<int> order = remaining;
        shuffle(order.begin(), order.end(), rng);

        vector<int> endpoints;
        int tested = 0;

        while ((int)endpoints.size() < 2) {
            int untested = m - tested;

            if ((int)endpoints.size() + untested == 2) {
                while (tested < m) {
                    endpoints.push_back(order[tested++]);
                }
                break;
            }

            int candidate = order[tested++];
            vector<int> query;
            query.reserve(m - 1);

            for (int position : remaining) {
                if (position != candidate) query.push_back(position);
            }

            if (ask(query) == 1) endpoints.push_back(candidate);
        }

        int lowValue = layer + 1;
        int highValue = n - layer;

        int lowPosition;
        int highPosition;

        if (layer == 0) {
            lowPosition = endpoints[0];
            highPosition = endpoints[1];
            anchor = lowPosition;
        } else {
            int x = endpoints[0];
            int y = endpoints[1];

            bool sameParity = (ask({anchor, x}) == 1);
            bool lowIsOdd = (lowValue & 1);

            if (sameParity == lowIsOdd) {
                lowPosition = x;
                highPosition = y;
            } else {
                lowPosition = y;
                highPosition = x;
            }
        }

        answer[lowPosition] = lowValue;
        answer[highPosition] = highValue;
        known.push_back(lowPosition);
        known.push_back(highPosition);

        vector<int> nextRemaining;
        nextRemaining.reserve(m - 2);

        for (int position : remaining) {
            if (position != endpoints[0] && position != endpoints[1]) {
                nextRemaining.push_back(position);
            }
        }

        remaining.swap(nextRemaining);
        ++layer;

        if (remaining.empty()) break;
        if (buildFillers(known, answer, moduli, fillers)) break;
    }

    if (!remaining.empty()) {
        int modulusCount = (int)moduli.size();
        vector<vector<int>> residues(
            modulusCount, vector<int>(n + 1, -1)
        );

        for (int mi = 0; mi < modulusCount; ++mi) {
            int mod = moduli[mi];
            vector<int> count(mod, 0);

            for (int value = 1; value <= n; ++value) {
                ++count[value % mod];
            }

            for (int position : known) {
                residues[mi][position] = answer[position] % mod;
                --count[residues[mi][position]];
            }

            vector<int> order = remaining;
            shuffle(order.begin(), order.end(), rng);

            for (int position : order) {
                vector<int> candidates;
                for (int residue = 0; residue < mod; ++residue) {
                    if (count[residue] > 0) candidates.push_back(residue);
                }

                shuffle(candidates.begin(), candidates.end(), rng);
                stable_sort(
                    candidates.begin(),
                    candidates.end(),
                    [&](int a, int b) {
                        return count[a] > count[b];
                    }
                );

                int chosen = candidates.back();

                for (int j = 0; j + 1 < (int)candidates.size(); ++j) {
                    int target = candidates[j];
                    vector<int> query = fillers[mi][target];
                    query.push_back(position);

                    if (ask(query) == 1) {
                        chosen = target;
                        break;
                    }
                }

                residues[mi][position] = chosen;
                --count[chosen];
            }
        }

        for (int position : remaining) {
            int found = -1;

            for (int value = 1; value <= n; ++value) {
                bool matches = true;

                for (int mi = 0; mi < (int)moduli.size(); ++mi) {
                    if (value % moduli[mi] != residues[mi][position]) {
                        matches = false;
                        break;
                    }
                }

                if (matches) {
                    found = value;
                    break;
                }
            }

            if (found == -1) return 0;
            answer[position] = found;
        }
    }

    if (answer[1] > n / 2) {
        for (int i = 1; i <= n; ++i) {
            answer[i] = n + 1 - answer[i];
        }
    }

    cout << '!';
    for (int i = 1; i <= n; ++i) {
        cout << ' ' << answer[i];
    }
    cout << '\n';
    cout.flush();

    return 0;
}

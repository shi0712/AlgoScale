#include <bits/stdc++.h>
using namespace std;

using ull = unsigned long long;

struct Candidate {
    vector<int> order;
    vector<ull> cover;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, k;
    if (!(cin >> n >> k)) return 0;

    if (n == 1) {
        cout << "! 1" << endl;
        return 0;
    }

    const long long totalPairs = 1LL * n * (n - 1) / 2;
    const int pairWords = int((totalPairs + 63) / 64);

    vector<vector<int>> pairId(n, vector<int>(n, -1));
    int id = 0;
    for (int i = 0; i < n; ++i) {
        for (int j = i + 1; j < n; ++j) {
            pairId[i][j] = pairId[j][i] = id++;
        }
    }

    auto makeCover = [&](const vector<int>& order) {
        vector<ull> cover(pairWords, 0);
        for (int i = 0; i < n; ++i) {
            int limit = min(n - 1, i + k);
            for (int j = i + 1; j <= limit; ++j) {
                int p = pairId[order[i]][order[j]];
                cover[p >> 6] |= 1ULL << (p & 63);
            }
        }
        return cover;
    };

    vector<vector<int>> baseline;
    {
        int blockSize = (k == 1 ? 1 : k / 2);
        int blocks = n / blockSize;

        for (int root = 0; root < blocks / 2; ++root) {
            vector<int> blockOrder;
            blockOrder.reserve(blocks);
            blockOrder.push_back(root);

            for (int j = 1; j < blocks; ++j) {
                int b;
                if (j & 1) {
                    b = root + (j + 1) / 2;
                } else {
                    b = root - j / 2;
                }
                b %= blocks;
                if (b < 0) b += blocks;
                blockOrder.push_back(b);
            }

            vector<int> order;
            order.reserve(n);
            for (int b : blockOrder) {
                for (int t = 0; t < blockSize; ++t) {
                    order.push_back(b * blockSize + t);
                }
            }
            baseline.push_back(move(order));
        }
    }

    vector<Candidate> candidates;
    candidates.reserve(n + 32 + baseline.size());

    for (int step = 1; step <= n / 2; ++step) {
        int g = gcd(step, n);
        int cycleLength = n / g;

        for (int variant = 0; variant < 2; ++variant) {
            int phase = variant ? cycleLength / 2 : 0;
            vector<int> order;
            order.reserve(n);

            if (variant == 0) {
                for (int r = 0; r < g; ++r) {
                    for (int t = 0; t < cycleLength; ++t) {
                        int pos = (t + phase) % cycleLength;
                        order.push_back(
                            (r + int(1LL * pos * step % n)) % n
                        );
                    }
                }
            } else {
                for (int r = g - 1; r >= 0; --r) {
                    for (int t = 0; t < cycleLength; ++t) {
                        int pos = (t + phase) % cycleLength;
                        order.push_back(
                            (r + int(1LL * pos * step % n)) % n
                        );
                    }
                }
            }

            candidates.push_back({order, makeCover(order)});
        }
    }

    mt19937 rng(712367821);
    for (int rep = 0; rep < 32; ++rep) {
        vector<int> order(n);
        iota(order.begin(), order.end(), 0);
        shuffle(order.begin(), order.end(), rng);
        candidates.push_back({order, makeCover(order)});
    }

    for (const auto& order : baseline) {
        candidates.push_back({order, makeCover(order)});
    }

    vector<ull> covered(pairWords, 0);
    vector<char> used(candidates.size(), false);
    vector<int> selected;
    long long remaining = totalPairs;

    while (remaining > 0 && selected.size() < baseline.size()) {
        long long bestGain = 0;
        int bestCandidate = -1;

        for (int c = 0; c < int(candidates.size()); ++c) {
            if (used[c]) continue;

            long long gain = 0;
            for (int w = 0; w < pairWords; ++w) {
                gain += __builtin_popcountll(
                    candidates[c].cover[w] & ~covered[w]
                );
            }

            if (gain > bestGain) {
                bestGain = gain;
                bestCandidate = c;
            }
        }

        if (bestCandidate == -1 || bestGain == 0) break;

        used[bestCandidate] = true;
        selected.push_back(bestCandidate);
        remaining -= bestGain;

        for (int w = 0; w < pairWords; ++w) {
            covered[w] |= candidates[bestCandidate].cover[w];
        }
    }

    vector<vector<int>> sessions;
    if (remaining == 0) {
        sessions.reserve(selected.size());
        for (int c : selected) {
            sessions.push_back(move(candidates[c].order));
        }
    } else {
        sessions = move(baseline);
    }

    const int words = (n + 63) / 64;
    vector<ull> untested(size_t(n) * words, 0);
    vector<ull> aliveBits(words, 0);

    for (int x = 0; x < n; ++x) {
        ull* row = &untested[size_t(x) * words];
        for (int y = 0; y < n; ++y) {
            if (x != y) row[y >> 6] |= 1ULL << (y & 63);
        }
        aliveBits[x >> 6] |= 1ULL << (x & 63);
    }

    vector<char> alive(n, true);
    long long unknownAlivePairs = totalPairs;
    int deadCount = 0;
    bool firstSession = true;

    for (const auto& order : sessions) {
        if (unknownAlivePairs == 0) break;

        if (!firstSession) {
            cout << "R" << endl;
        }
        firstSession = false;

        deque<int> memory;

        for (int x : order) {
            if (unknownAlivePairs == 0) break;
            if (!alive[x]) continue;

            bool useful = false;
            const ull* row = &untested[size_t(x) * words];
            for (int w = 0; w < words; ++w) {
                if (row[w] & aliveBits[w]) {
                    useful = true;
                    break;
                }
            }
            if (!useful) continue;

            cout << "? " << x + 1 << endl;

            string response;
            if (!(cin >> response)) return 0;
            if (response.empty() || response == "-1" ||
                response[0] == 'E' || response[0] == 'e') {
                return 0;
            }

            ull* rowX = &untested[size_t(x) * words];
            for (int y : memory) {
                ull maskY = 1ULL << (y & 63);
                if (rowX[y >> 6] & maskY) {
                    if (alive[x] && alive[y]) {
                        --unknownAlivePairs;
                    }
                    rowX[y >> 6] &= ~maskY;
                    untested[size_t(y) * words + (x >> 6)] &=
                        ~(1ULL << (x & 63));
                }
            }

            memory.push_back(x);
            if (int(memory.size()) > k) memory.pop_front();

            bool yes = response[0] == 'Y' || response[0] == 'y';
            if (yes) {
                long long removed = 0;
                for (int w = 0; w < words; ++w) {
                    removed += __builtin_popcountll(rowX[w] & aliveBits[w]);
                }
                unknownAlivePairs -= removed;

                alive[x] = false;
                aliveBits[x >> 6] &= ~(1ULL << (x & 63));
                ++deadCount;
            }
        }
    }

    cout << "! " << n - deadCount << endl;
    return 0;
}

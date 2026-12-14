#include <bits/stdc++.h>
using namespace std;

int n;
int curK;

int act(int wheel, long long shift) {
    cout << wheel << ' ' << shift << '\n' << flush;
    int response;
    if (!(cin >> response)) exit(0);
    if (response == -1 || response == 1) exit(0);
    curK = response;
    return response;
}

uint64_t rotateBits(uint64_t bits, int shift, uint64_t fullMask) {
    shift %= n;
    if (shift == 0) return bits & fullMask;
    return ((bits << shift) | (bits >> (n - shift))) & fullMask;
}

// Reconstructs the current configuration up to the symmetries of the occupied set,
// then aligns every wheel into one symmetry coset. Returns the resulting distinct count.
int reconstructAndAlign(int initialK) {
    const uint64_t fullMask = (1ULL << n) - 1;

    // Scan wheel 1 through all positions to recover the occupied set relative to it.
    vector<int> seen(n);
    seen[0] = initialK;

    for (int d = 1; d < n; ++d) {
        seen[d] = act(1, 1);
    }

    // Restore wheel 1 to its starting position.
    act(1, 1);

    int minimum = *min_element(seen.begin(), seen.end());
    uint64_t occupiedRelative = 0;
    for (int d = 0; d < n; ++d) {
        if (seen[d] == minimum) occupiedRelative |= (1ULL << d);
    }

    // Position 0 is always occupied globally, even if wheel 1 was unique there.
    occupiedRelative |= 1ULL;

    // Compute the translation stabilizer of the occupied set.
    vector<char> inStabilizer(n, false);
    for (int h = 0; h < n; ++h) {
        if (rotateBits(occupiedRelative, h, fullMask) == occupiedRelative) {
            inStabilizer[h] = true;
        }
    }

    vector<int> deltaRepresentative(n, 0);

    struct Hypothesis {
        int delta;
        int unique;
    };

    // Locate every other wheel by adaptive membership queries.
    for (int wheel = 2; wheel <= n; ++wheel) {
        vector<Hypothesis> hypotheses;
        for (int delta = 0; delta < n; ++delta) {
            if ((occupiedRelative >> delta) & 1ULL) {
                hypotheses.push_back({delta, 0});
                hypotheses.push_back({delta, 1});
            }
        }

        vector<char> queried(n, false);
        int currentLocalOffset = 0;

        auto allSameCoset = [&]() -> bool {
            if (hypotheses.empty()) return true;
            int base = hypotheses[0].delta;
            for (const auto &h : hypotheses) {
                int difference = (h.delta - base + n) % n;
                if (!inStabilizer[difference]) return false;
            }
            return true;
        };

        while (!allSameCoset()) {
            int bestOffset = -1;
            int bestLargest = INT_MAX;
            int bestSquares = INT_MAX;

            for (int q = 1; q < n; ++q) {
                if (queried[q]) continue;

                int countByResult[3] = {0, 0, 0}; // initialK-1, initialK, initialK+1

                for (const auto &h : hypotheses) {
                    int target = (h.delta + q) % n;
                    bool occupied = ((occupiedRelative >> target) & 1ULL) != 0;
                    int predicted = initialK - h.unique + (occupied ? 0 : 1);
                    int index = predicted - (initialK - 1);
                    if (0 <= index && index < 3) {
                        ++countByResult[index];
                    }
                }

                int largest = 0;
                int squares = 0;
                for (int c : countByResult) {
                    largest = max(largest, c);
                    squares += c * c;
                }

                if (largest < bestLargest ||
                    (largest == bestLargest && squares < bestSquares)) {
                    bestLargest = largest;
                    bestSquares = squares;
                    bestOffset = q;
                }
            }

            if (bestOffset == -1) break;

            act(wheel, bestOffset - currentLocalOffset);
            currentLocalOffset = bestOffset;
            queried[bestOffset] = true;

            int observed = curK;
            vector<Hypothesis> filtered;
            filtered.reserve(hypotheses.size());

            for (const auto &h : hypotheses) {
                int target = (h.delta + bestOffset) % n;
                bool occupied = ((occupiedRelative >> target) & 1ULL) != 0;
                int predicted = initialK - h.unique + (occupied ? 0 : 1);
                if (predicted == observed) {
                    filtered.push_back(h);
                }
            }
            hypotheses.swap(filtered);
        }

        if (!hypotheses.empty()) {
            deltaRepresentative[wheel - 1] = hypotheses[0].delta;
        }

        // Restore this wheel to its original position before locating the next one.
        if (currentLocalOffset != 0) {
            act(wheel, -currentLocalOffset);
        }
    }

    // Align every wheel into the selected symmetry coset of wheel 1's symbol.
    for (int wheel = 2; wheel <= n; ++wheel) {
        int delta = deltaRepresentative[wheel - 1];
        int shift = (n - delta) % n;
        if (shift != 0) {
            act(wheel, shift);
        }
    }

    return curK;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;
    if (!(cin >> curK)) return 0;

    if (curK == -1 || curK == 1) return 0;

    while (curK > 1) {
        // If every symbol is occupied, a single unit rotation certainly merges
        // a unique wheel into another occupied symbol.
        if (curK == n) {
            act(1, 1);
            continue;
        }

        reconstructAndAlign(curK);

        if (curK == 1) return 0;

        // Reaching here means the occupied set had a nontrivial rotational
        // symmetry. All wheels now lie in one symmetry coset. Move a duplicated
        // wheel just outside that coset to destroy the symmetry.
        int oldK = curK;
        bool brokeSymmetry = false;

        for (int wheel = 1; wheel <= n; ++wheel) {
            int response = act(wheel, 1);

            if (response == oldK + 1) {
                // The source group still existed, and a new unique symbol was added.
                curK = response;
                brokeSymmetry = true;
                break;
            }

            if (response == oldK) {
                // The wheel was unique in its group; move it back and try another.
                int restored = act(wheel, -1);
                curK = restored;
            }
        }

        if (!brokeSymmetry) {
            // This should be unreachable because there are more wheels than
            // positions in the symmetry coset.
            break;
        }
    }

    return 0;
}

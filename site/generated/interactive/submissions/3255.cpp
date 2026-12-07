#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;
    int k;
    if (!(cin >> k)) return 0;
    if (k <= 1) return 0;

    auto normMod = [&](int x) -> int {
        x %= n;
        if (x < 0) x += n;
        if (x > n / 2) x -= n;
        return x;
    };

    mt19937_64 rng(
        (uint64_t)chrono::steady_clock::now().time_since_epoch().count()
    );

    vector<int> units;
    for (int d = 1; d < n; ++d) {
        if (std::gcd(d, n) == 1) units.push_back(d);
    }

    auto act = [&](int i, int j) -> bool {
        cout << i << ' ' << j << '\n' << flush;
        if (!(cin >> k)) return false;
        return k > 0;
    };

    // Separate all symbols.  A processed wheel is never needed again:
    // it is either left unique, or moved to a previously absent symbol.
    while (k < n) {
        vector<int> order(n);
        iota(order.begin(), order.end(), 1);
        shuffle(order.begin(), order.end(), rng);

        for (int i : order) {
            if (k == n) break;

            int base = k;
            int d = units[rng() % units.size()];
            int t = 0;

            while (true) {
                if (!act(i, d)) return 0;
                ++t;
                if (k == 1) return 0;
                if (k != base) break;
            }

            if (k < base) {
                if (!act(i, normMod(-d * t))) return 0;
                if (k == 1) return 0;
            }
        }
    }

    // Now all positions are distinct.  Wheel 1 is the known offset 0.
    vector<int> U(n - 1);
    iota(U.begin(), U.end(), 1);

    vector<int> wheels(n - 1);
    iota(wheels.begin(), wheels.end(), 2);

    int groupSize = 1;

    while (!U.empty()) {
        int r = (int)U.size();

        vector<unsigned char> occupied(n, 0);
        occupied[0] = 1;
        for (int x : U) occupied[x] = 1;

        int D = (int)units.size();
        vector<vector<int>> dist(D, vector<int>(n, n));

        for (int di = 0; di < D; ++di) {
            int d = units[di];
            for (int x = 0; x < n; ++x) {
                int pos = x;
                for (int t = 1; t < n; ++t) {
                    pos = (pos + d) % n;
                    if (occupied[pos]) {
                        dist[di][x] = t;
                        break;
                    }
                }
            }
        }

        int wi = (int)(rng() % wheels.size());
        int u = wheels[wi];

        auto markerCost = [&](int m) -> double {
            if (m <= 1) return 0.0;
            double v = (m + 1) / 2.0;
            if (groupSize == 1) v *= 1.25;
            return v;
        };

        vector<int> C = U;

        auto chooseStep = [&]() -> int {
            vector<int> ids(D);
            iota(ids.begin(), ids.end(), 0);
            shuffle(ids.begin(), ids.end(), rng);

            double bestScore = 1e100;
            int bestDi = 0;

            for (int di : ids) {
                int cnt[51] = {};
                long long sumT = 0;

                for (int x : C) {
                    int t = dist[di][x];
                    ++cnt[t];
                    sumT += t;
                }

                double score = (double)sumT;
                for (int t = 1; t <= n; ++t) {
                    if (cnt[t]) score += cnt[t] * markerCost(cnt[t]);
                }

                if (score < bestScore - 1e-9) {
                    bestScore = score;
                    bestDi = di;
                }
            }
            return bestDi;
        };

        int di = chooseStep();
        int d = units[di];
        int T = 0;

        while (true) {
            if (!act(u, d)) return 0;
            ++T;
            if (k == 1) return 0;
            if (k != r + 1) break;
        }

        C.erase(
            remove_if(C.begin(), C.end(), [&](int x) {
                return dist[di][x] != T;
            }),
            C.end()
        );

        // Optionally use one more collision scan if its expected cost is
        // clearly better than resolving the remaining candidates directly.
        int extraScans = 0;
        while (C.size() > 1 && extraScans < 2) {
            double currentCost = markerCost((int)C.size());
            double bestAverage = 1e100;
            int bestDi = -1;

            for (int ei = 0; ei < D; ++ei) {
                int cnt[51] = {};
                long long sumT = 0;

                for (int x : C) {
                    int t = dist[ei][x];
                    ++cnt[t];
                    sumT += t;
                }

                double sum = (double)C.size() + (double)sumT;
                for (int t = 1; t <= n; ++t) {
                    if (cnt[t]) sum += cnt[t] * markerCost(cnt[t]);
                }

                double average = sum / (double)C.size();
                if (average < bestAverage - 1e-9) {
                    bestAverage = average;
                    bestDi = ei;
                }
            }

            if (bestDi < 0 || bestAverage >= currentCost * 0.9) break;

            if (!act(u, normMod(-d * T))) return 0;
            if (k == 1) return 0;

            di = bestDi;
            d = units[di];
            T = 0;

            while (true) {
                if (!act(u, d)) return 0;
                ++T;
                if (k == 1) return 0;
                if (k != r + 1) break;
            }

            C.erase(
                remove_if(C.begin(), C.end(), [&](int x) {
                    return dist[di][x] != T;
                }),
                C.end()
            );
            ++extraScans;
        }

        int originalOffset = (d * T) % n;
        int offset = originalOffset;

        auto isAbsentForCandidate = [&](int x, int off) -> bool {
            int pos = (x + off) % n;
            return !(pos == 0 || (occupied[pos] && pos != x));
        };

        // Relative rotations of u give binary queries on its unknown
        // original offset.  Use them while they split the candidates well.
        while (C.size() > 1) {
            int m = (int)C.size();
            int bestDelta = -1;
            int bestMax = m;
            int bestSquares = INT_MAX;

            for (int delta = 1; delta < n; ++delta) {
                int a = 0, b = 0;
                for (int x : C) {
                    if (isAbsentForCandidate(x, offset + delta)) ++b;
                    else ++a;
                }

                if (a == 0 || b == 0) continue;

                int mx = max(a, b);
                int squares = a * a + b * b;

                if (mx < bestMax ||
                    (mx == bestMax && squares < bestSquares)) {
                    bestMax = mx;
                    bestSquares = squares;
                    bestDelta = delta;
                }
            }

            if (bestDelta < 0 || bestMax * 4 > m * 3) break;

            if (!act(u, bestDelta)) return 0;
            if (k == 1) return 0;

            offset = (offset + bestDelta) % n;
            bool observedAbsent = (k == r + 1);

            C.erase(
                remove_if(C.begin(), C.end(), [&](int x) {
                    return isAbsentForCandidate(x, offset) != observedAbsent;
                }),
                C.end()
            );
        }

        int x = -1;

        if (C.size() == 1) {
            x = C[0];
            int currentPosition = (x + offset) % n;

            if (currentPosition != 0) {
                if (!act(u, normMod(-currentPosition))) return 0;
                if (k == 1) return 0;
            }
        } else {
            // Return u to the duplicated post-collision position.
            if (offset != originalOffset) {
                if (!act(u, normMod(originalOffset - offset))) return 0;
                if (k == 1) return 0;
                offset = originalOffset;
            }

            vector<int> candidates = C;
            shuffle(candidates.begin(), candidates.end(), rng);

            int markerPosition = 0;
            int baseline = k;

            auto moveMarker = [&](int to) -> bool {
                int delta = normMod(to - markerPosition);
                if (delta != 0) {
                    if (!act(1, delta)) return false;
                    markerPosition = to;
                    if (k == 1) return false;
                } else {
                    markerPosition = to;
                }
                return true;
            };

            if (groupSize >= 2) {
                for (int c : candidates) {
                    if (!moveMarker(c)) return 0;
                    if (k > baseline) {
                        x = c;
                        break;
                    }
                }
            } else {
                bool first = true;

                for (size_t idx = 0; idx < candidates.size(); ++idx) {
                    int c = candidates[idx];
                    if (!moveMarker(c)) return 0;

                    if (first) {
                        if (k == baseline + 1) {
                            x = c;
                            break;
                        }

                        if (k == baseline - 1) {
                            first = false;
                            baseline = k;
                            continue;
                        }

                        if (idx + 1 >= candidates.size()) {
                            x = c;
                            break;
                        }

                        int c2 = candidates[++idx];
                        if (!moveMarker(c2)) return 0;

                        if (k == baseline - 1) {
                            x = c;
                            break;
                        }
                        if (k == baseline + 1) {
                            x = c2;
                            break;
                        }

                        first = false;
                        baseline = k;
                    } else {
                        if (k == baseline + 1) {
                            x = c;
                            break;
                        }
                    }
                }
            }

            if (x < 0) return 0;

            if (markerPosition != 0) {
                if (!act(1, normMod(-markerPosition))) return 0;
                if (k == 1) return 0;
            }

            int p = (x + originalOffset) % n;
            if (p != 0) {
                if (!act(u, normMod(-p))) return 0;
                if (k == 1) return 0;
            }
        }

        U.erase(remove(U.begin(), U.end(), x), U.end());
        wheels.erase(remove(wheels.begin(), wheels.end(), u), wheels.end());
        ++groupSize;
    }

    return 0;
}

#include <bits/stdc++.h>
using namespace std;

int n, visibleCount;

void flipBarrier(int i, int j) {
    cout << i << ' ' << j << '\n' << flush;
    int x;
    if (!(cin >> x)) exit(0);
    if (x < 0) exit(0);
    visibleCount = x;
    if (visibleCount == n) exit(0);
}

void solveRow(int l) {
    int m = n - l + 1;

    int before = visibleCount;
    flipBarrier(l, l);
    int d = visibleCount - before;

    if (d == -1) {
        flipBarrier(l, l);
        return;
    }
    if (d == 1) return;
    if (d != 0) exit(0);

    if (m == 1) {
        flipBarrier(l, l);
        return;
    }

    int total = 1 << m;
    int singletonBit = 1 << (m - 1);

    vector<int> cand;
    for (int s = 1; s < total; ++s) {
        if (s != singletonBit) cand.push_back(s);
    }

    int T = singletonBit;
    vector<char> visited(total, 0);
    visited[0] = 1;
    visited[T] = 1;

    auto rebuild = [&]() {
        cand.clear();
        for (int s = 1; s < total; ++s) cand.push_back(s);
    };

    auto finishKnown = [&]() -> bool {
        int active = cand[0] ^ T;
        while (active) {
            int b = __builtin_ctz((unsigned)active);
            active &= active - 1;
            flipBarrier(l, n - b);
        }
        return true;
    };

    auto processFlip = [&](int b, int &delta) -> bool {
        int oldT = T;
        int oldVisible = visibleCount;

        flipBarrier(l, n - b);
        T ^= (1 << b);
        delta = visibleCount - oldVisible;

        if (delta > 0) {
            cand.erase(
                remove_if(cand.begin(), cand.end(), [&](int s) {
                    return (((s ^ oldT) >> b) & 1) == 0;
                }),
                cand.end()
            );
        } else if (delta < 0) {
            cand.erase(
                remove_if(cand.begin(), cand.end(), [&](int s) {
                    return (((s ^ oldT) >> b) & 1) == 1;
                }),
                cand.end()
            );
        }

        if (cand.empty()) rebuild();

        if (cand.size() == 1) {
            if (cand[0] == T) return true;
            return finishKnown();
        }

        auto it = lower_bound(cand.begin(), cand.end(), T);
        if (it != cand.end() && *it == T) {
            if (delta > 0) {
                int v = visibleCount;
                flipBarrier(l, l);
                int d2 = visibleCount - v;

                if (d2 == -1) {
                    flipBarrier(l, l);
                    return true;
                }
                if (d2 == 1) return true;
                if (d2 != 0) exit(0);

                flipBarrier(l, l);
            }

            cand.erase(it);
            if (cand.empty()) rebuild();
            if (cand.size() == 1) return finishKnown();
        }

        return false;
    };

    bool done = false;

    for (int step = 0; step < m && !done; ++step) {
        int best = -1;
        int bestScore = -1;

        for (int b = 0; b < m; ++b) {
            int target = T ^ (1 << b);
            if (visited[target]) continue;

            int pos = 0;
            for (int s : cand) {
                pos += ((s ^ T) >> b) & 1;
            }
            int neg = (int)cand.size() - pos;

            if (pos > 0 && neg > 0) {
                int score = min(pos, neg);
                if (score > bestScore) {
                    bestScore = score;
                    best = b;
                }
            }
        }

        if (best == -1) break;
        visited[T ^ (1 << best)] = 1;

        int delta;
        done = processFlip(best, delta);
    }

    for (int b = 0; b < m && !done; ++b) {
        if ((T >> b) & 1) {
            int delta;
            done = processFlip(b, delta);
        }
    }

    if (done) return;

    int k = 1;
    int zeroStreak = 0;
    bool denseTried = false;

    while (k < total && !done) {
        int b = __builtin_ctz((unsigned)k);
        int delta;
        done = processFlip(b, delta);

        if (done) break;

        if (delta == 0) ++zeroStreak;
        else zeroStreak = 0;

        if (!denseTried && m >= 4 && zeroStreak >= 3 &&
            (int)cand.size() * 2 > total) {
            denseTried = true;

            for (int bb = 0; bb < m && !done; ++bb) {
                if (((T >> bb) & 1) == 0) {
                    int dd;
                    done = processFlip(bb, dd);
                }
            }

            if (!done) {
                for (int bb = 0; bb < m && !done; ++bb) {
                    if ((T >> bb) & 1) {
                        int dd;
                        done = processFlip(bb, dd);
                    }
                }
            }

            if (!done) {
                k = 1;
                zeroStreak = 0;
                continue;
            }
        }

        ++k;
    }

    while (!done) {
        for (int kk = 1; kk < total && !done; ++kk) {
            int delta;
            done = processFlip(__builtin_ctz((unsigned)kk), delta);
        }
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;
    cin >> visibleCount;

    if (visibleCount == n) return 0;

    for (int l = 1; l <= n; ++l) {
        solveRow(l);
    }

    return 0;
}

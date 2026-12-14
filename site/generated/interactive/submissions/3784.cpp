#include <bits/stdc++.h>
using namespace std;

using int64 = long long;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int64 n;
    if (!(cin >> n)) return 0;

    const int64 m = (n - 1) / 2;

    auto toPoint = [&](int64 c) -> int64 {
        c %= n;
        if (c < 0) c += n;
        return c + 1;
    };

    auto ask = [&](int64 coord) -> int64 {
        cout << "? " << toPoint(coord) << '\n' << flush;
        int64 res;
        if (!(cin >> res) || res < 0) exit(0);
        return res;
    };

    auto answerCoords = [&](int64 a, int64 b) {
        cout << "! " << toPoint(a) << ' ' << toPoint(b) << '\n' << flush;
        exit(0);
    };

    auto distCoord = [&](int64 a, int64 b) -> int64 {
        int64 d = llabs(a - b);
        return min(d, n - d);
    };

    // n = 3 is a tiny special case.
    if (n == 3) {
        int64 r = ask(0);
        if (r == 2) {
            answerCoords(1, -1);
        }
        int64 r2 = ask(1);
        if (r2 == 1) {
            answerCoords(0, 1);
        } else {
            answerCoords(0, -1);
        }
    }

    // First query at coordinate 0 (point 1).
    int64 r = ask(0);

    // Maximum possible response uniquely determines the pair {+m, -m}.
    if (r == 2 * m) {
        answerCoords(m, -m);
    }

    /*
       For small candidate shells, try to resolve everything with one more query.
       This catches many easy cases in exactly two queries.
    */
    {
        int64 Lgen = max<int64>(0, r - m);
        int64 Ugen = min<int64>(m, r / 2);

        if (Ugen >= Lgen && Ugen - Lgen <= 400) {
            vector<pair<int64, int64>> cand;

            for (int64 p = Lgen; p <= Ugen; ++p) {
                int64 q = r - p;
                if (p > m || q > m || q < 0) continue;

                if (p == q) {
                    if (p > 0) cand.push_back({p, -p});
                } else if (p == 0) {
                    cand.push_back({0, q});
                    cand.push_back({0, -q});
                } else {
                    cand.push_back({p, q});
                    cand.push_back({-p, -q});
                    cand.push_back({p, -q});
                    cand.push_back({-p, q});
                }
            }

            if (cand.size() == 1) {
                answerCoords(cand[0].first, cand[0].second);
            }

            if (cand.size() >= 2 && cand.size() <= 1600) {
                vector<int64> trials;
                int64 lim = min<int64>(m, max<int64>(200, (int64)cand.size() * 2 + 20));
                lim = min<int64>(lim, 1200);

                for (int64 t = 1; t <= lim; ++t) {
                    trials.push_back(t);
                    trials.push_back(-t);
                }
                for (int64 j = 0; j < lim; ++j) {
                    int64 t = m - j;
                    if (t >= 1) {
                        trials.push_back(t);
                        trials.push_back(-t);
                    }
                }

                int64 foundT = 0;
                for (int64 t : trials) {
                    if (t == 0 || llabs(t) > m) continue;

                    unordered_set<int64> seen;
                    seen.reserve(cand.size() * 2 + 10);
                    bool ok = true;

                    for (auto [a, b] : cand) {
                        int64 val = distCoord(t, a) + distCoord(t, b);
                        if (!seen.insert(val).second) {
                            ok = false;
                            break;
                        }
                    }

                    if (ok) {
                        foundT = t;
                        break;
                    }
                }

                if (foundT != 0) {
                    int64 got = ask(foundT);
                    for (auto [a, b] : cand) {
                        int64 val = distCoord(foundT, a) + distCoord(foundT, b);
                        if (val == got) {
                            answerCoords(a, b);
                        }
                    }
                }
            }
        }
    }

    /*
       Query the antipodal coordinate m.
       If the hidden coordinates are alpha and beta,
       then this response equals 2m - r + (# negative coordinates).
    */
    int64 r2 = ask(m);
    int64 negCount = r2 - (2 * m - r);

    if (negCount == 0) {
        // Both coordinates are nonnegative: 0 <= p < q <= m, p + q = r.
        int64 L = max<int64>(0, r - m);
        int64 U = min<int64>(m, (r - 1) / 2);

        if (L == U) {
            int64 p = L;
            answerCoords(p, r - p);
        }

        int64 t = r / 2;
        int64 got = ask(t);
        int64 p = (r - got) / 2;
        int64 q = r - p;
        answerCoords(p, q);
    } else if (negCount == 2) {
        // Both coordinates are negative: -p and -q, 0 < p < q <= m.
        int64 L = max<int64>(1, r - m);
        int64 U = min<int64>(m, (r - 1) / 2);

        if (L == U) {
            int64 p = L;
            answerCoords(-p, -(r - p));
        }

        int64 t = r / 2;
        int64 got = ask(-t);
        int64 p = (r - got) / 2;
        int64 q = r - p;
        answerCoords(-p, -q);
    } else {
        /*
           One coordinate is +p (p >= 0), the other is -(r-p).
           We have to determine p from an interval of integers.
        */
        int64 L = max<int64>(0, r - m);
        int64 U = min<int64>(m, r - 1);

        while (L < U) {
            int64 bestT = 1;
            int64 bestMaxGroup = (1LL << 62);
            int64 bestMid = -1;

            auto evaluateT = [&](int64 t) {
                if (t < 1 || t > m - 1) return;

                int64 leftCount = 0;
                int64 rightCount = 0;

                if (r <= m) {
                    // Left one value: n-r
                    // Middle distinguishes exact p
                    // Right one value: r
                    int64 w = m - r;
                    int64 leftBoundary = t - w - 1;

                    int64 leftEnd = min(U, leftBoundary);
                    if (leftEnd >= L) leftCount = leftEnd - L + 1;

                    int64 rightStart = max(L, t);
                    if (rightStart <= U) rightCount = U - rightStart + 1;
                } else {
                    // Left one value: n-r (p <= t)
                    // Middle distinguishes exact p
                    // Right one value: r (p >= t + (r-m))
                    int64 w = r - m - 1;

                    int64 leftEnd = min(U, t);
                    if (leftEnd >= L) leftCount = leftEnd - L + 1;

                    int64 rightStart = max(L, t + w + 1);
                    if (rightStart <= U) rightCount = U - rightStart + 1;
                }

                int64 midCount = (U - L + 1) - leftCount - rightCount;
                int64 score = max(leftCount, rightCount);

                if (score < bestMaxGroup ||
                    (score == bestMaxGroup && midCount > bestMid)) {
                    bestMaxGroup = score;
                    bestMid = midCount;
                    bestT = t;
                }
            };

            int64 ideal;
            if (r <= m) {
                int64 w = m - r;
                ideal = (L + U + w + 1) / 2;
            } else {
                int64 w = r - m - 1;
                ideal = (L + U - w - 1) / 2;
            }

            for (int64 d = -8; d <= 8; ++d) {
                evaluateT(ideal + d);
            }
            evaluateT(1);
            evaluateT(m - 1);
            evaluateT(L);
            evaluateT(L + 1);
            evaluateT(U);
            evaluateT(U - 1);

            if (bestMaxGroup == (1LL << 62)) {
                bestT = min<int64>(max<int64>(1, L), m - 1);
            }

            int64 got = ask(bestT);

            if (r <= m) {
                int64 w = m - r;
                int64 A = bestT - w;

                if (got == r) {
                    // p >= bestT
                    L = max(L, bestT);
                } else if (got == n - r) {
                    // p < A
                    U = min(U, A - 1);
                } else {
                    // Unique middle value: got = r + 2*(bestT - p)
                    int64 p = bestT - (got - r) / 2;
                    L = U = p;
                }
            } else {
                int64 d = r - m;

                if (got == n - r) {
                    // p <= bestT
                    U = min(U, bestT);
                } else if (got == r) {
                    // p >= bestT + d
                    L = max(L, bestT + d);
                } else {
                    // Unique middle value: got = (n-r) + 2*(p - bestT)
                    int64 p = bestT + (got - (n - r)) / 2;
                    L = U = p;
                }
            }
        }

        int64 p = L;
        int64 q = r - p;
        answerCoords(p, -q);
    }

    return 0;
}

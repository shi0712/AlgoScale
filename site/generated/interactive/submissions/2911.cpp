#include <bits/stdc++.h>
using namespace std;

struct Known {
    int m, c, r, h;
};

static int n, singletonCount;
static vector<Known> knownCuts;

static int ask(int l, int r, int k) {
    cout << "? " << l << ' ' << r << ' ' << k << endl;

    int result;
    if (!(cin >> result) || result < 0) exit(0);
    return result;
}

static int requiredSteps(int size) {
    int steps = 0;
    while ((1 << steps) < size) ++steps;
    return steps;
}

static int chooseCut(int lo, int hi) {
    int bestDepth = INT_MAX;

    for (int m = lo; m < hi; ++m) {
        bestDepth = min(bestDepth,
                        max(requiredSteps(m - lo + 1),
                            requiredSteps(hi - m)));
    }

    int center = lo + (hi - lo) / 2;
    long long bestScore = LLONG_MIN;
    int bestM = center;

    for (int m = lo; m < hi; ++m) {
        int depth = max(requiredSteps(m - lo + 1),
                        requiredSteps(hi - m));
        if (depth != bestDepth) continue;

        long long score = 0;

        if (m == 1 || m == n - 1) score += 4;

        for (const Known &cut : knownCuts) {
            if (abs(cut.m - m) == 1) {
                score += 2;
                break;
            }
        }

        score = score * 10000 - abs(m - center);

        if (score > bestScore) {
            bestScore = score;
            bestM = m;
        }
    }

    return bestM;
}

static bool validTransition(int length, int deltaC, int deltaR,
                            int crossedSingletons) {
    int positiveNumerator = length + deltaC;
    int negativeNumerator = length - deltaR;

    if ((positiveNumerator & 1) || (negativeNumerator & 1))
        return false;

    int positive = positiveNumerator / 2;
    int negative = negativeNumerator / 2;

    if (positive < 0 || positive > length ||
        negative < 0 || negative > length)
        return false;

    if (crossedSingletons < 0 ||
        crossedSingletons > positive ||
        crossedSingletons > negative)
        return false;

    return true;
}

static bool positionsCanDiffer(int m, int lo, int hi,
                               int bLo, int bHi, int a, int b) {
    if (singletonCount == 1) return true;

    int aL = a ? lo : max(lo, m + 1);
    int aR = a ? min(hi, m) : hi;
    int bL = b ? bLo : max(bLo, m + 1);
    int bR = b ? min(bHi, m) : bHi;

    if (aL > aR || bL > bR) return false;

    return !(aL == aR && bL == bR && aL == bL);
}

static void deduce(int m, int lo, int hi, int bLo, int bHi,
                   bool haveC, int observedC,
                   bool haveR, int observedR,
                   int bLow, int bHigh,
                   int &A, int &B, int &H) {
    A = B = H = -1;

    set<int> possibleA, possibleB, possibleH;
    int pairCount = (n - singletonCount) / 2;

    for (int h = 0; h <= singletonCount; ++h) {
        int pairedLeft = m - h;
        if (pairedLeft < 0 || pairedLeft > 2 * pairCount)
            continue;

        int pairedRight = 2 * pairCount - pairedLeft;
        int maxSplit = min({pairedLeft, pairedRight, pairCount});

        if (maxSplit < (pairedLeft & 1))
            continue;

        bool metricKnown = haveC || haveR;
        int currentC = 0, currentR = 0;

        if (haveC && haveR) {
            if (observedC - observedR + singletonCount != 2 * h)
                continue;
            currentC = observedC;
            currentR = observedR;
        } else if (haveC) {
            currentC = observedC;
            currentR = observedC - 2 * h + singletonCount;
        } else if (haveR) {
            currentR = observedR;
            currentC = observedR - singletonCount + 2 * h;
        }

        if (metricKnown) {
            int splitPairs = currentC - h;

            if (splitPairs != currentR - (singletonCount - h))
                continue;
            if (splitPairs < 0 || splitPairs > maxSplit)
                continue;
            if ((splitPairs & 1) != (pairedLeft & 1))
                continue;

            bool feasible = true;

            for (const Known &cut : knownCuts) {
                if (cut.m == m) continue;

                if (cut.m < m) {
                    if (!validTransition(
                            m - cut.m,
                            currentC - cut.c,
                            currentR - cut.r,
                            h - cut.h)) {
                        feasible = false;
                        break;
                    }
                } else {
                    if (!validTransition(
                            cut.m - m,
                            cut.c - currentC,
                            cut.r - currentR,
                            cut.h - h)) {
                        feasible = false;
                        break;
                    }
                }
            }

            if (!feasible) continue;
        } else {
            bool monotone = true;

            for (const Known &cut : knownCuts) {
                if ((cut.m < m && cut.h > h) ||
                    (cut.m > m && cut.h < h)) {
                    monotone = false;
                    break;
                }
            }

            if (!monotone) continue;
        }

        bool hasAssignment = false;

        for (int b = bLow; b <= bHigh; ++b) {
            int a = h - b;
            if (a < 0 || a > 1) continue;
            if (!positionsCanDiffer(m, lo, hi, bLo, bHi, a, b))
                continue;

            possibleA.insert(a);
            possibleB.insert(b);
            hasAssignment = true;
        }

        if (hasAssignment)
            possibleH.insert(h);
    }

    if (possibleA.size() == 1) A = *possibleA.begin();
    if (possibleB.size() == 1) B = *possibleB.begin();
    if (possibleH.size() == 1) H = *possibleH.begin();
}

static int askMaximumSide(int m) {
    if (m >= 2)
        return ask(1, m, n) == 2 ? 1 : 0;

    return ask(m + 1, n, n) == 2 ? 0 : 1;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;

    singletonCount = (n % 2 == 0 ? 2 : 1);

    knownCuts.push_back({0, 0, singletonCount, 0});
    knownCuts.push_back({n, singletonCount, 0, singletonCount});

    int lo = 1, hi = n;
    int bLo = 1, bHi = n;

    while (lo < hi) {
        int m = chooseCut(lo, hi);

        int bLow, bHigh;

        if (singletonCount == 1) {
            bLow = bHigh = 0;
        } else if (bHi <= m) {
            bLow = bHigh = 1;
        } else if (bLo > m) {
            bLow = bHigh = 0;
        } else {
            bLow = 0;
            bHigh = 1;
        }

        bool haveC = false, haveR = false;
        int C = 0, R = 0;

        if (m == 1) {
            C = 1;
            haveC = true;
        }
        if (m == n - 1) {
            R = 1;
            haveR = true;
        }

        int A, B, H;

        deduce(m, lo, hi, bLo, bHi,
               haveC, C, haveR, R,
               bLow, bHigh, A, B, H);

        if (A < 0) {
            if (H >= 0 && bLow < bHigh) {
                B = askMaximumSide(m);
                A = H - B;
            } else {
                bool queryC;

                if (haveC)
                    queryC = false;
                else if (haveR)
                    queryC = true;
                else
                    queryC = (2 * m >= n);

                if (queryC) {
                    C = 2 * ask(1, m, 2) - m;
                    haveC = true;
                } else {
                    R = 2 * ask(m + 1, n, 2) - (n - m);
                    haveR = true;
                }

                deduce(m, lo, hi, bLo, bHi,
                       haveC, C, haveR, R,
                       bLow, bHigh, A, B, H);

                if (A < 0) {
                    if (H >= 0 && bLow < bHigh) {
                        B = askMaximumSide(m);
                        A = H - B;
                    } else {
                        if (!haveC) {
                            C = 2 * ask(1, m, 2) - m;
                            haveC = true;
                        } else if (!haveR) {
                            R = 2 * ask(m + 1, n, 2) - (n - m);
                            haveR = true;
                        }

                        H = (C - R + singletonCount) / 2;

                        if (bLow == bHigh) {
                            B = bLow;
                            A = H - B;
                        } else if (H == 0) {
                            A = B = 0;
                        } else if (H == 2) {
                            A = B = 1;
                        } else {
                            B = askMaximumSide(m);
                            A = H - B;
                        }
                    }
                }
            }
        }

        if (A < 0 || A > 1) return 0;

        if (H >= 0 && (haveC || haveR)) {
            if (!haveC)
                C = R - singletonCount + 2 * H;
            if (!haveR)
                R = C - 2 * H + singletonCount;

            knownCuts.push_back({m, C, R, H});
        }

        if (A == 1)
            hi = m;
        else
            lo = m + 1;

        if (singletonCount == 2 && B >= 0) {
            if (B == 1)
                bHi = min(bHi, m);
            else
                bLo = max(bLo, m + 1);
        }
    }

    cout << "! " << lo << endl;
    return 0;
}

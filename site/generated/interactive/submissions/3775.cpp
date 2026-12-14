#include <bits/stdc++.h>
using namespace std;

struct Circle {
    int r;
    int cy;
};

static long double ask(int x1, int y1, int x2, int y2) {
    cout << "query " << x1 << ' ' << y1 << ' ' << x2 << ' ' << y2 << '\n';
    cout.flush();

    long double value;
    if (!(cin >> value)) exit(0);
    if (value < -0.5L) exit(0);
    return value;
}

static void giveAnswer(int x, int y, int r) {
    cout << "answer " << x << ' ' << y << ' ' << r << '\n';
    cout.flush();
    exit(0);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    // Horizontal lines y = 199, 398, ..., 99898.
    // Every possible integer center ordinate in [100, 99900] is within
    // distance at most 99 of one of these lines.
    vector<int> lines;
    lines.reserve(502);
    for (int m = 1; m <= 502; ++m) {
        lines.push_back(199 * m);
    }

    // Query lines near the middle first. This helps especially for large disks.
    sort(lines.begin(), lines.end(), [](int a, int b) {
        int da = abs(a - 50000);
        int db = abs(b - 50000);
        if (da != db) return da < db;
        return a < b;
    });

    int hitY = -1;
    long double firstLength = 0;

    for (int y : lines) {
        long double len = ask(0, y, 100000, y);
        if (len > 1e-4L) {
            hitY = y;
            firstLength = len;
            break;
        }
    }

    if (hitY == -1) return 0; // Cannot happen for a valid instance.

    // On the hit line, length = 2 * sqrt(r^2 - d^2), where both r and
    // d = |cy - hitY| are integers. Therefore (length/2)^2 is an integer.
    long double half = firstLength * 0.5L;
    long long Nll = llroundl(half * half);

    vector<Circle> circles;
    set<pair<int, int>> seenCircles;

    for (long long u = 1; u * u <= Nll; ++u) {
        if (Nll % u != 0) continue;
        long long v = Nll / u;
        if (((u + v) & 1LL) != 0) continue;

        long long rr = (u + v) / 2;
        long long dd = (v - u) / 2;

        if (rr < 100 || rr > 50000) continue;

        int r = (int)rr;
        int d = (int)dd;

        int candidatesY[2] = {hitY + d, hitY - d};
        int countY = (d == 0 ? 1 : 2);

        for (int i = 0; i < countY; ++i) {
            int cy = candidatesY[i];
            if (cy < r || cy > 100000 - r) continue;

            pair<int, int> key = {r, cy};
            if (seenCircles.insert(key).second) {
                circles.push_back({r, cy});
            }
        }
    }

    if (circles.empty()) return 0; // Cannot happen.

    // All possible x-coordinates lie in the union of [r, 100000-r].
    // These intervals are nested, so the widest one is determined by min r.
    int minR = 50001;
    for (const Circle &cir : circles) minR = min(minR, cir.r);

    int initialLo = minR;
    int initialHi = 100000 - minR;

    vector<int> possibleX;
    possibleX.reserve(max(0, initialHi - initialLo + 1));
    for (int x = initialLo; x <= initialHi; ++x) {
        possibleX.push_back(x);
    }

    const long double chordHalf = sqrtl((long double)Nll);
    const long double fullChord = 2.0L * chordHalf;
    const long double FILTER_TOL = 1e-5L;

    // Locate the chord interval along the hit horizontal line using
    // queries of the form [0, t].
    for (int iteration = 0; iteration < 60 && possibleX.size() > 1; ++iteration) {
        int lo = possibleX.front();
        int hi = possibleX.back();

        long double margin = 1e-3L;
        long long leftT = (long long)ceill((long double)hi - chordHalf + margin);
        long long rightT = (long long)floorl((long double)lo + chordHalf - margin);

        leftT = max(leftT, 1LL);
        rightT = min(rightT, 99999LL);

        int t;
        if (leftT <= rightT) {
            // Every remaining candidate gives a strictly partial overlap,
            // which reveals its x-coordinate directly from the response.
            t = (int)((leftT + rightT) / 2);
        } else {
            // Balance the "full" and "empty" outcomes.
            t = (lo + hi) / 2;
            t = max(1, min(99999, t));
        }

        long double response = ask(0, hitY, t, hitY);

        vector<int> nextX;
        vector<long double> errors(possibleX.size());
        long double minError = numeric_limits<long double>::infinity();

        for (size_t i = 0; i < possibleX.size(); ++i) {
            int cx = possibleX[i];
            long double predicted;

            if ((long double)t >= (long double)cx + chordHalf) {
                predicted = fullChord;
            } else if ((long double)t <= (long double)cx - chordHalf) {
                predicted = 0.0L;
            } else {
                predicted = (long double)t - (long double)cx + chordHalf;
            }

            long double err = fabsl(predicted - response);
            errors[i] = err;
            minError = min(minError, err);
            if (err <= FILTER_TOL) {
                nextX.push_back(cx);
            }
        }

        if (nextX.empty()) {
            // Defensive fallback for numerical boundary cases.
            for (size_t i = 0; i < possibleX.size(); ++i) {
                if (errors[i] <= minError + 1e-6L) {
                    nextX.push_back(possibleX[i]);
                }
            }
        }

        if (nextX.size() == possibleX.size() && nextX.size() > 1) {
            // Should not normally happen; force progress only if needed.
            break;
        }
        possibleX.swap(nextX);
    }

    int cx = possibleX.front();

    // Apply the horizontal containment constraint now that cx is known.
    vector<Circle> candidates;
    for (const Circle &cir : circles) {
        if (cx >= cir.r && cx <= 100000 - cir.r) {
            candidates.push_back(cir);
        }
    }

    if (candidates.empty()) return 0; // Cannot happen.
    if (candidates.size() == 1) {
        giveAnswer(cx, candidates[0].cy, candidates[0].r);
    }

    auto expectedOnHorizontal = [](const Circle &cir, int q) -> long double {
        long long dist = llabs((long long)cir.cy - (long long)q);
        if (dist >= cir.r) return 0.0L;
        long long value = (long long)cir.r * cir.r - dist * dist;
        return 2.0L * sqrtl((long double)value);
    };

    // Try to distinguish all remaining candidates with one horizontal query.
    vector<int> proposedQ;
    auto addQ = [&](int q) {
        if (0 <= q && q <= 100000) proposedQ.push_back(q);
    };

    addQ(50000);
    addQ(hitY);
    addQ(hitY - 1);
    addQ(hitY + 1);

    for (const Circle &cir : candidates) {
        for (int delta = -2; delta <= 2; ++delta) {
            addQ(cir.cy + delta);
        }
    }

    if (candidates.size() <= 50) {
        for (size_t i = 0; i < candidates.size(); ++i) {
            for (size_t j = i + 1; j < candidates.size(); ++j) {
                addQ((candidates[i].cy + candidates[j].cy) / 2);
            }
        }
    }

    sort(proposedQ.begin(), proposedQ.end());
    proposedQ.erase(unique(proposedQ.begin(), proposedQ.end()), proposedQ.end());

    int bestQ = -1;
    long double bestSeparation = -1.0L;

    for (int q : proposedQ) {
        vector<long double> values;
        values.reserve(candidates.size());
        for (const Circle &cir : candidates) {
            values.push_back(expectedOnHorizontal(cir, q));
        }
        sort(values.begin(), values.end());

        long double separation = numeric_limits<long double>::infinity();
        for (size_t i = 1; i < values.size(); ++i) {
            separation = min(separation, values[i] - values[i - 1]);
        }

        if (separation > bestSeparation) {
            bestSeparation = separation;
            bestQ = q;
        }
    }

    const long double REQUIRED_SEPARATION = 2e-5L;

    if (bestQ != -1 && bestSeparation >= REQUIRED_SEPARATION) {
        long double response = ask(0, bestQ, 100000, bestQ);

        int bestIndex = -1;
        long double bestError = numeric_limits<long double>::infinity();

        for (size_t i = 0; i < candidates.size(); ++i) {
            long double predicted = expectedOnHorizontal(candidates[i], bestQ);
            long double err = fabsl(predicted - response);
            if (err < bestError) {
                bestError = err;
                bestIndex = (int)i;
            }
        }

        if (bestIndex != -1 && bestError <= 5e-6L) {
            giveAnswer(cx, candidates[bestIndex].cy, candidates[bestIndex].r);
        }
    }

    // Robust fallback: the vertical line x = cx passes through the center,
    // so its chord length is exactly 2r.
    long double diameter = ask(cx, 0, cx, 100000);
    long long measuredR = llroundl(diameter * 0.5L);

    vector<Circle> sameR;
    for (const Circle &cir : candidates) {
        if ((long long)cir.r == measuredR) sameR.push_back(cir);
    }

    if (sameR.empty()) {
        long long bestDiff = numeric_limits<long long>::max();
        for (const Circle &cir : candidates) {
            long long diff = llabs((long long)cir.r - measuredR);
            if (diff < bestDiff) {
                bestDiff = diff;
                sameR.clear();
                sameR.push_back(cir);
            } else if (diff == bestDiff) {
                sameR.push_back(cir);
            }
        }
    }

    if (sameR.size() == 1) {
        giveAnswer(cx, sameR[0].cy, sameR[0].r);
    }

    // For equal r (and equal N), only the two mirror-image signs of
    // cy - hitY are possible. One horizontal line distinguishes them.
    int testY = sameR[0].cy;
    long double response = ask(0, testY, 100000, testY);

    int bestIndex = 0;
    long double bestError = numeric_limits<long double>::infinity();

    for (size_t i = 0; i < sameR.size(); ++i) {
        long double predicted = expectedOnHorizontal(sameR[i], testY);
        long double err = fabsl(predicted - response);
        if (err < bestError) {
            bestError = err;
            bestIndex = (int)i;
        }
    }

    giveAnswer(cx, sameR[bestIndex].cy, sameR[bestIndex].r);
    return 0;
}

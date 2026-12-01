#include <bits/stdc++.h>
using namespace std;

using int64 = long long;

static constexpr int64 BOX = 100000;

static long double query(int64 x1, int64 y1, int64 x2, int64 y2) {
    cout << "query " << x1 << ' ' << y1 << ' '
         << x2 << ' ' << y2 << '\n';
    cout.flush();

    long double result;
    if (!(cin >> result)) exit(0);
    if (result < -0.5L) exit(0);
    return result;
}

struct Candidate {
    int64 s;
    int64 radius;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    vector<int64> scanLines;

    for (int64 y = 199; y <= 49949; y += 199) {
        scanLines.push_back(y);
    }
    for (int64 y = 50051; y <= 99801; y += 199) {
        scanLines.push_back(y);
    }

    sort(scanLines.begin(), scanLines.end(), [](int64 a, int64 b) {
        int64 da = llabs(a - 50000);
        int64 db = llabs(b - 50000);
        if (da != db) return da < db;
        return a < b;
    });

    int64 hitY = -1;
    long double hitLength = 0;
    vector<int64> missedLines;

    for (int64 y : scanLines) {
        long double length = query(0, y, BOX, y);
        if (length > 1.0L) {
            hitY = y;
            hitLength = length;
            break;
        }
        missedLines.push_back(y);
    }

    if (hitY < 0) exit(0);

    int64 nearestMissBelow = 0;
    int64 nearestMissAbove = BOX;

    for (int64 y : missedLines) {
        if (y < hitY) nearestMissBelow = max(nearestMissBelow, y);
        if (y > hitY) nearestMissAbove = min(nearestMissAbove, y);
    }

    long double measuredHalf = hitLength / 2.0L;
    int64 N = llround(measuredHalf * measuredHalf);
    long double halfChord = sqrtl(static_cast<long double>(N));

    int64 maxBottomDistance = hitY - nearestMissBelow;
    int64 maxTopDistance = nearestMissAbove - hitY;

    vector<Candidate> candidates;

    for (int64 s = 1; s <= maxBottomDistance; ++s) {
        if (N % s != 0) continue;

        int64 t = N / s;
        if (t < 1 || t > maxTopDistance) continue;
        if ((s + t) & 1LL) continue;

        int64 radius = (s + t) / 2;
        if (radius < 100) continue;

        int64 centerY = hitY - s + radius;
        if (centerY - radius < 0 || centerY + radius > BOX) continue;

        candidates.push_back({s, radius});
    }

    if (candidates.empty()) exit(0);

    int64 minimumRadius = BOX;
    for (const Candidate &candidate : candidates) {
        minimumRadius = min(minimumRadius, candidate.radius);
    }

    int64 lo = minimumRadius;
    int64 hi = BOX - minimumRadius;
    int64 centerX = -1;

    constexpr long double CLASSIFY_EPS = 5e-6L;
    constexpr long double INTEGER_EPS = 1e-9L;

    auto restrictCandidates = [&]() {
        vector<Candidate> remaining;
        int64 newMinimumRadius = BOX;

        for (const Candidate &candidate : candidates) {
            int64 candidateLo = max(lo, candidate.radius);
            int64 candidateHi = min(hi, BOX - candidate.radius);

            if (candidateLo <= candidateHi) {
                remaining.push_back(candidate);
                newMinimumRadius = min(newMinimumRadius, candidate.radius);
            }
        }

        candidates.swap(remaining);
        if (candidates.empty()) exit(0);

        lo = max(lo, newMinimumRadius);
        hi = min(hi, BOX - newMinimumRadius);
        if (lo > hi) exit(0);
    };

    while (lo < hi) {
        int64 middle = (lo + hi) / 2;
        long double length = query(0, hitY, middle, hitY);

        if (length < CLASSIFY_EPS) {
            int64 newLo = static_cast<int64>(
                ceill(static_cast<long double>(middle) +
                      halfChord - INTEGER_EPS)
            );
            lo = max(lo, newLo);
        } else if (length > 2.0L * halfChord - CLASSIFY_EPS) {
            int64 newHi = static_cast<int64>(
                floorl(static_cast<long double>(middle) -
                       halfChord + INTEGER_EPS)
            );
            hi = min(hi, newHi);
        } else {
            centerX = llround(
                static_cast<long double>(middle) + halfChord - length
            );
            lo = hi = centerX;
        }

        restrictCandidates();
    }

    if (centerX < 0) centerX = lo;

    vector<Candidate> finalCandidates;
    for (const Candidate &candidate : candidates) {
        if (candidate.radius <= centerX &&
            centerX <= BOX - candidate.radius) {
            finalCandidates.push_back(candidate);
        }
    }
    candidates.swap(finalCandidates);

    if (candidates.empty()) exit(0);

    int64 bottomDistance;
    int64 radius;

    if (candidates.size() == 1) {
        bottomDistance = candidates[0].s;
        radius = candidates[0].radius;
    } else {
        long double length = query(centerX, 0, centerX, hitY);
        bottomDistance = llround(length);

        bool found = false;
        radius = -1;

        for (const Candidate &candidate : candidates) {
            if (candidate.s == bottomDistance) {
                radius = candidate.radius;
                found = true;
                break;
            }
        }

        if (!found) exit(0);
    }

    int64 centerY = hitY - bottomDistance + radius;

    cout << "answer " << centerX << ' '
         << centerY << ' ' << radius << '\n';
    cout.flush();

    return 0;
}

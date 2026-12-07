#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    auto ask = [&](int i, int j) -> int {
        cout << "? " << i << ' ' << j << '\n' << flush;
        int r;
        if (!(cin >> r) || r == -1) exit(0);
        return r;
    };

    auto answer = [&](int x, int y) -> void {
        cout << "! " << x << ' ' << y << '\n' << flush;
        int r;
        if (!(cin >> r)) exit(0);
        exit(0);
    };

    // maxDiv[v] = maximum number of divisors of any integer in [1, v].
    vector<int> divCnt(n, 0), maxDiv(n, 0);
    for (int i = 1; i < n; ++i) {
        for (int j = i; j < n; j += i) ++divCnt[j];
    }
    for (int i = 1; i < n; ++i) {
        maxDiv[i] = max(maxDiv[i - 1], divCnt[i]);
    }

    vector<int> candidates(n);
    iota(candidates.begin(), candidates.end(), 1);

    vector<char> inCandidates(n + 1, 0);
    for (int i = 1; i <= n; ++i) inCandidates[i] = 1;

    vector<int> response(n + 1, 0), queriedStamp(n + 1, 0);
    vector<int> seenStamp(n + 1, 0);

    int curStamp = 0;
    int maxValue = n - 1;
    int cheapRemovals = 0;
    const int CHEAP_LIMIT = 8;

    mt19937 rng(123456789u + n);

    while (candidates.size() > 2) {
        shuffle(candidates.begin(), candidates.end(), rng);
        int c = candidates[0];

        ++curStamp;
        int distinctCount = 0;
        bool duplicate = false;
        int maxCandidateResponse = 0;
        long long currentLcm = 1;

        auto process = [&](int j, int r, bool isCandidate) -> void {
            // With all values at most n-1, gcd > (n-1)/2 certifies
            // that one of the two positions contains zero.
            if (2 * r > n - 1) answer(c, j);

            queriedStamp[j] = curStamp;

            if (isCandidate) {
                response[j] = r;
                maxCandidateResponse = max(maxCandidateResponse, r);

                // Both endpoint values are at most maxValue.
                if (2 * r > maxValue) answer(c, j);
            }

            // If c were nonzero, every response would be at most p[c].
            if (r > maxValue) answer(c, c);

            if (seenStamp[r] != curStamp) {
                seenStamp[r] = curStamp;
                ++distinctCount;
            } else {
                // If p[c] were zero, responses would be distinct.
                duplicate = true;
            }

            long long g = gcd(currentLcm, (long long)r);
            long long multiplier = r / g;

            // If c were nonzero, the LCM of all responses would divide p[c].
            if (currentLcm > maxValue / multiplier) answer(c, c);
            currentLcm *= multiplier;

            // A nonzero p[c] has at most maxDiv[maxValue] divisors.
            if (distinctCount > maxDiv[maxValue]) answer(c, c);
        };

        auto randomOther = [&]() -> int {
            int j;
            do {
                j = 1 + (int)(rng() % n);
            } while (j == c);
            return j;
        };

        int q1 = randomOther();
        int q2;
        do {
            q2 = randomOther();
        } while (q2 == q1);

        process(q1, ask(c, q1), inCandidates[q1]);
        process(q2, ask(c, q2), inCandidates[q2]);

        // Cheaply discard centers that are certified nonzero.
        if (duplicate && cheapRemovals < CHEAP_LIMIT) {
            candidates.erase(candidates.begin());
            inCandidates[c] = 0;
            ++cheapRemovals;
            continue;
        }

        // Query every remaining possible-zero position.  If c is nonzero,
        // the zero position reveals p[c], which is the maximum response.
        for (int k = 1; k < (int)candidates.size(); ++k) {
            int j = candidates[k];
            if (queriedStamp[j] == curStamp) continue;
            process(j, ask(c, j), true);
        }

        // If no repetition occurred yet, use known-nonzero positions as
        // additional probes.  A nonzero center must repeat within maxDiv+1
        // distinct responses; otherwise the LCM/divisor tests certify zero.
        if (!duplicate) {
            for (int j = 1; j <= n; ++j) {
                if (j == c || inCandidates[j] ||
                    queriedStamp[j] == curStamp) {
                    continue;
                }
                process(j, ask(c, j), false);
                if (duplicate) break;
            }
        }

        // All positions have been queried without a repetition, so c is zero.
        if (!duplicate) answer(c, c);

        int value = maxCandidateResponse;

        if (value == 1) {
            // c contains 1; it is nonzero but gives no useful scaling.
            candidates.erase(candidates.begin());
            inCandidates[c] = 0;
            cheapRemovals = 0;
            continue;
        }

        // Every remaining candidate has a value divisible by p[c].
        vector<int> nextCandidates;
        nextCandidates.reserve(candidates.size());

        for (int k = 1; k < (int)candidates.size(); ++k) {
            int j = candidates[k];
            if (response[j] == value) nextCandidates.push_back(j);
        }

        for (int j : candidates) inCandidates[j] = 0;
        for (int j : nextCandidates) inCandidates[j] = 1;

        candidates.swap(nextCandidates);
        maxValue = (maxValue / value) * value;
        cheapRemovals = 0;
    }

    if (candidates.size() == 1) {
        answer(candidates[0], candidates[0]);
    } else {
        answer(candidates[0], candidates[1]);
    }

    return 0;
}

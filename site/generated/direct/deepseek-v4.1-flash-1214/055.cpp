#include <bits/stdc++.h>
using namespace std;

static constexpr int NEG = -1000000000;

static inline void mergeState(int &bv, int &bmn, int &bmx,
                              int v, int mn, int mx) {
    if (v <= NEG) return;
    if (v > bv) {
        bv = v;
        bmn = mn;
        bmx = mx;
    } else if (v == bv) {
        bmn = min(bmn, mn);
        bmx = max(bmx, mx);
    }
}

struct Result {
    int value;
    int minCnt;
    int maxCnt;
};

long long solveCase(const string &s, int K) {
    const int n = (int)s.size();
    const int SZ = 3 * n;

    // Slot (l, L) has index l*3 + (L-3), for L in {3,4,5}.
    // target[idx] = required target letter (0..25), or -1 if no candidate.
    // flags bit 0: left boundary also has the target letter -> must be deleted first
    // flags bit 1: right boundary also has the target letter -> must be deleted first
    vector<signed char> target(SZ, -1);
    vector<unsigned char> flags(SZ, 0);

    // Generate all valid operation blocks.
    for (int l = 0; l < n; ++l) {
        for (int L = 3; L <= 5; ++L) {
            if (l + L > n) break;

            char first = s[l];
            int occ = 0;
            for (int j = 0; j < L; ++j) {
                if (s[l + j] == first) ++occ;
            }

            char tc;
            int oddPos = -1;

            if (occ == L - 1) {
                tc = first;
                for (int j = 0; j < L; ++j) {
                    if (s[l + j] != tc) {
                        oddPos = j;
                        break;
                    }
                }
            } else if (occ == 1) {
                tc = s[l + 1];
                bool ok = true;
                for (int j = 1; j < L; ++j) {
                    if (s[l + j] != tc) {
                        ok = false;
                        break;
                    }
                }
                if (!ok) continue;
                oddPos = 0;
            } else {
                continue;
            }

            int leftCount = oddPos;
            int rightCount = L - 1 - oddPos;
            if (leftCount > 2 || rightCount > 2) continue;

            int idx = l * 3 + (L - 3);
            target[idx] = (signed char)(tc - 'a');

            unsigned char f = 0;
            if (l > 0 && s[l - 1] == tc) f |= 1;
            if (l + L < n && s[l + L] == tc) f |= 2;
            flags[idx] = f;
        }
    }

    vector<int> dpVal(SZ, NEG);
    vector<int> dpMin(SZ), dpMax(SZ);

    auto runDP = [&](int lambda) -> Result {
        fill(dpVal.begin(), dpVal.end(), NEG);

        int globalVal = 0;
        int globalMin = 0;
        int globalMax = 0;

        // Best state among right-safe blocks ending no later than l-2.
        int gapVal = NEG, gapMin = 0, gapMax = 0;

        for (int l = 0; l < n; ++l) {
            // Add candidates ending exactly at l-2 to the gap prefix.
            int endPos = l - 2;
            if (endPos >= 0) {
                for (int Lp = 3; Lp <= 5; ++Lp) {
                    int sp = endPos - Lp + 1;
                    if (sp < 0) continue;
                    int ai = sp * 3 + (Lp - 3);
                    if (target[ai] < 0) continue;
                    if (flags[ai] & 2) continue; // not right-safe
                    if (dpVal[ai] <= NEG) continue;
                    mergeState(gapVal, gapMin, gapMax,
                               dpVal[ai], dpMin[ai], dpMax[ai]);
                }
            }

            for (int L = 3; L <= 5; ++L) {
                if (l + L > n) break;

                int idx = l * 3 + (L - 3);
                if (target[idx] < 0) continue;

                bool leftDep = (flags[idx] & 1) != 0;

                int bestPrevVal = NEG;
                int bestPrevMin = 0, bestPrevMax = 0;

                // Start a new sequence here.
                if (l == 0 || !leftDep) {
                    mergeState(bestPrevVal, bestPrevMin, bestPrevMax, 0, 0, 0);
                }

                // Previous selected block separated by at least one undeleted char.
                if (!leftDep && gapVal > NEG) {
                    mergeState(bestPrevVal, bestPrevMin, bestPrevMax,
                               gapVal, gapMin, gapMax);
                }

                // Previous selected block ends exactly at l-1.
                for (int Lp = 3; Lp <= 5; ++Lp) {
                    int sp = l - Lp;
                    if (sp < 0) continue;
                    int ai = sp * 3 + (Lp - 3);
                    if (target[ai] < 0) continue;
                    if (dpVal[ai] <= NEG) continue;

                    bool prevRightDep = (flags[ai] & 2) != 0;

                    // Mutual dependency creates a cycle and is impossible.
                    if (leftDep && prevRightDep) continue;

                    mergeState(bestPrevVal, bestPrevMin, bestPrevMax,
                               dpVal[ai], dpMin[ai], dpMax[ai]);
                }

                if (bestPrevVal <= NEG) continue;

                dpVal[idx] = bestPrevVal + (L - lambda);
                dpMin[idx] = bestPrevMin + 1;
                dpMax[idx] = bestPrevMax + 1;

                // Can this sequence end here?
                if (!(flags[idx] & 2)) {
                    mergeState(globalVal, globalMin, globalMax,
                               dpVal[idx], dpMin[idx], dpMax[idx]);
                }
            }
        }

        return {globalVal, globalMin, globalMax};
    };

    Result cache[6];
    bool done[6] = {};

    auto getResult = [&](int lambda) -> Result {
        if (!done[lambda]) {
            cache[lambda] = runDP(lambda);
            done[lambda] = true;
        }
        return cache[lambda];
    };

    // lambda = 0: maximize coverage without operation penalty.
    Result r0 = getResult(0);
    if (r0.minCnt <= K) {
        return r0.value;
    }

    // Slopes are integers in [0,5]. Find the largest penalty lambda
    // for which an optimal adjusted solution can still use >= K operations.
    int lo = 1, hi = 5;
    int chosen = 0;

    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        Result r = getResult(mid);
        if (r.maxCnt >= K) {
            chosen = mid;
            lo = mid + 1;
        } else {
            hi = mid - 1;
        }
    }

    Result rc = getResult(chosen);
    return (long long)rc.value + (long long)chosen * K;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int T;
    cin >> T;

    while (T--) {
        string S;
        int K;
        cin >> S >> K;
        cout << solveCase(S, K) << '\n';
    }

    return 0;
}

#include <bits/stdc++.h>
using namespace std;

using int64 = long long;
using u64 = unsigned long long;

class Solver {
    int64 N, x0, y0;
    int64 upperM;
    unordered_map<u64, bool> cache;

    u64 keyOf(int64 x, int64 y) const {
        return (static_cast<u64>(x) << 32) | static_cast<uint32_t>(y);
    }

    bool queryXY(int64 x, int64 y) {
        if (x < 1 || x > N || y < 1 || y > N) return false;

        u64 key = keyOf(x, y);
        auto it = cache.find(key);
        if (it != cache.end()) return it->second;

        cout << "? " << x << " " << y << '\n';
        cout.flush();

        string s;
        if (!(cin >> s)) exit(0);
        if (s == "-1") exit(0);

        bool ans = (s == "true");
        cache.emplace(key, ans);
        return ans;
    }

    bool queryOffset(bool xAxis, int dir, int64 dist) {
        if (xAxis) return queryXY(x0 + static_cast<int64>(dir) * dist, y0);
        return queryXY(x0, y0 + static_cast<int64>(dir) * dist);
    }

    int64 edgeCap(bool xAxis, int dir) const {
        int64 c = xAxis ? x0 : y0;
        if (dir > 0) return N - c + 1;
        return c;
    }

    // Finds the first false distance in the given direction.
    // No parity restriction is used.
    int64 findFirstFalse(bool xAxis, int dir) {
        int64 cap = min(upperM, edgeCap(xAxis, dir));

        int64 lo = 0;
        int64 step = 1;
        int64 hi;

        while (true) {
            if (step >= cap) {
                hi = cap;
                break;
            }

            bool val = queryOffset(xAxis, dir, step);
            if (!val) {
                hi = step;
                break;
            }

            lo = step;
            step *= 2;
        }

        while (hi - lo > 1) {
            int64 mid = lo + (hi - lo) / 2;
            bool val = queryOffset(xAxis, dir, mid);
            if (val) lo = mid;
            else hi = mid;
        }

        return hi;
    }

    // Finds the first false distance, knowing it is > loTrue and <= hiFalse,
    // and knowing its parity must equal 'parity'. All distances from hiFalse
    // down to the answer lie in the same false interval.
    int64 findWithParity(bool xAxis, int dir, int64 loTrue,
                         int64 hiFalse, int parity) {
        int64 first = loTrue + 1;
        if ((first & 1LL) != parity) ++first;

        int64 count = (hiFalse - first) / 2 + 1;

        int64 loIdx = -1;
        int64 hiIdx = count - 1; // guaranteed false

        while (hiIdx - loIdx > 1) {
            int64 midIdx = loIdx + (hiIdx - loIdx) / 2;
            int64 dist = first + 2 * midIdx;

            bool val = queryOffset(xAxis, dir, dist);
            if (val) loIdx = midIdx;
            else hiIdx = midIdx;
        }

        return first + 2 * hiIdx;
    }

    // Finds the first false distance on the opposite side, exploiting that
    // M is odd, hence both horizontal boundary distances have the same parity.
    int64 findOppositeBoundary(bool xAxis, int dir, int64 knownDistance) {
        int64 cap = min(upperM, edgeCap(xAxis, dir));
        int parity = static_cast<int>(knownDistance & 1LL);

        int64 loTrue = 0;
        int64 hiFalse;

        if (knownDistance >= cap) {
            hiFalse = cap;
        } else {
            bool val = queryOffset(xAxis, dir, knownDistance);
            if (!val) {
                hiFalse = knownDistance;
            } else {
                loTrue = knownDistance;
                int64 step = knownDistance * 2;

                while (true) {
                    if (step >= cap) {
                        hiFalse = cap;
                        break;
                    }

                    bool v = queryOffset(xAxis, dir, step);
                    if (!v) {
                        hiFalse = step;
                        break;
                    }

                    loTrue = step;
                    step *= 2;
                }
            }
        }

        return findWithParity(xAxis, dir, loTrue, hiFalse, parity);
    }

    // With M known, finds the first false distance in the better y direction.
    // Returns {distance, direction}.
    pair<int64, int> findVerticalBoundary(int64 M) {
        int64 upCap = min(M, edgeCap(false, +1));
        int64 downCap = min(M, edgeCap(false, -1));

        int dir;
        int64 hi;

        if (downCap <= upCap) {
            dir = -1;
            hi = downCap;
        } else {
            dir = +1;
            hi = upCap;
        }

        int64 lo = 0;
        while (hi - lo > 1) {
            int64 mid = lo + (hi - lo) / 2;
            bool val = queryOffset(false, dir, mid);
            if (val) lo = mid;
            else hi = mid;
        }

        return {hi, dir};
    }

public:
    void run() {
        cin >> N >> x0 >> y0;

        upperM = N / 5;
        if ((upperM & 1LL) == 0) --upperM;

        // First horizontal direction: choose one with the tighter known cap.
        int64 leftCap = min(upperM, edgeCap(true, -1));
        int64 rightCap = min(upperM, edgeCap(true, +1));
        int firstDir = (leftCap <= rightCap ? -1 : +1);

        int64 d1 = findFirstFalse(true, firstDir);
        int64 d2 = findOppositeBoundary(true, -firstDir, d1);

        int64 dLeft, dRight;
        if (firstDir < 0) {
            dLeft = d1;
            dRight = d2;
        } else {
            dRight = d1;
            dLeft = d2;
        }

        int64 M = dLeft + dRight - 1;

        // Find one vertical boundary now that M is known.
        auto [dVert, vertDir] = findVerticalBoundary(M);

        // Coordinates of the lower-left cell of the current M x M block.
        int64 currentBlockLeftX = x0 - dLeft + 1;
        int64 currentBlockBottomY;

        if (vertDir < 0) {
            // dVert is the first false distance downward.
            currentBlockBottomY = y0 - dVert + 1;
        } else {
            // dVert is the first false distance upward.
            currentBlockBottomY = y0 + dVert - M;
        }

        vector<pair<int, int>> candidates;
        int64 maxBoardLeft = N - 5 * M + 1;

        for (int jx = 0; jx <= 4; ++jx) {
            int64 boardLeftX = currentBlockLeftX - static_cast<int64>(jx) * M;
            if (boardLeftX < 1 || boardLeftX > maxBoardLeft) continue;

            for (int jy = 0; jy <= 4; ++jy) {
                if (((jx + jy) & 1) != 0) continue;

                int64 boardBottomY =
                    currentBlockBottomY - static_cast<int64>(jy) * M;
                if (boardBottomY < 1 || boardBottomY > maxBoardLeft) continue;

                candidates.emplace_back(jx, jy);
            }
        }

        // Determine the current block indices inside the 5 x 5 board.
        int chosen = 0;
        int n = static_cast<int>(candidates.size());

        if (n > 1) {
            int fullMask = (1 << n) - 1;

            struct QueryOption {
                int mask;
                int64 qx, qy;
            };

            vector<QueryOption> options;
            unordered_set<int> seenMasks;

            for (int kx = -4; kx <= 4; ++kx) {
                for (int ky = -4; ky <= 4; ++ky) {
                    if (kx == 0 && ky == 0) continue;
                    if ((kx + ky) % 2 != 0) continue;

                    int64 qx = x0 + static_cast<int64>(kx) * M;
                    int64 qy = y0 + static_cast<int64>(ky) * M;
                    if (qx < 1 || qx > N || qy < 1 || qy > N) continue;

                    int mask = 0;
                    for (int i = 0; i < n; ++i) {
                        int tx = candidates[i].first + kx;
                        int ty = candidates[i].second + ky;
                        if (0 <= tx && tx <= 4 && 0 <= ty && ty <= 4) {
                            mask |= (1 << i);
                        }
                    }

                    if (mask == 0 || mask == fullMask) continue;
                    if (!seenMasks.insert(mask).second) continue;

                    options.push_back({mask, qx, qy});
                }
            }

            vector<int> memo(1 << n, -1);
            function<int(int)> dp = [&](int mask) -> int {
                if (__builtin_popcount(static_cast<unsigned>(mask)) <= 1) {
                    return 0;
                }

                int &res = memo[mask];
                if (res != -1) return res;

                res = 1000000;
                for (const auto &op : options) {
                    int a = mask & op.mask;
                    int b = mask & (~op.mask);
                    if (a == 0 || b == 0) continue;

                    int worst = 1 + max(dp(a), dp(b));
                    res = min(res, worst);
                }
                return res;
            };

            int state = fullMask;
            dp(state);

            while (__builtin_popcount(static_cast<unsigned>(state)) > 1) {
                int bestValue = 1000000;
                const QueryOption *bestOption = nullptr;

                for (const auto &op : options) {
                    int a = state & op.mask;
                    int b = state & (~op.mask);
                    if (a == 0 || b == 0) continue;

                    int value = 1 + max(dp(a), dp(b));
                    if (value < bestValue) {
                        bestValue = value;
                        bestOption = &op;
                    }
                }

                bool ans = queryXY(bestOption->qx, bestOption->qy);
                if (ans) state &= bestOption->mask;
                else state &= (~bestOption->mask);
            }

            chosen = __builtin_ctz(static_cast<unsigned>(state));
        }

        int jx = candidates[chosen].first;
        int jy = candidates[chosen].second;

        int64 boardLeftX = currentBlockLeftX - static_cast<int64>(jx) * M;
        int64 boardBottomY =
            currentBlockBottomY - static_cast<int64>(jy) * M;

        int64 offset = (5 * M - 1) / 2;
        int64 centerX = boardLeftX + offset;
        int64 centerY = boardBottomY + offset;

        cout << "! " << centerX << ' ' << centerY << '\n';
        cout.flush();
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    Solver solver;
    solver.run();
    return 0;
}

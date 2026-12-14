#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, vis;
    if (!(cin >> n >> vis)) return 0;

    if (vis == n) return 0;

    int L = 1, R = n;

    auto doFlip = [&](int i, int j) -> bool {
        cout << i << ' ' << j << '\n' << flush;
        int res;
        if (!(cin >> res)) exit(0);
        if (res == -1) exit(0);
        vis = res;
        return res == n;
    };

    // 0: position was not visible (state restored)
    // 1: all barriers containing position are now inactive
    // 2: all cells are visible, terminate
    auto probeVisible = [&](int pos) -> int {
        int old = vis;
        if (doFlip(pos, pos)) return 2;
        int delta = vis - old;

        if (delta == -1) {
            // The cell was visible; undo the singleton barrier.
            if (doFlip(pos, pos)) return 2;
            return 1;
        }
        if (delta == 1) {
            // The singleton was the only barrier covering this cell.
            // It has just been removed, so the cell is now clear.
            return 1;
        }

        // delta == 0: still covered; restore the previous state.
        if (doFlip(pos, pos)) return 2;
        return 0;
    };

    while (true) {
        if (vis == n) return 0;
        if (L > R) return 0;

        int len = R - L + 1;
        int baseVisible = n - len;

        bool clearedEndpoint = false;

        if (vis > baseVisible) {
            int st = probeVisible(R);
            if (st == 2) return 0;
            if (st == 1) {
                --R;
                continue;
            }

            if (L != R) {
                st = probeVisible(L);
                if (st == 2) return 0;
                if (st == 1) {
                    ++L;
                    continue;
                }
            }
        }

        // Clear all intervals containing R.
        // Coordinate 0 is [L,R], coordinate len-1 is [R,R].
        vector<int> unknown(len);
        iota(unknown.begin(), unknown.end(), 0);

        bool stageDone = false;

        while (!stageDone) {
            if (unknown.empty()) {
                stageDone = true;
                break;
            }

            int d = (int)unknown.size();
            int limit = 1 << d;
            bool eliminated = false;

            // Gray-code traversal over the currently unknown barriers.
            for (int t = 1; t < limit; ++t) {
                int bitIndex = __builtin_ctz((unsigned)t);
                int coord = unknown[bitIndex];
                int left = L + coord;

                int old = vis;
                if (doFlip(left, R)) return 0;
                int delta = vis - old;

                if (delta > 0) {
                    // The barrier was active and is now inactive.
                    unknown.erase(unknown.begin() + bitIndex);

                    if (unknown.empty()) {
                        stageDone = true;
                        eliminated = true;
                        break;
                    }

                    int st = probeVisible(R);
                    if (st == 2) return 0;
                    if (st == 1) {
                        stageDone = true;
                    }

                    eliminated = true;
                    break;
                } else if (delta < 0) {
                    // The barrier was inactive; undo the accidental activation.
                    if (doFlip(left, R)) return 0;

                    unknown.erase(unknown.begin() + bitIndex);
                    if (unknown.empty()) {
                        stageDone = true;
                    }

                    eliminated = true;
                    break;
                }
                // delta == 0: parity changed, but visibility is unchanged.
            }

            if (!eliminated && !stageDone) {
                // This point should only be reachable if the target state was
                // already present; verify it defensively.
                int st = probeVisible(R);
                if (st == 2) return 0;
                if (st == 1) stageDone = true;
            }
        }

        --R;
    }
}

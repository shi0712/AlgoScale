#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int rx, ry;
    if (!(cin >> rx >> ry)) return 0;

    const int LIMIT = 1000;
    static unsigned char black[LIMIT + 2][LIMIT + 2];
    memset(black, 0, sizeof(black));

    int K = 50;
    int lastDx = 0, lastDy = 0;
    bool squeezing = false;

    auto isBlack = [&](int x, int y) -> bool {
        return x >= 1 && x <= LIMIT && y >= 1 && y <= LIMIT && black[x][y];
    };

    auto markCell = [&](int x, int y) {
        black[x][y] = 1;
        cout << x << ' ' << y << '\n';
        cout.flush();
    };

    while (true) {
        // If the robot stepped onto the artificial boundary while it was white,
        // enlarge the working box and try again.
        if (rx >= K || ry >= K) {
            if (K < LIMIT) {
                int need = max(rx, ry) + 40;
                int nk = max(K * 2, need);
                K = min(LIMIT, nk);
                squeezing = false;
            }
        }

        // Check whether the current outer top/right boundary is complete.
        bool colFull = true, rowFull = true;
        for (int y = 1; y <= K; ++y) {
            if (!isBlack(K, y)) {
                colFull = false;
                break;
            }
        }
        for (int x = 1; x <= K; ++x) {
            if (!isBlack(x, K)) {
                rowFull = false;
                break;
            }
        }

        if (colFull && rowFull) squeezing = true;

        int mx = -1, my = -1;

        if (squeezing) {
            // The robot is permanently inside [1,K-1]^2.
            // Fill horizontal rows from top to bottom.
            for (int y = K - 1; y >= 1 && mx == -1; --y) {
                for (int x = 1; x <= K - 1; ++x) {
                    if (!isBlack(x, y)) {
                        mx = x;
                        my = y;
                        break;
                    }
                }
            }
            if (mx == -1) {
                // Everything is black; any valid mark will do.
                mx = 1;
                my = 1;
            }
        } else {
            int dx = K - rx;
            int dy = K - ry;

            auto firstUnblocked = [&](const vector<pair<int,int>>& v) -> pair<int,int> {
                for (auto [x, y] : v) {
                    if (x < 1 || x > LIMIT || y < 1 || y > LIMIT) continue;
                    if (!isBlack(x, y)) return {x, y};
                }
                return {-1, -1};
            };

            // Near the top-right corner, defend both boundaries together.
            if (max(dx, dy) <= 12) {
                vector<pair<int,int>> cand;

                // Immediate right-boundary escapes.
                if (dx <= 2) {
                    for (int t = -2; t <= 2; ++t)
                        cand.push_back({K, ry + t});
                }
                // Immediate top-boundary escapes.
                if (dy <= 2) {
                    for (int t = -2; t <= 2; ++t)
                        cand.push_back({rx + t, K});
                }

                // Corner neighborhood on both boundaries.
                for (int y = max(1, K - 8); y <= K; ++y)
                    cand.push_back({K, y});
                for (int x = max(1, K - 8); x <= K; ++x)
                    cand.push_back({x, K});

                auto p = firstUnblocked(cand);
                if (p.first != -1) {
                    mx = p.first;
                    my = p.second;
                }
            }

            if (mx == -1) {
                bool defendRight;
                if (dx != dy) defendRight = (dx < dy);
                else defendRight = ((rx + ry) & 1);

                vector<pair<int,int>> cand;

                if (defendRight) {
                    int target;
                    if (lastDy > 0) {
                        target = ry + dx;
                    } else {
                        target = ry;
                    }
                    target = max(1, min(K, target));

                    // Primary predicted crossing cell.
                    cand.push_back({K, target});

                    // Nearby crossing possibilities.
                    for (int t = 1; t <= 2; ++t) {
                        cand.push_back({K, target - t});
                        cand.push_back({K, target + t});
                    }
                    for (int t = -2; t <= 2; ++t)
                        cand.push_back({K, ry + t});

                    // Build the corner as spare moves appear.
                    for (int y = max(1, K - 8); y <= K; ++y)
                        cand.push_back({K, y});
                    for (int x = max(1, K - 8); x <= K; ++x)
                        cand.push_back({x, K});
                } else {
                    int target;
                    if (lastDx > 0) {
                        target = rx + dy;
                    } else {
                        target = rx;
                    }
                    target = max(1, min(K, target));

                    // Primary predicted crossing cell.
                    cand.push_back({target, K});

                    // Nearby crossing possibilities.
                    for (int t = 1; t <= 2; ++t) {
                        cand.push_back({target - t, K});
                        cand.push_back({target + t, K});
                    }
                    for (int t = -2; t <= 2; ++t)
                        cand.push_back({rx + t, K});

                    // Build the corner as spare moves appear.
                    for (int x = max(1, K - 8); x <= K; ++x)
                        cand.push_back({x, K});
                    for (int y = max(1, K - 8); y <= K; ++y)
                        cand.push_back({K, y});
                }

                auto p = firstUnblocked(cand);
                if (p.first != -1) {
                    mx = p.first;
                    my = p.second;
                }
            }

            // Otherwise strengthen the outer box.
            if (mx == -1) {
                vector<pair<int,int>> cand;
                if ((rx + ry) & 1) {
                    for (int y = 1; y <= K; ++y) cand.push_back({K, y});
                    for (int x = 1; x <= K; ++x) cand.push_back({x, K});
                } else {
                    for (int x = 1; x <= K; ++x) cand.push_back({x, K});
                    for (int y = 1; y <= K; ++y) cand.push_back({K, y});
                }

                auto p = firstUnblocked(cand);
                if (p.first != -1) {
                    mx = p.first;
                    my = p.second;
                }
            }

            // Last-resort fallback: find any white cell within the usable area.
            if (mx == -1) {
                for (int s = 0; s <= 2000 && mx == -1; ++s) {
                    for (int x = 1; x <= LIMIT; ++x) {
                        int y = s - x + 1;
                        if (y < 1 || y > LIMIT) continue;
                        if (!black[x][y]) {
                            mx = x;
                            my = y;
                            break;
                        }
                    }
                }
                if (mx == -1) {
                    mx = 1;
                    my = 1;
                }
            }
        }

        mx = max(1, min(LIMIT, mx));
        my = max(1, min(LIMIT, my));

        markCell(mx, my);

        int nx, ny;
        if (!(cin >> nx >> ny)) return 0;
        if (nx == 0 && ny == 0) return 0;

        lastDx = nx - rx;
        lastDy = ny - ry;
        rx = nx;
        ry = ny;
    }
}

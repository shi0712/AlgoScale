#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    int x, y;
    if (!(cin >> x >> y)) return 0;
    if (x == 0 && y == 0) return 0;

    // We will build an L-shaped barrier at x=1000 and y=1000.
    // Use just-in-time construction: always paint the cell on the barrier
    // that is directly in front of the robot's current position.
    // We maintain the set of black cells to avoid repainting.
    vector<vector<bool>> black(1001, vector<bool>(1001, false));
    // Start by sealing the corner and the ends.
    auto paint = [&](int a, int b) {
        if (a >= 1 && a <= 1000 && b >= 1 && b <= 1000) {
            black[a][b] = true;
            cout << a << ' ' << b << '\n';
            cout.flush();
        }
    };

    paint(1000, 1000); // corner
    paint(1, 1000);    // left end of top wall
    paint(1000, 1);    // bottom end of right wall

    int prev_x = x, prev_y = y;
    int top_ptr = 2;   // next top wall cell to paint from left to right (x=2..999)
    int right_ptr = 2; // next right wall cell to paint from bottom to top (y=2..999)
    bool top_done = false, right_done = false;

    while (true) {
        if (x == 0 && y == 0) break;

        // If robot reaches the corner or walls, we are in endgame.
        // For simplicity, we just continue the barrier construction.
        // The robot should never reach x=1000 or y=1000 if walls are maintained.

        int chosen_x = -1, chosen_y = -1;

        // Just-in-time: if robot moved up, paint top wall at its current x.
        // If moved right, paint right wall at its current y.
        // If moved diagonally, we alternate; here we prioritize the wall that is less complete.
        bool moved_up = (y > prev_y);
        bool moved_right = (x > prev_x);

        if (moved_up && !black[x][1000]) {
            chosen_x = x; chosen_y = 1000;
        } else if (moved_right && !black[1000][y]) {
            chosen_x = 1000; chosen_y = y;
        } else {
            // No immediate threat, continue building walls sequentially from the ends inward.
            if (!top_done) {
                while (top_ptr <= 999 && black[top_ptr][1000]) top_ptr++;
                if (top_ptr <= 999) {
                    chosen_x = top_ptr; chosen_y = 1000;
                } else {
                    top_done = true;
                }
            }
            if (chosen_x == -1 && !right_done) {
                while (right_ptr <= 999 && black[1000][right_ptr]) right_ptr++;
                if (right_ptr <= 999) {
                    chosen_x = 1000; chosen_y = right_ptr;
                } else {
                    right_done = true;
                }
            }
            // If both walls are complete, we can start shrinking the barrier.
            // For simplicity, once complete, we just keep painting the corner again (should not happen).
            if (chosen_x == -1) {
                // All barrier cells painted. Robot is confined to 1..999.
                // We could now start an inner barrier, but for this solution
                // we just paint (1000,1000) repeatedly (already black) to satisfy protocol.
                // In practice, the robot will explode before this happens.
                chosen_x = 1000; chosen_y = 1000;
            }
        }

        paint(chosen_x, chosen_y);

        prev_x = x; prev_y = y;
        if (!(cin >> x >> y)) break;
    }
    return 0;
}

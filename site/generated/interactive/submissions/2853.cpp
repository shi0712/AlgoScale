#include <bits/stdc++.h>
using namespace std;

bool beats(char my, char ai) {
    return (my == 'R' && ai == 'S') ||
           (my == 'S' && ai == 'P') ||
           (my == 'P' && ai == 'R');
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    // The six deterministic strategies: all cyclic permutations of R, P, S.
    const vector<array<char, 3>> cycles = {
        {'R','P','S'},
        {'R','S','P'},
        {'P','R','S'},
        {'P','S','R'},
        {'S','R','P'},
        {'S','P','R'}
    };

    const int INF = 1000;
    // dp[mask][phase][streak] = minimum worst-case additional rounds to achieve 10 consecutive wins.
    int dp[64][3][11];
    char best_move[64][3][11];

    // Initialize DP table.
    for (int mask = 0; mask < 64; ++mask) {
        for (int phase = 0; phase < 3; ++phase) {
            for (int streak = 0; streak <= 10; ++streak) {
                dp[mask][phase][streak] = (streak == 10) ? 0 : INF;
                best_move[mask][phase][streak] = 'R';
            }
        }
    }

    // Value iteration to solve the minimax problem.
    for (int iter = 0; iter < 200; ++iter) {
        bool changed = false;
        for (int mask = 1; mask < 64; ++mask) {
            for (int phase = 0; phase < 3; ++phase) {
                for (int streak = 0; streak < 10; ++streak) {
                    int best = INF;
                    for (char m : {'R', 'P', 'S'}) {
                        int win_mask = 0, lose_mask = 0;
                        for (int s = 0; s < 6; ++s) {
                            if (mask & (1 << s)) {
                                char ai = cycles[s][phase];
                                if (beats(m, ai)) win_mask |= (1 << s);
                                else lose_mask |= (1 << s);
                            }
                        }
                        int worst = 0;
                        if (win_mask)  worst = max(worst, 1 + dp[win_mask][(phase + 1) % 3][streak + 1]);
                        if (lose_mask) worst = max(worst, 1 + dp[lose_mask][(phase + 1) % 3][0]);
                        if (worst < best) best = worst;
                    }
                    if (best < dp[mask][phase][streak]) {
                        dp[mask][phase][streak] = best;
                        changed = true;
                    }
                }
            }
        }
        if (!changed) break;
    }

    // Extract the optimal move for each state using the converged DP values.
    for (int mask = 1; mask < 64; ++mask) {
        for (int phase = 0; phase < 3; ++phase) {
            for (int streak = 0; streak < 10; ++streak) {
                int best = INF;
                char best_m = 'R';
                for (char m : {'R', 'P', 'S'}) {
                    int win_mask = 0, lose_mask = 0;
                    for (int s = 0; s < 6; ++s) {
                        if (mask & (1 << s)) {
                            char ai = cycles[s][phase];
                            if (beats(m, ai)) win_mask |= (1 << s);
                            else lose_mask |= (1 << s);
                        }
                    }
                    int worst = 0;
                    if (win_mask)  worst = max(worst, 1 + dp[win_mask][(phase + 1) % 3][streak + 1]);
                    if (lose_mask) worst = max(worst, 1 + dp[lose_mask][(phase + 1) % 3][0]);
                    if (worst < best) {
                        best = worst;
                        best_m = m;
                    }
                }
                best_move[mask][phase][streak] = best_m;
            }
        }
    }

    // Interactive play.
    int mask = (1 << 6) - 1;   // all six strategies possible initially
    int phase = 0;             // round 1 corresponds to phase 0
    int streak = 0;

    while (streak < 10) {
        char move = best_move[mask][phase][streak];
        cout << move << '\n' << flush;

        string res;
        if (!(cin >> res)) break;   // EOF or judge closed stream
        bool win = (res == "player");

        // Update the set of possible strategies based on the outcome.
        int new_mask = 0;
        for (int s = 0; s < 6; ++s) {
            if (mask & (1 << s)) {
                char ai = cycles[s][phase];
                if (beats(move, ai) == win) {
                    new_mask |= (1 << s);
                }
            }
        }
        mask = new_mask;

        if (win) ++streak;
        else streak = 0;

        phase = (phase + 1) % 3;
    }

    return 0;
}

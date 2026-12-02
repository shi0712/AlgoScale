#include <bits/stdc++.h>
using namespace std;

struct Trans {
    int winMask;
    int loseMask;
};

static int stdY(int h, int prev) {
    if (h < 3) return h;
    if (prev == 3) return 0;          // first move of a reactive strategy
    if (h == 3) return (prev + 1) % 3; // beats our last move
    if (h == 4) return (prev + 2) % 3; // loses to our last move
    return prev;                        // copies our last move
}

static int extY(int h, int prev) {
    if (h < 3) return h;
    int t = (h - 3) / 3;
    int first = (h - 3) % 3;
    if (prev == 3) return first;
    if (t == 0) return (prev + 1) % 3;
    if (t == 1) return (prev + 2) % 3;
    return prev;
}

static bool wins(int h, int x, int prev, int kind) {
    int y = (kind == 6) ? stdY(h, prev) : extY(h, prev);
    return (x - y + 3) % 3 == 1;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    // Six standard hypotheses:
    // 0=R, 1=P, 2=S, 3=beat last, 4=lose last, 5=copy last.
    // In the standard model every reactive strategy starts with R.
    static Trans t6[64][3][4];
    for (int H = 0; H < 64; ++H) {
        for (int prev = 0; prev < 4; ++prev) {
            for (int x = 0; x < 3; ++x) {
                int wm = 0, lm = 0;
                for (int h = 0; h < 6; ++h) {
                    if (H & (1 << h)) {
                        if (wins(h, x, prev, 6)) wm |= (1 << h);
                        else lm |= (1 << h);
                    }
                }
                t6[H][x][prev] = {wm, lm};
            }
        }
    }

    // Extended model: also allows each reactive strategy to start with R, P, or S.
    // Indices 0,1,2 are constants; 3+3*t+f is reactive type t with first move f.
    static Trans t12[4096][3][4];
    for (int H = 0; H < 4096; ++H) {
        for (int prev = 0; prev < 4; ++prev) {
            for (int x = 0; x < 3; ++x) {
                int wm = 0, lm = 0;
                for (int h = 0; h < 12; ++h) {
                    if (H & (1 << h)) {
                        if (wins(h, x, prev, 12)) wm |= (1 << h);
                        else lm |= (1 << h);
                    }
                }
                t12[H][x][prev] = {wm, lm};
            }
        }
    }

    // Optimal total cost for the six standard hypotheses.
    static int C6[64][11][4];
    memset(C6, 0, sizeof(C6));
    for (int iter = 0; iter < 200; ++iter) {
        static int nC[64][11][4];
        memset(nC, 0, sizeof(nC));
        int maxDiff = 0;
        for (int H = 1; H < 64; ++H) {
            int cnt = __builtin_popcount((unsigned)H);
            for (int s = 0; s < 10; ++s) {
                for (int prev = 0; prev < 4; ++prev) {
                    int best = 1000000000;
                    for (int x = 0; x < 3; ++x) {
                        int Hw = t6[H][x][prev].winMask;
                        int Hl = t6[H][x][prev].loseMask;
                        int val = cnt + C6[Hw][s + 1][x] + C6[Hl][0][x];
                        if (val < best) best = val;
                    }
                    nC[H][s][prev] = best;
                    maxDiff = max(maxDiff, abs(best - C6[H][s][prev]));
                }
            }
        }
        memcpy(C6, nC, sizeof(C6));
        if (maxDiff == 0) break;
    }

    static int pol6[64][11][4];
    for (int H = 1; H < 64; ++H) {
        for (int s = 0; s < 10; ++s) {
            for (int prev = 0; prev < 4; ++prev) {
                int best = 1000000000;
                int bestX = 0;
                for (int x = 0; x < 3; ++x) {
                    int Hw = t6[H][x][prev].winMask;
                    int Hl = t6[H][x][prev].loseMask;
                    int val = __builtin_popcount((unsigned)H) + C6[Hw][s + 1][x] + C6[Hl][0][x];
                    if (val < best) {
                        best = val;
                        bestX = x;
                    }
                }
                pol6[H][s][prev] = bestX;
            }
        }
    }

    // Optimal total cost for the extended model (used only if the standard
    // model is contradicted, i.e. the reactive strategies did not start with R).
    static int C12[4096][11][4];
    memset(C12, 0, sizeof(C12));
    for (int iter = 0; iter < 200; ++iter) {
        static int nC[4096][11][4];
        memset(nC, 0, sizeof(nC));
        int maxDiff = 0;
        for (int H = 1; H < 4096; ++H) {
            int cnt = __builtin_popcount((unsigned)H);
            for (int s = 0; s < 10; ++s) {
                for (int prev = 0; prev < 4; ++prev) {
                    int best = 1000000000;
                    for (int x = 0; x < 3; ++x) {
                        int Hw = t12[H][x][prev].winMask;
                        int Hl = t12[H][x][prev].loseMask;
                        int val = cnt + C12[Hw][s + 1][x] + C12[Hl][0][x];
                        if (val < best) best = val;
                    }
                    nC[H][s][prev] = best;
                    maxDiff = max(maxDiff, abs(best - C12[H][s][prev]));
                }
            }
        }
        memcpy(C12, nC, sizeof(C12));
        if (maxDiff == 0) break;
    }

    static int pol12[4096][11][4];
    for (int H = 1; H < 4096; ++H) {
        for (int s = 0; s < 10; ++s) {
            for (int prev = 0; prev < 4; ++prev) {
                int best = 1000000000;
                int bestX = 0;
                for (int x = 0; x < 3; ++x) {
                    int Hw = t12[H][x][prev].winMask;
                    int Hl = t12[H][x][prev].loseMask;
                    int val = __builtin_popcount((unsigned)H) + C12[Hw][s + 1][x] + C12[Hl][0][x];
                    if (val < best) {
                        best = val;
                        bestX = x;
                    }
                }
                pol12[H][s][prev] = bestX;
            }
        }
    }

    int H6 = 63;
    int H12 = 4095;
    int streak = 0;
    int prev = 3;
    string response;

    while (true) {
        int x;
        if (H6 != 0) x = pol6[H6][streak][prev];
        else x = pol12[H12][streak][prev];

        cout << "RPS"[x] << '\n' << flush;
        if (!(cin >> response)) return 0;

        bool won = (response == "player");
        int oldPrev = prev;

        H12 = won ? t12[H12][x][oldPrev].winMask : t12[H12][x][oldPrev].loseMask;
        if (H6 != 0) {
            H6 = won ? t6[H6][x][oldPrev].winMask : t6[H6][x][oldPrev].loseMask;
        }

        streak = won ? streak + 1 : 0;
        prev = x;

        if (streak == 10) break;
    }

    return 0;
}

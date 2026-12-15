#include <bits/stdc++.h>
using namespace std;

static int N;

static inline int ask(int idx) {
    printf("? %d\n", idx + 1);
    fflush(stdout);
    int r;
    if (scanf("%d", &r) != 1) exit(0);
    if (r == -1) exit(0);
    return r;
}

static bool is_aperiodic(const vector<char>& s) {
    int n = (int)s.size();
    for (int d = 1; d < n; ++d) {
        bool ok = true;
        for (int i = 0; i < n; ++i) {
            if (s[i] != s[(i + d) % n]) { ok = false; break; }
        }
        if (ok) return false;
    }
    return true;
}

static bool is_periodic(const vector<char>& s) {
    return !is_aperiodic(s);
}

static void declare_done() {
    printf("!\n");
    fflush(stdout);
}

int main() {
    if (scanf("%d", &N) != 1) return 0;
    int n = N;
    const int p = 0;

    // Phase 1: advance p until the first empty destination appears.
    int d = 0;
    int rep = 1;
    while (d < n) {
        rep = ask(p);
        ++d;
        if (rep == 0) break;
    }

    if (d == n) {
        // The initial array is a permutation: p returned to its starting value.
        // Move p once to create one hole right before the target cell.
        ask(p); // destination is occupied in a permutation

        vector<char> H(n, 0); // H[c] = true if coordinate c is a hole
        H[n - 1] = 1;
        vector<char> U(n, 0); // unprocessed single-token coordinates
        for (int c = 1; c <= n - 2; ++c) U[c] = 1;
        int Ucount = n - 2;
        bool r_found = false;
        int p_at = 0; // coordinate of p (0 = target)

        for (int qi = 1; qi < n; ++qi) {
            if (Ucount == 0 && !r_found) {
                // The only remaining dial must be the one already at target.
                r_found = true;
                continue;
            }

            vector<char> C = U;
            if (!r_found) C[0] = 1;
            int cc = 0;
            for (int c = 0; c < n; ++c) cc += C[c];

            if (cc > 1 && is_periodic(H)) {
                // Break the rotational symmetry of the hole pattern by moving p.
                int bestCost = INT_MAX, bestDest = -1;
                vector<char> bestH;
                if (p_at == 0) {
                    for (int z = 0; z < n; ++z) {
                        if (!H[z]) continue;
                        vector<char> Hn = H;
                        Hn[z] = 0;
                        if (is_aperiodic(Hn)) {
                            int cost = z; // 0 -> z clockwise
                            if (cost < bestCost) {
                                bestCost = cost; bestDest = z; bestH = std::move(Hn);
                            }
                        }
                    }
                } else {
                    // Return p to target 0.
                    vector<char> Hn = H;
                    Hn[p_at] = 1;
                    if (is_aperiodic(Hn)) {
                        int cost = (n - p_at) % n;
                        if (cost < bestCost) {
                            bestCost = cost; bestDest = 0; bestH = Hn;
                        }
                    }
                    // Move p to another hole z.
                    for (int z = 0; z < n; ++z) {
                        if (!H[z]) continue;
                        vector<char> Hn2 = H;
                        Hn2[p_at] = 1;
                        Hn2[z] = 0;
                        if (is_aperiodic(Hn2)) {
                            int cost = (z - p_at + n) % n;
                            if (cost < bestCost) {
                                bestCost = cost; bestDest = z; bestH = std::move(Hn2);
                            }
                        }
                    }
                }
                if (bestDest == -1) {
                    // Should not happen; conservative fallback.
                    bestDest = 0;
                    bestCost = (n - p_at) % n;
                    bestH = H;
                    if (p_at != 0) bestH[p_at] = 1;
                }
                for (int s = 0; s < bestCost; ++s) ask(p);
                p_at = bestDest;
                H = std::move(bestH);
            }

            int k = 0;
            while (cc > 1 && k < n) {
                ++k;
                int r = ask(qi);
                for (int c = 0; c < n; ++c) {
                    if (!C[c]) continue;
                    int predicted = H[(c + k) % n] ? 0 : 1;
                    if (predicted != r) {
                        C[c] = 0;
                        --cc;
                    }
                }
            }

            int y = -1;
            for (int c = 0; c < n; ++c) if (C[c]) { y = c; break; }

            if (y == 0) {
                int dist = (n - (k % n)) % n;
                for (int s = 0; s < dist; ++s) ask(qi);
                r_found = true;
            } else {
                int pos = (y + k) % n;
                int dist = (n - pos) % n;
                for (int s = 0; s < dist; ++s) ask(qi);
                H[y] = 1;
                U[y] = 0;
                --Ucount;
            }
        }

        if (p_at != 0) {
            int dist = (n - p_at) % n;
            for (int s = 0; s < dist; ++s) ask(p);
        }
        declare_done();
        return 0;
    }

    // Non-permutation case. First probe p (full cycle) to learn the occupied cells.
    auto probe_p = [&]() {
        vector<int> reps(n + 1, 0);
        for (int t = 1; t <= n; ++t) reps[t] = ask(p);
        vector<char> S(n, 0);
        S[0] = 1; // p itself occupies its cell
        for (int t = 1; t < n; ++t) S[t] = (char)reps[t];
        return S;
    };

    vector<char> S = probe_p();
    int tries = 0;
    while (is_periodic(S)) {
        ++tries;
        ask(p); // one extra step of p (now p is unique at its cell)
        S = probe_p();
        if (tries > n + 5) break; // safety guard, practically never reached
    }

    // Probe every other dial for a full cycle, restoring it each time.
    vector<int> x(n, 0);
    x[0] = 0;
    for (int q = 1; q < n; ++q) {
        vector<char> A(n, 0);
        A[0] = 1;
        for (int t = 1; t < n; ++t) A[t] = (char)ask(q);
        ask(q); // n-th step, restores q to its starting cell

        int s = 0;
        for (int cand = 0; cand < n; ++cand) {
            bool ok = true;
            for (int t = 0; t < n; ++t) {
                if (A[t] != S[(cand + t) % n]) { ok = false; break; }
            }
            if (ok) { s = cand; break; }
        }
        x[q] = s;
    }

    // Choose the optimal final cell and move every dial there.
    long long bestCost = (1LL << 60);
    int bestV = 0;
    for (int v = 0; v < n; ++v) {
        long long cost = 0;
        for (int q = 0; q < n; ++q) cost += (v - x[q] + n) % n;
        if (cost < bestCost) { bestCost = cost; bestV = v; }
    }
    for (int q = 0; q < n; ++q) {
        int steps = (bestV - x[q] + n) % n;
        for (int s = 0; s < steps; ++s) ask(q);
    }

    declare_done();
    return 0;
}

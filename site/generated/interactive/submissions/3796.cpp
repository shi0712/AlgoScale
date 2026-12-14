#include <bits/stdc++.h>
using namespace std;

using int64 = long long;

static constexpr int DMAX = 250;
static constexpr int QMAX = 250;
static constexpr int64 INF = 1000000000000000000LL;

int64 C[DMAX + 1][QMAX + 1];

int64 add_cap(int64 a, int64 b) {
    if (a >= INF - b) return INF;
    return a + b;
}

void build_table() {
    for (int q = 0; q <= QMAX; ++q) C[0][q] = 1;

    for (int d = 1; d <= DMAX; ++d) {
        C[d][0] = add_cap(C[d - 1][0], (d == 1 ? 1 : C[d - 2][0]));
        for (int q = 1; q <= QMAX; ++q) {
            C[d][q] = add_cap(C[d - 1][q], C[d - 1][q - 1]);
        }
    }
}

// Conservative maximum number of candidates resolvable within d interactions.
int64 capacity_budget(int64 L, int64 U, int64 B, int d) {
    if (d <= 0) return 1;
    if (L == 0) return C[d][0];

    if (B <= L) {
        int64 need = L + 1 - B;
        int64 deposits = (need + L - 1) / L;
        if (deposits > d) return 1;
        d -= static_cast<int>(deposits);
        B += deposits * L;
    }

    if (d <= 0) return 1;

    int64 q = 0;
    if (B > L + 1 && U > 0) {
        q = (B - (L + 1)) / U;
        if (q > QMAX) q = QMAX;
    }

    return C[d][static_cast<int>(q)];
}

struct DepthChoice {
    int depth;
    int64 c;
};

// State is assumed localized, with L < B and N > 1.
// c = X - L is the number of candidates in the failure branch.
DepthChoice choose_depth_and_split(int64 L, int64 U, int64 B) {
    int64 N = U - L + 1;
    int64 cmax = min(B - L, N - 1);

    if (cmax < 1) return {DMAX, 1};

    for (int d = 1; d <= DMAX; ++d) {
        int remaining = d - 1;

        // Largest c for which the failure branch fits.
        int64 lo = 1, hi = cmax, cstar = 0;
        while (lo <= hi) {
            int64 mid = lo + (hi - lo) / 2;
            int64 x = L + mid;
            int64 cap_fail = capacity_budget(L, x - 1, B - x, remaining);

            if (cap_fail >= mid) {
                cstar = mid;
                lo = mid + 1;
            } else {
                hi = mid - 1;
            }
        }

        if (cstar == 0) cstar = 1;

        int64 xstar = L + cstar;
        int64 cap_succ = capacity_budget(xstar, U, B + xstar, remaining);

        if (N - cstar <= cap_succ) {
            // Find the smallest c for which the success branch fits.
            int64 left = 1, right = cstar, cmin = cstar;
            while (left <= right) {
                int64 mid = left + (right - left) / 2;
                int64 x = L + mid;
                int64 cap_s = capacity_budget(x, U, B + x, remaining);

                if (N - mid <= cap_s) {
                    cmin = mid;
                    right = mid - 1;
                } else {
                    left = mid + 1;
                }
            }

            int64 chosen = cmin + (cstar - cmin) / 2;
            chosen = max<int64>(1, min(chosen, cmax));
            return {d, chosen};
        }
    }

    return {DMAX, 1};
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    build_table();

    int64 L = 0;
    int64 U = 100000000000000LL;
    int64 B = 1;

    while (true) {
        if (L == U) {
            cout << "! " << L << '\n' << flush;
            return 0;
        }

        int64 X = 0;

        if (L == 0) {
            X = 1;
        } else if (B <= L) {
            // Guaranteed successful deposit.
            X = L;
        } else {
            __int128 twiceB = static_cast<__int128>(B) * 2;

            if (static_cast<__int128>(U) > twiceB) {
                // Growth phase: use almost all available balance.
                if (B >= L + 2) X = B - 1;
                else X = B;
            } else {
                // Localized phase.
                DepthChoice now = choose_depth_and_split(L, U, B);
                DepthChoice afterDeposit =
                    choose_depth_and_split(L, U, B + L);

                if (1 + afterDeposit.depth < now.depth) {
                    X = L; // Guaranteed deposit.
                } else {
                    X = L + now.c;
                    if (X > B) X = B;
                }
            }
        }

        if (X < 1) X = 1;
        if (X > 100000000000000LL) X = 100000000000000LL;

        cout << "? " << X << '\n' << flush;

        string response;
        if (!(cin >> response)) return 0;

        if (response == "Lucky!") {
            B += X;
            L = X;
        } else if (response == "Fraudster!") {
            B -= X;
            U = X - 1;
        } else {
            // "Fired!" or stream failure.
            return 0;
        }
    }
}

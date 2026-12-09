#include <bits/stdc++.h>
using namespace std;

static constexpr long long MAX_M = 100000000000000LL;
static constexpr long long INF = 1000000000000000LL;
static constexpr int MAX_Q = 100;

long long f[MAX_Q + 1][MAX_Q + 1];
long long B = 1;

bool ask(long long x) {
    cout << "? " << x << "\n" << flush;
    string res;
    if (!(cin >> res)) exit(0);
    if (res == "Fired!") exit(0);
    if (res == "Lucky!") {
        B += x;
        return true;
    } else {
        B -= x;
        return false;
    }
}

int min_q(long long len, int c) {
    c = min(c, MAX_Q);
    for (int q = 0; q <= MAX_Q; ++q) {
        if (f[q][c] >= len) return q;
    }
    return MAX_Q;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    for (int c = 0; c <= MAX_Q; ++c) f[0][c] = 1;
    for (int q = 1; q <= MAX_Q; ++q) {
        f[q][0] = f[q - 1][1];
        for (int c = 1; c <= MAX_Q; ++c) {
            f[q][c] = min(INF, f[q - 1][c - 1] + f[q - 1][min(MAX_Q, c + 1)]);
        }
    }

    long long L = 0, R = MAX_M + 1;

    // Phase 1: Exponential search to bracket M in [L, R)
    while (L < MAX_M) {
        long long x = min(B, MAX_M);
        if (ask(x)) {
            L = x;
        } else {
            R = x;
            break;
        }
    }

    // Phase 2: Asymmetric DP binary search on [L, R)
    while (R - L > 1) {
        long long max_x = R - 1;
        int c = (int)min<long long>(MAX_Q, B / max_x);

        if (c >= 1) {
            int q = min_q(R - L, c);
            long long left_len = min(R - L - 1, f[q - 1][c - 1]);
            long long x = L + max(1LL, left_len);
            if (ask(x)) {
                L = x;
            } else {
                R = x;
            }
        } else {
            if (B <= L) {
                ask(L);
            } else {
                int c_rech = (int)min<long long>(MAX_Q, (B + L) / max_x);
                int cost_rech = min_q(R - L, c_rech);

                int c_succ = (int)min<long long>(MAX_Q, (2 * B) / max_x);
                int cost_probe = max(min_q(B - L, 0), min_q(R - B, c_succ));

                if (cost_probe < cost_rech) {
                    long long x = B;
                    if (ask(x)) {
                        L = x;
                    } else {
                        R = x;
                    }
                } else {
                    ask(L);
                }
            }
        }
    }

    cout << "! " << L << "\n" << flush;
    return 0;
}

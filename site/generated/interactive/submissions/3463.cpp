#include <bits/stdc++.h>
using namespace std;

uint64_t ask(uint64_t l, uint64_t r) {
    cout << "xor " << l << " " << r << "\n" << flush;
    long long res;
    if (!(cin >> res) || res == -1) {
        exit(0);
    }
    return static_cast<uint64_t>(res);
}

pair<uint64_t, uint64_t> solve2(uint64_t L, uint64_t R, uint64_t T) {
    int k = 63 - countl_zero(T);
    if ((L >> k) & uint64_t(1)) {
        L = ((L >> (k + 1)) + 1) << (k + 1);
    }
    if (!((R >> k) & uint64_t(1))) {
        R = ((R >> (k + 1)) << (k + 1)) - 1;
    }

    uint64_t bL = L >> (k + 1);
    uint64_t bR = R >> (k + 1);

    while (bL <= bR) {
        uint64_t bM = bL + (bR - bL) / 2;
        uint64_t m = (bM << (k + 1)) | ((uint64_t(1) << k) - 1);
        uint64_t x = ask(L, m);
        if (x == 0) {
            bL = bM + 1;
            L = max(L, bL << (k + 1));
        } else if (x == T) {
            bR = bM - 1;
            R = min(R, ((bR + 1) << (k + 1)) - 1);
        } else {
            return {x, T ^ x};
        }
    }
    return {0, 0};
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    uint64_t n;
    if (!(cin >> n)) {
        return 0;
    }

    if (n == 3) {
        cout << "ans 1 2 3\n" << flush;
        return 0;
    }

    uint64_t S = ask(1, n);
    uint64_t a = 0, b = 0, c = 0;

    if (S == 0) {
        int max_k = 63 - countl_zero(n);
        bool found = false;
        for (int k = max_k; k >= 2; --k) {
            uint64_t x = ask(1, (uint64_t(1) << k) - 1);
            if (x != 0) {
                a = x;
                uint64_t L = uint64_t(1) << k;
                uint64_t R = min<uint64_t>(n, (uint64_t(1) << (k + 1)) - 1);
                tie(b, c) = solve2(L, R, a);
                found = true;
                break;
            }
        }
        if (!found) {
            a = 1;
            b = 2;
            c = 3;
        }
    } else {
        uint64_t L = 1, R = n;
        while (L < R) {
            uint64_t m = L + (R - L) / 2;
            uint64_t x = ask(L, m);
            uint64_t y = S ^ x;
            if (x == 0) {
                L = m + 1;
            } else if (y == 0) {
                R = m;
            } else {
                bool left_single = false;
                if (x < L || x > m) {
                    left_single = false;
                } else if (y < m + 1 || y > R) {
                    left_single = true;
                } else {
                    left_single = (ask(x, x) == x);
                }

                if (left_single) {
                    a = x;
                    tie(b, c) = solve2(m + 1, R, y);
                } else {
                    c = y;
                    tie(a, b) = solve2(L, m, x);
                }
                break;
            }
        }
    }

    cout << "ans " << a << " " << b << " " << c << "\n" << flush;
    return 0;
}

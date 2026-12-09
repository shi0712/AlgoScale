#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    long long n;
    if (!(cin >> n)) return 0;
    long long m = (n - 1) / 2;

    auto norm = [&](long long x) -> long long {
        x %= n;
        if (x < 0) x += n;
        return x;
    };

    auto query = [&](long long x) -> long long {
        cout << "? " << norm(x) + 1 << '\n' << flush;
        long long res;
        if (!(cin >> res) || res < 0) exit(0);
        return res;
    };

    auto answer = [&](long long a, long long b) {
        cout << "! " << norm(a) + 1 << ' ' << norm(b) + 1 << '\n' << flush;
        exit(0);
    };

    long long y0 = query(0);
    long long y1 = query(1);
    long long diff = y1 - y0;

    if (diff == 1) {
        long long a = norm(-m);
        long long D = n - y1;
        answer(a, a + D);
    } else if (diff == -1) {
        long long b = norm(-m);
        long long D = n - y0;
        answer(b - D, b);
    } else if (diff == 2) {
        long long D = query(-(y0 / 2));
        long long t = (y0 - D) / 2;
        long long b = norm(-t);
        answer(b - D, b);
    } else if (diff == -2) {
        long long D = query(y0 / 2);
        long long s = (y0 - D) / 2;
        long long a = norm(s);
        answer(a, a + D);
    } else {
        // diff == 0: both 0 and 1 lie on the same plateau
        if (y0 <= m) {
            // Bottom plateau
            long long D = y0;
            long long W = m - D;
            long long L = -D + 1, R = 0;
            while (L < R) {
                long long mid = (R - L <= W) ? L : L + (R - L - W - 1) / 2;
                long long fz = query(mid);
                if (fz == D) {
                    R = mid;
                } else if (fz == n - D) {
                    L = mid + W + 1;
                } else {
                    L = R = mid + (fz - D) / 2;
                }
            }
            answer(L, L + D);
        } else {
            // Top plateau
            long long D = n - y0;
            long long W = m - D;
            long long L = -D + 2, R = 0;
            while (L < R) {
                long long mid = (R - L <= W) ? L : L + (R - L - W - 1) / 2;
                long long fz = query(mid);
                if (fz == n - D) {
                    R = mid;
                } else if (fz == D) {
                    L = mid + W + 1;
                } else {
                    L = R = mid + (n + 1 - D - fz) / 2;
                }
            }
            long long a = norm(L - m - 1);
            answer(a, a + D);
        }
    }

    return 0;
}

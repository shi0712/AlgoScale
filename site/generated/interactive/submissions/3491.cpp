#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    long long N, X0, Y0;
    if (!(cin >> N >> X0 >> Y0)) {
        return 0;
    }

    auto query = [&](long long x, long long y) -> bool {
        if (x < 1 || x > N || y < 1 || y > N) {
            return false;
        }
        cout << "? " << x << " " << y << "\n" << flush;
        string resp;
        if (!(cin >> resp)) {
            exit(0);
        }
        if (resp == "-1") {
            exit(0);
        }
        return resp == "true";
    };

    long long max_M = N / 5;

    // 1. Find the right boundary R of the current red square
    long long lo = X0;
    long long d = 1;
    while (X0 + d <= N && d < max_M && query(X0 + d, Y0)) {
        lo = X0 + d;
        d *= 2;
    }
    long long hi = min({N, X0 + d - 1, X0 + max_M - 1});
    while (lo < hi) {
        long long mid = lo + (hi - lo + 1) / 2;
        if (query(mid, Y0)) {
            lo = mid;
        } else {
            hi = mid - 1;
        }
    }
    long long R = lo;

    // 2. Find the left boundary L of the current red square (L == R mod 2 since M is odd)
    long long L0 = (X0 % 2 == R % 2) ? X0 : X0 - 1;
    long long min_L = max(1LL, R - max_M + 1);
    if (min_L % 2 != R % 2) {
        min_L++;
    }
    hi = L0;
    d = 2;
    while (L0 - d >= min_L && query(L0 - d, Y0)) {
        hi = L0 - d;
        d *= 2;
    }
    lo = max(min_L, L0 - d + 2);
    while (lo < hi) {
        long long steps = (hi - lo) / 2;
        long long mid = lo + (steps / 2) * 2;
        if (query(mid, Y0)) {
            hi = mid;
        } else {
            lo = mid + 2;
        }
    }
    long long L = hi;
    long long M = R - L + 1;

    // 3. Find the bottom boundary B of the current red square
    lo = max(1LL, Y0 - M + 1);
    hi = Y0;
    while (lo < hi) {
        long long mid = lo + (hi - lo) / 2;
        if (query(X0, mid)) {
            hi = mid;
        } else {
            lo = mid + 1;
        }
    }
    long long B = hi;

    long long cx0 = L + (M - 1) / 2;
    long long cy0 = B + (M - 1) / 2;

    // 4. Identify which of the 13 red squares (i, j) we are in
    int i, j;
    if (query(cx0 - 2 * M, cy0)) {
        if (query(cx0 - 4 * M, cy0)) {
            i = 4;
        } else if (query(cx0 + 2 * M, cy0)) {
            i = 2;
        } else {
            i = 3;
        }
    } else {
        if (query(cx0 + 4 * M, cy0)) {
            i = 0;
        } else {
            i = 1;
        }
    }

    if (i % 2 == 1) {
        if (query(cx0, cy0 - 2 * M)) {
            j = 3;
        } else {
            j = 1;
        }
    } else {
        if (!query(cx0, cy0 - 2 * M)) {
            j = 0;
        } else if (query(cx0, cy0 + 2 * M)) {
            j = 2;
        } else {
            j = 4;
        }
    }

    long long ans_x = cx0 + (2 - i) * M;
    long long ans_y = cy0 + (2 - j) * M;
    cout << "! " << ans_x << " " << ans_y << "\n" << flush;

    return 0;
}

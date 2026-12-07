#include <bits/stdc++.h>
using namespace std;

using i128 = __int128_t;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    const long long MAXM = 100000000000000LL;

    long long lo = 0, hi = MAXM;
    i128 balance = 1;

    while (lo < hi) {
        long long reserve = (lo + 2) / 2;
        i128 cap = balance - (i128)reserve;
        long long x;

        if (balance < (i128)lo + 1) {
            if (lo == 0) {
                x = 1;
            } else {
                i128 v = balance < (i128)lo ? balance : (i128)lo;
                x = (long long)v;
            }
        } else {
            long long mid = lo + (hi - lo + 1) / 2;
            i128 safeLimit = (i128)3 * (lo + 1) / 2;

            if (cap <= safeLimit) {
                x = lo + 1;
            } else {
                i128 v = cap < (i128)mid ? cap : (i128)mid;
                x = (long long)v;
            }
        }

        cout << "? " << x << '\n' << flush;

        string response;
        if (!(cin >> response)) return 0;

        if (response == "Lucky!") {
            balance += (i128)x;
            lo = max(lo, x);
        } else if (response == "Fraudster!") {
            balance -= (i128)x;
            hi = min(hi, x - 1);
        } else {
            return 0;
        }
    }

    cout << "! " << lo << '\n' << flush;
    return 0;
}

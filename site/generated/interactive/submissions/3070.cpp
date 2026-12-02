#include <bits/stdc++.h>
using namespace std;

using int64 = long long;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    const int64 MAX_M = 100000000000000LL; // 10^14
    const int64 LIMIT = 4000000000000000000LL; // large enough cap for money

    int64 lo = 0;          // known: M >= lo
    int64 hi = MAX_M;      // known: M <= hi
    int64 money = 1;       // current account balance

    auto read_response = [&]() -> string {
        string resp;
        if (!(cin >> resp)) {
            exit(0);
        }
        return resp;
    };

    while (lo < hi) {
        int64 mid = lo + (hi - lo) / 2;
        int64 x;

        if (mid <= lo) {
            // Only two possible values remain: lo and lo + 1.
            if (money >= lo + 1) {
                x = lo + 1;
            } else if (lo >= 1) {
                // lo is already known to be <= M, so this transfer always succeeds.
                x = lo;
            } else {
                // lo == 0 and money == 0 is unreachable in a non-terminal state.
                // Keep the program safe even if such a state were reached.
                if (money >= 1) x = 1;
                else {
                    cout << "! 0\n" << flush;
                    return 0;
                }
            }
        } else {
            if (money >= mid) {
                // Ordinary binary-search comparison; it can always be paid if it fails.
                x = mid;
            } else if (money <= lo) {
                // lo <= M, so this transfer is guaranteed to succeed and rebuilds money.
                x = lo;
            } else {
                // The midpoint is unaffordable.  Risk the whole balance.
                x = money;
            }
        }

        cout << "? " << x << '\n' << flush;
        string resp = read_response();

        if (resp == "Fired!") {
            return 0;
        }

        if (resp == "Lucky!") {
            if (x > lo) lo = x;
            if (money > LIMIT - x) money = LIMIT;
            else money += x;
        } else { // "Fraudster!"
            if (x - 1 < hi) hi = x - 1;
            money -= x; // affordability was guaranteed when choosing x
        }
    }

    cout << "! " << lo << '\n' << flush;
    return 0;
}

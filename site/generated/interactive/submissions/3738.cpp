#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    cin >> n;

    auto ask = [&](int l, int r, int k) -> int {
        cout << "? " << l << ' ' << r << ' ' << k << '\n';
        cout.flush();
        int res;
        cin >> res;
        if (res == -1) {
            exit(0);
        }
        return res;
    };

    int lo = 1, hi = n;

    // For even n:
    //  0 : both values 1 and n are still inside [lo, hi]
    // -1 : value n is strictly to the left of [lo, hi]
    //  1 : value n is strictly to the right of [lo, hi]
    int nSide = 0;

    while (lo < hi) {
        int mid = (lo + hi) / 2;

        int qPrefix = ask(1, mid, 2);
        int qSuffix = ask(mid + 1, n, 2);

        if (n & 1) {
            // Number of special singleton values ({1}) in the prefix.
            int inPrefix = qPrefix - qSuffix + (n - 2 * mid + 1) / 2;
            if (inPrefix == 1) {
                hi = mid;
            } else {
                lo = mid + 1;
            }
        } else {
            // Number of special singleton values ({1, n}) in the prefix.
            int specialInPrefix =
                qPrefix - qSuffix + (n - 2 * mid + 2) / 2;

            if (nSide == 0) {
                if (specialInPrefix == 0) {
                    // Neither 1 nor n is in the prefix.
                    lo = mid + 1;
                } else if (specialInPrefix == 2) {
                    // Both 1 and n are in the prefix.
                    hi = mid;
                } else {
                    // Exactly one of 1 and n is in the prefix.
                    bool nInPrefix;
                    if (mid >= 2) {
                        nInPrefix = (ask(1, mid, n) == 2);
                    } else {
                        // [mid+1, n] has length at least 2 for even n >= 4.
                        int q = ask(mid + 1, n, n);
                        nInPrefix = (q == 1);
                    }

                    if (nInPrefix) {
                        // The prefix contains n, so it does not contain 1.
                        lo = mid + 1;
                        nSide = -1;
                    } else {
                        // The prefix contains 1, so n is to the right.
                        hi = mid;
                        nSide = 1;
                    }
                }
            } else if (nSide == -1) {
                // n is always included in every future prefix.
                if (specialInPrefix - 1 == 1) {
                    hi = mid;
                } else {
                    lo = mid + 1;
                }
            } else {
                // n is never included in any future prefix.
                if (specialInPrefix == 1) {
                    hi = mid;
                } else {
                    lo = mid + 1;
                }
            }
        }
    }

    cout << "! " << lo << '\n';
    cout.flush();
    return 0;
}

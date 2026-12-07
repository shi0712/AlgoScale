#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    int singletons = (n & 1) ? 1 : 2;
    int pairClasses = (n - singletons) / 2;
    int totalClasses = pairClasses + singletons;

    auto ask = [&](int l, int r, int k) -> int {
        cout << "? " << l << ' ' << r << ' ' << k << '\n' << flush;
        int x;
        if (!(cin >> x)) exit(0);
        if (x == -1) exit(0);
        return x;
    };

    // Returns the number of singleton quotient classes (under k = 2)
    // entirely inside prefix [1, mid].
    auto getS = [&](int mid, int allowedLow, int allowedHigh) -> int {
        int ql = 0, qr = 0;
        int lenR = n - mid;

        if (mid >= lenR) {
            ql = ask(1, mid, 2);

            int low = max(allowedLow, ql - pairClasses);
            int high = min(allowedHigh, 2 * ql - mid);

            if (low == high) return low;

            qr = ask(mid + 1, n, 2);
        } else {
            qr = ask(mid + 1, n, 2);

            int lowR = qr - pairClasses;
            int highR = 2 * qr - lenR;

            int low = max(allowedLow, singletons - highR);
            int high = min(allowedHigh, singletons - lowR);

            if (low == high) return low;

            ql = ask(1, mid, 2);
        }

        return ql - qr + totalClasses - mid;
    };

    int answer = -1;

    if (n & 1) {
        int L = 1, R = n;
        while (L < R) {
            int mid = (L + R) / 2;
            int s = getS(mid, 0, 1);
            if (s == 1) R = mid;
            else L = mid + 1;
        }
        answer = L;
    } else {
        int L = 1, R = n;
        int separation = -1;

        while (R - L + 1 > 2) {
            int mid = (L + R) / 2;

            int allowedLow = max(0, 2 - (R - mid));
            int allowedHigh = min(2, mid - L + 1);

            int s = getS(mid, allowedLow, allowedHigh);

            if (s == 0) {
                L = mid + 1;
            } else if (s == 2) {
                R = mid;
            } else {
                separation = mid;
                break;
            }
        }

        if (separation == -1) separation = L;

        int z = ask(1, separation, n);
        bool nOnLeft = (z == 2);

        int uL, uR;
        if (nOnLeft) {
            uL = separation + 1;
            uR = R;
        } else {
            uL = L;
            uR = separation;
        }

        while (uL < uR) {
            int mid = (uL + uR) / 2;
            int s;

            if (nOnLeft) s = getS(mid, 1, 2);
            else s = getS(mid, 0, 1);

            bool oneOnLeft = nOnLeft ? (s == 2) : (s == 1);

            if (oneOnLeft) uR = mid;
            else uL = mid + 1;
        }

        answer = uL;
    }

    cout << "! " << answer << '\n' << flush;
    return 0;
}

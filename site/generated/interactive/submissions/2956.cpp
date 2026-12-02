#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int c;
    if (!(cin >> c)) return 0;

    long long ans = 0;
    long long S = 0;          // total amount subtracted so far
    int found = 0;            // number of set bits already identified
    int k = 0;                // current bit position to test

    while (found < c) {
        // We want the new current value to be n - 2^k.
        // Current value is n - S, so we subtract x = 2^k - S.
        long long x = (1LL << k) - S;
        cout << "- " << x << endl;

        int R;
        if (!(cin >> R)) return 0;
        if (R == -1) return 0;

        if (R == c - 1) {
            // bit k of the original n is 1
            ans |= (1LL << k);
            found++;
            S += x;
            k++;
        } else {
            // bit k of the original n is 0.
            // R = c + (j - k - 1), where j is the next set bit above k.
            // Thus D = R - c + 1 = j - k.
            int D = R - c + 1;
            int j = k + D;
            // bit j of the original n is 1
            ans |= (1LL << j);
            found++;
            S += x;
            k = j + 1;
        }
    }

    cout << "! " << ans << endl;
    return 0;
}

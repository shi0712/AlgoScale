#include <bits/stdc++.h>
using namespace std;

typedef long long ll;

ll ask(ll l, ll r) {
    cout << "xor " << l << ' ' << r << endl;
    ll x;
    cin >> x;
    if (x == -1) exit(0);
    return x;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    ll n;
    cin >> n;

    ll total = ask(1, n);
    ll a, b, c;

    if (total != 0) {
        ll lo = 1, hi = n;
        while (lo < hi) {
            ll mid = lo + (hi - lo) / 2;
            ll v = ask(1, mid);
            if (v == 0) lo = mid + 1;
            else hi = mid;
        }
        a = lo;

        lo = a + 1;
        hi = n;
        while (lo < hi) {
            ll mid = lo + (hi - lo) / 2;
            ll v = ask(1, mid);
            if (v == a) lo = mid + 1;
            else hi = mid;
        }
        b = lo;
        c = total ^ a ^ b;
    } else {
        a = -1;
        for (int k = 1; k <= 60; ++k) {
            ll x = (1LL << k) - 1;
            if (x > n) x = n;
            ll v = ask(1, x);
            if (v != 0) {
                a = v;
                break;
            }
        }

        ll lo = a + 1, hi = n;
        while (lo < hi) {
            ll mid = lo + (hi - lo) / 2;
            ll v = ask(1, mid);
            if (v == a) lo = mid + 1;
            else hi = mid;
        }
        b = lo;
        c = a ^ b;
    }

    cout << "ans " << a << ' ' << b << ' ' << c << endl;
    return 0;
}

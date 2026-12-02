#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

ll C2(ll x) {
    return x * (x - 1) / 2;
}

ll query(ll l, ll r) {
    cout << "? " << l << " " << r << endl;
    ll ans;
    cin >> ans;
    if (ans == -1) exit(0);
    return ans;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    ll n;
    cin >> n;
    
    // Find i: first x such that inv(1, x) > 0
    ll low = 1, high = n;
    while (low < high) {
        ll mid = (low + high) / 2;
        if (query(1, mid) > 0)
            high = mid;
        else
            low = mid + 1;
    }
    ll i = low - 1;
    
    // Find j: first x such that inv(1, x) < C2(x - i + 1)
    low = i + 2;
    high = n - 1;
    while (low < high) {
        ll mid = (low + high) / 2;
        ll inv = query(1, mid);
        if (inv < C2(mid - i + 1))
            high = mid;
        else
            low = mid + 1;
    }
    ll j = low;
    
    // Total inversions
    ll T = query(1, n);
    ll a = j - i;
    ll Cb = T - C2(a);
    
    // Solve C2(b) = Cb  =>  b = (1 + sqrt(1 + 8*Cb)) / 2
    ll d = 1 + 8 * Cb;
    ll s = sqrtl(d);
    while (s * s > d) --s;
    while ((s + 1) * (s + 1) <= d) ++s;
    ll b = (1 + s) / 2;
    ll k = j + b - 1;
    
    cout << "! " << i << " " << j << " " << k << endl;
    return 0;
}

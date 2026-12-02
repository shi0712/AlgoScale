#include <bits/stdc++.h>
using namespace std;

const long long MOD = 1000000007;

long long modpow(long long a, long long e) {
    long long res = 1;
    while (e > 0) {
        if (e & 1) res = res * a % MOD;
        a = a * a % MOD;
        e >>= 1;
    }
    return res;
}

long long modinv(long long x) {
    return modpow(x, MOD - 2);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    vector<int> xs;
    for (int i = 0; i < n; ++i) {
        int x, y;
        cin >> x >> y;
        xs.push_back(x);
    }

    sort(xs.begin(), xs.end());
    xs.erase(unique(xs.begin(), xs.end()), xs.end());

    long long area2_mod = 0;

    for (size_t i = 0; i + 1 < xs.size(); ++i) {
        int a = xs[i];
        int b = xs[i + 1];

        // Query the midpoint of the interval (a, b).
        // Since a and b are integers, (a+b)/2 = p/q with q=2.
        int p = a + b;
        int q = 2;

        cout << "? " << p << " " << q << endl;

        long long r, s;
        cin >> r >> s;
        if (r == -1 || s == -1) return 0;

        long long length = b - a;
        long long term = (2 * length % MOD) * (r % MOD) % MOD;
        long long s_mod = s % MOD;
        long long inv_s = modinv(s_mod);
        area2_mod = (area2_mod + term * inv_s) % MOD;
    }

    // area2_mod is 2 * area modulo MOD. Since area <= 1e6, 2*area < MOD,
    // this value is exactly the integer 2*area.
    long long area2 = area2_mod;

    if (area2 % 2 == 0) {
        cout << "! " << area2 / 2 << " 1" << endl;
    } else {
        cout << "! " << area2 << " 2" << endl;
    }

    return 0;
}

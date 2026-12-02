#include <bits/stdc++.h>
using namespace std;

int n;
unordered_map<int, int> cache;

int query(int x) {
    if (cache.count(x)) return cache[x];
    cout << "? " << x + 1 << endl;
    cout.flush();
    int d;
    if (!(cin >> d)) exit(0);
    if (d == -1) exit(0);
    cache[x] = d;
    return d;
}

int mod_idx(int a, long long b) {
    long long res = (a + b) % n;
    if (res < 0) res += n;
    return (int)res;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cin >> n;
    int h = (n - 1) / 2;
    int L = h + 1;

    int x0 = 0;
    int q0 = query(x0);
    int q1 = query((x0 + 1) % n);
    int qm1 = query((x0 - 1 + n) % n);

    int dir = 1;
    if (q1 > q0) {
        dir = 1;
    } else if (qm1 > q0) {
        dir = -1;
    } else {
        dir = 1;
    }

    // Binary search for the maximum plateau P
    int lo = 0, hi = L - 1;
    while (lo < hi) {
        int mid = (lo + hi) / 2;
        int v_mid = query(mod_idx(x0, 1LL * mid * dir));
        int v_next = query(mod_idx(x0, 1LL * (mid + 1) * dir));
        if (v_mid < v_next) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    int P0 = mod_idx(x0, 1LL * lo * dir);
    int max_val = query(P0);
    int l = n - max_val;  // distance between transmitters

    // Find the clockwise end of P
    lo = 0, hi = l - 1;
    int d_end = 0;
    while (lo <= hi) {
        int mid = (lo + hi) / 2;
        int val = query(mod_idx(P0, mid));
        if (val == max_val) {
            d_end = mid;
            lo = mid + 1;
        } else {
            hi = mid - 1;
        }
    }
    int P_end = mod_idx(P0, d_end);

    // Compute one transmitter position a
    int a = mod_idx(P_end, h + 1 - l);
    int b = mod_idx(a, l);

    cout << "! " << a + 1 << " " << b + 1 << endl;
    cout.flush();
    return 0;
}

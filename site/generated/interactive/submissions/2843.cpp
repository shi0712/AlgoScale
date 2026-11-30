#include <bits/stdc++.h>
using namespace std;

long long n;

long long query(long long l, long long r) {
    cout << "? " << l << " " << r << endl;
    long long res;
    if (!(cin >> res)) {
        exit(0); // Judge closed stream
    }
    if (res == -1) {
        exit(0); // Error response
    }
    return res;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    cin >> n;
    
    // Total inversions T
    long long T = query(1, n);
    
    // Binary search for i: largest x such that inv(x, n) == T
    long long lo = 1, hi = n;
    while (lo <= hi) {
        long long mid = (lo + hi) / 2;
        long long h = query(mid, n);
        if (h == T) {
            lo = mid + 1;
        } else {
            hi = mid - 1;
        }
    }
    long long i = hi;
    
    // Get inv(i+1, n) to compute L1
    long long h_i1 = query(i + 1, n);
    long long L1 = T - h_i1 + 1;
    long long j = i + L1;
    
    // Compute L2 from T2
    long long T1 = L1 * (L1 - 1) / 2;
    long long T2 = T - T1;
    
    long long L2 = 0;
    long long lo2 = 1, hi2 = n;
    while (lo2 <= hi2) {
        long long mid = (lo2 + hi2) / 2;
        long long val = mid * (mid - 1) / 2;
        if (val <= T2) {
            L2 = mid;
            lo2 = mid + 1;
        } else {
            hi2 = mid - 1;
        }
    }
    
    long long k = j + L2 - 1;
    
    cout << "! " << i << " " << j << " " << k << endl;
    
    return 0;
}

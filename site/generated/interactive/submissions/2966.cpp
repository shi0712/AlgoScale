#include <bits/stdc++.h>
using namespace std;

long long query(long long l, long long r) {
    cout << "xor " << l << " " << r << endl;
    long long res;
    cin >> res;
    if (res == -1) exit(0);
    return res;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    long long n;
    cin >> n;
    long long S = query(1, n);
    long long a, b, c;
    if (S != 0) {
        long long l = 1, r = n;
        while (l < r) {
            long long mid = (l + r) / 2;
            long long res = query(1, mid);
            if (res != 0) r = mid;
            else l = mid + 1;
        }
        a = l;
    } else {
        long long L = 0, R = 0;
        for (long long k = 0; (1LL << k) <= n; k++) {
            long long blockL = 1LL << k;
            long long blockR = min(n, (1LL << (k + 1)) - 1);
            long long res = query(blockL, blockR);
            if (res != 0) {
                L = blockL;
                R = blockR;
                break;
            }
        }
        long long l = L, r = R;
        while (l < r) {
            long long mid = (l + r) / 2;
            long long res = query(l, mid);
            if (res != 0) r = mid;
            else l = mid + 1;
        }
        a = l;
    }
    long long l = a + 1, r = n;
    while (l < r) {
        long long mid = (l + r) / 2;
        long long res = query(a + 1, mid);
        if (res != 0) r = mid;
        else l = mid + 1;
    }
    b = l;
    c = a ^ b ^ S;
    cout << "ans " << a << " " << b << " " << c << endl;
    return 0;
}

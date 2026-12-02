#include <bits/stdc++.h>
using namespace std;

int n;
int ask(int l, int r, int k) {
    cout << "? " << l << ' ' << r << ' ' << k << endl;
    int ans;
    if (!(cin >> ans)) {
        exit(0);
    }
    return ans;
}

int find_n_even() {
    int lo = 1, hi = n;
    while (lo < hi) {
        int len = hi - lo + 1;
        if (len == 2) {
            int a = lo, b = hi;
            int pos;
            if (lo > 1) {
                int c = lo - 1;
                int l = min(a, c), r = max(a, c);
                int q = ask(l, r, n);
                pos = (q == 2 ? a : b);
            } else {
                int c = hi + 1;
                int l = min(b, c), r = max(b, c);
                int q = ask(l, r, n);
                pos = (q == 2 ? b : a);
            }
            return pos;
        }
        int mid = (lo + hi) / 2;
        if (mid == lo) mid = lo + 1;
        int q = ask(lo, mid, n);
        if (q == 2) hi = mid;
        else lo = mid + 1;
    }
    return lo;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cin >> n;

    int pos1 = -1;
    if (n % 2 == 1) {
        int M = (n - 1) / 2;
        int lo = 1, hi = n;
        while (lo < hi) {
            int mid = (lo + hi) / 2;
            int ql = ask(1, mid, 2);
            int qr = ask(mid + 1, n, 2);
            int eL = mid - ql;
            int eR = (n - mid) - qr;
            int D = M - eL - eR;
            int sL = mid - 2 * eL - D;
            if (sL == 1) hi = mid;
            else lo = mid + 1;
        }
        pos1 = lo;
    } else {
        int posN = find_n_even();
        int M = (n - 2) / 2;
        int lo = 1, hi = n;
        while (lo < hi) {
            int mid = (lo + hi) / 2;
            int ql = ask(1, mid, 2);
            int qr = ask(mid + 1, n, 2);
            int eL = mid - ql;
            int eR = (n - mid) - qr;
            int D = M - eL - eR;
            int sL = mid - 2 * eL - D;
            int y = (posN <= mid) ? 1 : 0;
            int x = sL - y;
            if (x == 1) hi = mid;
            else lo = mid + 1;
        }
        pos1 = lo;
    }

    cout << "! " << pos1 << endl;
    return 0;
}

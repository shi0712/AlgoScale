#include <bits/stdc++.h>
using namespace std;

int n, T;

int query(int l, int r, int k) {
    cout << "? " << l << " " << r << " " << k << endl;
    int res;
    cin >> res;
    if (res == -1) exit(0);
    return res;
}

int getD(int i) {
    if (i == 0) return -T;
    if (i == n) return T;
    int left = query(1, i, 2);
    int right = query(i + 1, n, 2);
    return left - right;
}

int findFirst(int target) {
    int lo = 1, hi = n;
    while (lo < hi) {
        int mid = (lo + hi) / 2;
        if (getD(mid) - mid >= target) hi = mid;
        else lo = mid + 1;
    }
    return lo;
}

bool can_test(int x, int other) {
    if (x > 1 && x - 1 != other) return true;
    if (x < n && x + 1 != other) return true;
    return false;
}

bool is_n(int x, int other) {
    if (x > 1 && x - 1 != other) {
        return query(x - 1, x, n) == 2;
    }
    if (x < n && x + 1 != other) {
        return query(x, x + 1, n) == 2;
    }
    return false;
}

int main() {
    cin >> n;
    T = n / 2 + 1;

    if (n % 2 == 1) {
        int target = -T + 1;
        int pos = findFirst(target);
        cout << "! " << pos << endl;
    } else {
        int target1 = -T + 1;
        int target2 = -T + 2;
        int p1 = findFirst(target1);
        int p2 = findFirst(target2);

        int ans;
        if (can_test(p1, p2)) {
            if (is_n(p1, p2)) ans = p2;
            else ans = p1;
        } else {
            if (is_n(p2, p1)) ans = p1;
            else ans = p2;
        }
        cout << "! " << ans << endl;
    }

    return 0;
}

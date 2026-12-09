#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n) || n == -1) {
        return 0;
    }

    auto ask = [&](int l, int r, int k) -> int {
        cout << "? " << l << " " << r << " " << k << "\n";
        cout.flush();
        int res;
        if (!(cin >> res) || res == -1) {
            exit(0);
        }
        return res;
    };

    vector<int> L(n + 2, -1), R(n + 2, -1);
    L[0] = 0;
    L[1] = 1;
    L[n] = n / 2 + 1;

    R[n + 1] = 0;
    R[n] = 1;
    R[1] = n / 2 + 1;

    auto get_L = [&](int x) -> int {
        if (L[x] != -1) return L[x];
        return L[x] = ask(1, x, 2);
    };

    auto get_R = [&](int x) -> int {
        if (R[x] != -1) return R[x];
        return R[x] = ask(x, n, 2);
    };

    // n_status: 1 if n is even and n is currently in [l, r]; -1 otherwise.
    int n_status = (n % 2 == 0) ? 1 : -1;
    int l = 1, r = n;

    while (r - l + 1 >= 3) {
        int m = (l + r) / 2;
        if (r - l + 1 == 3) {
            if (l == 1) m = 1;
            else if (r == n) m = n - 1;
        }

        int lv = get_L(m);
        int rv = get_R(m + 1);

        int dL = 2 * lv - m;
        int dR = 2 * rv - (n - m);
        int diff = dL - dR;

        if (n_status == -1) {
            if (diff > 0) {
                r = m;
            } else {
                l = m + 1;
            }
        } else {
            if (diff == 2) {
                r = m;
            } else if (diff == -2) {
                l = m + 1;
            } else {
                n_status = -1;
                if (m >= 2) {
                    int q = ask(1, m, n);
                    if (q == 2) {
                        l = m + 1;
                    } else {
                        r = m;
                    }
                } else {
                    int q = ask(2, n, n);
                    if (q == 2) {
                        r = m;
                    } else {
                        l = m + 1;
                    }
                }
            }
        }
    }

    int ans = l;
    if (r == l + 1) {
        if (n_status == 1) {
            if (l >= 2) {
                int q = ask(1, l, n);
                ans = (q == 2) ? (l + 1) : l;
            } else {
                int q = ask(2, n, n);
                ans = (q == 2) ? 1 : 2;
            }
        } else {
            int diffL = get_L(l + 1) - get_L(l - 1);
            if (diffL == 1) {
                int val = get_L(l);
                ans = (val == get_L(l - 1) + 1) ? l : (l + 1);
            } else {
                int val = get_R(l + 1);
                ans = (val == get_R(l + 2) + 1) ? (l + 1) : l;
            }
        }
    }

    cout << "! " << ans << "\n";
    cout.flush();
    return 0;
}

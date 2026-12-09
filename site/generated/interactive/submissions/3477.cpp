#include <bits/stdc++.h>
using namespace std;

int n, k;

int do_move(int i, int delta) {
    cout << i << ' ' << delta << endl;
    int nk;
    if (!(cin >> nk) || nk <= 1) {
        exit(0);
    }
    return nk;
}

bool run_d_pass(int w, int d) {
    for (int i = 1; i <= n; i++) {
        if (i == w) continue;
        int nk = do_move(i, d);
        if (nk > k) {
            k = do_move(i, -d);
        } else {
            bool dropped = (nk < k);
            k = nk;
            if (dropped) return true;
        }
    }
    return false;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n >> k) || k <= 1) {
        return 0;
    }

    int cur_w = 1;

    while (k > 1) {
        int max_probes = (2 * k > n) ? 5 : 1;
        bool reduced = false;
        int d_wheel = -1;
        int d_val = -1;

        for (int p = 0; p < max_probes; p++) {
            int w = cur_w;
            cur_w = (cur_w % n) + 1;

            int k0 = k;
            int steps = 0;
            while (true) {
                k = do_move(w, 1);
                steps++;
                if (k < k0) {
                    reduced = true;
                    break;
                }
                if (k > k0) {
                    break;
                }
            }

            if (reduced) break;

            if (p + 1 < max_probes) {
                k = do_move(w, -1);
            } else {
                d_wheel = w;
                if (steps > 1) {
                    k = do_move(w, -1);
                    d_val = steps - 1;
                } else {
                    while (k > k0) {
                        k = do_move(w, 1);
                        steps++;
                    }
                    d_val = steps;
                }
            }
        }

        if (reduced) continue;

        if (!run_d_pass(d_wheel, d_val)) {
            int k0 = k;
            while (true) {
                k = do_move(d_wheel, 1);
                if (k != k0) break;
            }
            if (k > k0) {
                run_d_pass(d_wheel, 1);
            }
        }
    }

    return 0;
}

#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int c;
    if (!(cin >> c)) return 0;

    vector<int> p(64);
    int k = 0;

    while (true) {
        long long x = 1LL << k;
        cout << "- " << x << '\n' << flush;

        int pj;
        if (!(cin >> pj)) return 0;
        if (pj == -1) return 0;

        p[k] = pj;
        ++k;

        bool run_extend = true;
        for (int i = 0; i < k; ++i) {
            if (p[i] != p[0] - i) {
                run_extend = false;
                break;
            }
        }

        if (run_extend) {
            int C = p[0] + 1;

            if (C > c) {
                int P = c + 1;
                int h = C - c;
                if (h == k && P == 2) {
                    long long m = 1LL + (1LL << h);
                    cout << "! " << (m - 1) << '\n' << flush;
                    return 0;
                }
            } else {
                if (c == k && p[k - 1] == 0) {
                    long long m = 1LL << k;
                    cout << "! " << (m - 1) << '\n' << flush;
                    return 0;
                }
            }
        } else {
            int h0 = 0;
            for (int i = 0; i < k; ++i) {
                if (p[i] != p[0] - i) {
                    h0 = i;
                    break;
                }
            }

            int ph = p[h0 - 1];
            int P = ph + 1;
            int tz = c - ph;

            int known = (tz == 0 ? 1 : 0);
            for (int i = 0; i < k; ++i) {
                if (p[i] == P - 1) ++known;
            }

            if (known == P) {
                long long m = (tz == 0 ? 1LL : 0LL);
                for (int i = 0; i < k; ++i) {
                    if (p[i] == P - 1) {
                        m += (1LL << (i + 1));
                    }
                }
                cout << "! " << (m - 1) << '\n' << flush;
                return 0;
            }
        }
    }

    return 0;
}

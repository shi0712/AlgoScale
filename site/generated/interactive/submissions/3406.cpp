#include <bits/stdc++.h>

using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) {
        return 0;
    }

    long long memo[6][6][6];
    memset(memo, -1, sizeof(memo));

    auto ask = [&](int i, int j, int k) -> long long {
        if (i <= 5 && j <= 5 && k <= 5) {
            int a[3] = {i, j, k};
            sort(a, a + 3);
            if (memo[a[0]][a[1]][a[2]] != -1) {
                return memo[a[0]][a[1]][a[2]];
            }
        }
        cout << "? " << i << ' ' << j << ' ' << k << '\n';
        cout.flush();
        long long res;
        if (!(cin >> res) || res < 0) {
            exit(0);
        }
        if (i <= 5 && j <= 5 && k <= 5) {
            int a[3] = {i, j, k};
            sort(a, a + 3);
            memo[a[0]][a[1]][a[2]] = res;
        }
        return res;
    };

    vector<long long> c(n + 1, 0);

    // Solve the first 5 elements
    vector<pair<long long, int>> q4;
    q4.push_back({ask(2, 3, 4), 1});
    q4.push_back({ask(1, 3, 4), 2});
    q4.push_back({ask(1, 2, 4), 3});
    q4.push_back({ask(1, 2, 3), 4});
    sort(q4.begin(), q4.end());

    long long s1 = q4[0].first;
    long long s2 = q4[1].first;
    long long s3 = q4[2].first;
    long long s4 = q4[3].first;
    int i1 = q4[0].second;
    int i2 = q4[1].second;
    int i3 = q4[2].second;
    int i4 = q4[3].second;

    bool solved5 = false;
    if (s1 < s2 && s3 < s4) {
        long long q5 = ask(i4, i1, 5);
        if (q5 < s2) {
            long long u2 = ask(5, i4, i2);
            long long u3 = ask(5, i4, i3);
            long long b = u2 + u3 + s2 + s4 - s1 - 2 * q5;
            long long d = s4 - b;
            long long a = s2 - d;
            long long c_val = s1 - a;
            long long c5 = q5 - d;
            c[i4] = a;
            c[i1] = d;
            c[5] = c5;
            c[i2] = u2 - c5;
            c[i3] = u3 - c5;
            solved5 = true;
        } else if (q5 > s2) {
            long long u2 = ask(i2, i1, 5);
            long long u3 = ask(i3, i1, 5);
            long long a = (s4 - s2 + s1 + 2 * q5 - u2 - u3) / 2;
            long long c5 = q5 - a;
            long long d = s2 - a;
            c[i4] = a;
            c[i1] = d;
            c[5] = c5;
            c[i2] = u2 - c5;
            c[i3] = u3 - c5;
            solved5 = true;
        }
    }

    if (!solved5) {
        vector<long long> t;
        t.reserve(10);
        for (int i = 1; i <= 5; ++i) {
            for (int j = i + 1; j <= 5; ++j) {
                for (int k = j + 1; k <= 5; ++k) {
                    t.push_back(ask(i, j, k));
                }
            }
        }
        sort(t.begin(), t.end());
        long long v5 = (t[4] + t[9] - t[0]) / 2;
        long long v1 = t[4] - v5;
        long long v2 = t[7] - v5;
        long long v3 = t[0] - v1;
        long long v4 = t[1] - v1;
        array<long long, 5> perm = {v1, v2, v3, v4, v5};
        do {
            bool ok = true;
            for (int i = 1; i <= 5 && ok; ++i) {
                for (int j = i + 1; j <= 5 && ok; ++j) {
                    for (int k = j + 1; k <= 5; ++k) {
                        long long mn = min({perm[i - 1], perm[j - 1], perm[k - 1]});
                        long long mx = max({perm[i - 1], perm[j - 1], perm[k - 1]});
                        if (mn + mx != memo[i][j][k]) {
                            ok = false;
                            break;
                        }
                    }
                }
            }
            if (ok) {
                for (int i = 1; i <= 5; ++i) {
                    c[i] = perm[i - 1];
                }
                break;
            }
        } while (next_permutation(perm.begin(), perm.end()));
    }

    // Track the two smallest (L1, L2) and two largest (R2, R1) indices
    vector<pair<long long, int>> init5;
    for (int i = 1; i <= 5; ++i) {
        init5.push_back({c[i], i});
    }
    sort(init5.begin(), init5.end());
    int L1 = init5[0].second;
    int L2 = init5[1].second;
    int R2 = init5[3].second;
    int R1 = init5[4].second;

    for (int x = 6; x <= n; ++x) {
        long long gapL = c[L2] - c[L1];
        long long gapR = c[R1] - c[R2];
        if (gapL <= gapR) {
            long long q1 = ask(L1, L2, x);
            long long base = c[L1] + c[L2];
            if (q1 > base) {
                c[x] = q1 - c[L1];
                if (c[x] > c[R1]) {
                    R2 = R1;
                    R1 = x;
                } else if (c[x] > c[R2]) {
                    R2 = x;
                }
            } else if (q1 < base) {
                c[x] = q1 - c[L2];
                L2 = L1;
                L1 = x;
            } else {
                if (c[L1] == c[L2]) {
                    c[x] = c[L1];
                } else {
                    long long q2 = ask(x, R2, R1);
                    c[x] = q2 - c[R1];
                }
                L2 = x;
            }
        } else {
            long long q1 = ask(R2, R1, x);
            long long base = c[R2] + c[R1];
            if (q1 < base) {
                c[x] = q1 - c[R1];
                if (c[x] < c[L1]) {
                    L2 = L1;
                    L1 = x;
                } else if (c[x] < c[L2]) {
                    L2 = x;
                }
            } else if (q1 > base) {
                c[x] = q1 - c[R2];
                R2 = R1;
                R1 = x;
            } else {
                if (c[R2] == c[R1]) {
                    c[x] = c[R1];
                } else {
                    long long q2 = ask(L1, L2, x);
                    c[x] = q2 - c[L1];
                }
                R2 = x;
            }
        }
    }

    cout << '!';
    for (int i = 1; i <= n; ++i) {
        cout << ' ' << c[i];
    }
    cout << '\n';
    cout.flush();

    return 0;
}

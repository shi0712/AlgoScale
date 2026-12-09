#include <algorithm>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

static inline long long ceil_div2(long long x) {
    return x >= 0 ? (x + 1) / 2 : x / 2;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    string s;
    cin >> s;

    vector<int> c(n);
    long long T0[3] = {0, 0, 0}; // total ')' of each color
    long long T1[3] = {0, 0, 0}; // total '(' of each color
    for (int i = 0; i < n; ++i) {
        cin >> c[i];
        if (s[i] == '(') {
            ++T1[c[i]];
        } else {
            ++T0[c[i]];
        }
    }

    long long N12 = (T0[1] + T1[1]) + (T0[2] + T1[2]);
    long long N02 = (T0[0] + T1[0]) + (T0[2] + T1[2]);
    if ((N12 & 1) || (N02 & 1)) {
        cout << -1 << '\n';
        return 0;
    }

    const long long INF = (1LL << 60);
    long long MA[2][2][2][2];
    long long MB[2][2][2][2];
    for (int a = 0; a < 2; ++a)
        for (int b = 0; b < 2; ++b)
            for (int d = 0; d < 2; ++d)
                for (int e = 0; e < 2; ++e)
                    MA[a][b][d][e] = MB[a][b][d][e] = -INF;

    long long C[3] = {0, 0, 0};
    long long R[3] = {T1[0], T1[1], T1[2]};
    long long balA = 0, balB = 0;

    auto update = [&]() {
        long long hA = ceil_div2(-balA);
        for (int e1 = 0; e1 <= 1; ++e1) {
            long long b1 = hA - (1 - e1) * C[1];
            for (int e2 = 0; e2 <= 1; ++e2) {
                long long b2 = b1 - (1 - e2) * C[2];
                for (int f1 = 0; f1 <= 1; ++f1) {
                    long long b3 = b2 - f1 * R[1];
                    for (int f2 = 0; f2 <= 1; ++f2) {
                        long long val = b3 - f2 * R[2];
                        if (val > MA[e1][e2][f1][f2]) {
                            MA[e1][e2][f1][f2] = val;
                        }
                    }
                }
            }
        }

        long long hB = ceil_div2(-balB);
        for (int e0 = 0; e0 <= 1; ++e0) {
            long long b1 = hB - (1 - e0) * C[0];
            for (int e2 = 0; e2 <= 1; ++e2) {
                long long b2 = b1 - (1 - e2) * C[2];
                for (int f0 = 0; f0 <= 1; ++f0) {
                    long long b3 = b2 - f0 * R[0];
                    for (int f2 = 0; f2 <= 1; ++f2) {
                        long long val = b3 - f2 * R[2];
                        if (val > MB[e0][e2][f0][f2]) {
                            MB[e0][e2][f0][f2] = val;
                        }
                    }
                }
            }
        }
    };

    update(); // i = 0
    for (int i = 0; i < n; ++i) {
        int col = c[i];
        if (s[i] == '(') {
            --R[col];
            if (col == 1 || col == 2) ++balA;
            if (col == 0 || col == 2) ++balB;
        } else {
            ++C[col];
            if (col == 1 || col == 2) --balA;
            if (col == 0 || col == 2) --balB;
        }
        update(); // prefix 1..i+1
    }

    long long DA = -balA / 2;
    long long DB = -balB / 2;

    if (MA[0][0][0][0] > 0 || MA[1][1][1][1] > DA ||
        MB[0][0][0][0] > 0 || MB[1][1][1][1] > DB) {
        cout << -1 << '\n';
        return 0;
    }

    long long Pmin = max({0LL, MA[0][1][0][0], MB[0][1][0][0]});
    long long Pmax = min({T0[2], DA - MA[1][0][1][1], DB - MB[1][0][1][1]});
    long long Qmin = max({0LL, MA[1][1][1][0] - DA, MB[1][1][1][0] - DB});
    long long Qmax = min({T1[2], -MA[0][0][0][1], -MB[0][0][0][1]});
    long long Dmin = max(MA[0][1][0][1], MB[0][1][0][1]);
    long long Dmax = min(DA - MA[1][0][1][0], DB - MB[1][0][1][0]);

    long long A1 = max(0LL, MA[1][0][0][0]);
    long long A2 = MA[1][1][0][0];
    long long A3 = MA[1][0][0][1];
    long long A4 = max(DA, MA[1][1][0][1]);

    long long UA1 = min(T0[1], DA - MA[0][1][1][1]);
    long long UA2 = DA - MA[0][0][1][1];
    long long UA3 = DA - MA[0][1][1][0];
    long long UA4 = min(T1[1] + DA, DA - MA[0][0][1][0]);

    long long B1 = max(0LL, MB[1][0][0][0]);
    long long B2 = MB[1][1][0][0];
    long long B3 = MB[1][0][0][1];
    long long B4 = max(DB, MB[1][1][0][1]);

    long long UB1 = min(T0[0], DB - MB[0][1][1][1]);
    long long UB2 = DB - MB[0][0][1][1];
    long long UB3 = DB - MB[0][1][1][0];
    long long UB4 = min(T1[0] + DB, DB - MB[0][0][1][0]);

    long long ans = INF;

    for (long long p2 = Pmin; p2 <= Pmax; ++p2) {
        long long alpha1 = max(A1, A2 - p2);
        long long beta1  = max(A3, A4 - p2);
        long long gamma1 = min(UA1, UA2 - p2);
        long long delta1 = min(UA3, UA4 - p2);
        if (alpha1 > gamma1 || beta1 > delta1) continue;

        long long alpha0 = max(B1, B2 - p2);
        long long beta0  = max(B3, B4 - p2);
        long long gamma0 = min(UB1, UB2 - p2);
        long long delta0 = min(UB3, UB4 - p2);
        if (alpha0 > gamma0 || beta0 > delta0) continue;

        long long qL = max({Qmin, p2 - Dmax, alpha1 - delta1, alpha0 - delta0});
        long long qR = min({Qmax, p2 - Dmin, gamma1 - beta1, gamma0 - beta0});
        if (qL > qR) continue;

        long long best_q = min(alpha0 - beta0, alpha1 - beta1);
        long long q2 = clamp(best_q, qL, qR);

        long long p1 = max(alpha1, q2 + beta1);
        long long p0 = max(alpha0, q2 + beta0);
        long long cost = 2 * p0 + 2 * p1 + 3 * p2 - q2 - DA - DB;
        if (cost < ans) ans = cost;
    }

    if (ans == INF) {
        cout << -1 << '\n';
    } else {
        cout << ans << '\n';
    }

    return 0;
}

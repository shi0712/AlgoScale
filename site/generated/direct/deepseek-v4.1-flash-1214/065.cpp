#include <bits/stdc++.h>
using namespace std;

static const int MAXN = 2005;
static const int INF = 100000000;

int a[MAXN];
int dropA[MAXN];      // max(0, a[i-1] - a[i])
int prefDrop[MAXN];   // prefix sum of dropA
int m01[MAXN], m10[MAXN];

int parentD[MAXN], compL[MAXN], compR[MAXN];
int P00[MAXN], P01[MAXN], P10[MAXN], P11[MAXN];
int compDelta[MAXN];
unsigned char activePos[MAXN];

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int T;
    cin >> T;

    while (T--) {
        int n, m;
        cin >> n >> m;

        int M = -1, low = INT_MAX;
        for (int i = 1; i <= n; ++i) {
            cin >> a[i];
            M = max(M, a[i]);
            low = min(low, a[i]);
        }

        // Cost to make all values equal to M.
        int ans = M - a[1];
        dropA[1] = 0;
        prefDrop[1] = 0;

        for (int i = 2; i <= n; ++i) {
            dropA[i] = max(0, a[i - 1] - a[i]);
            ans += dropA[i];
            prefDrop[i] = prefDrop[i - 1] + dropA[i];
        }

        if (m == 1) {
            cout << ans << '\n';
            continue;
        }

        int V = M - low;
        if (V == 0) {
            cout << 0 << '\n';
            continue;
        }

        vector<int> order(n);
        iota(order.begin(), order.end(), 1);
        sort(order.begin(), order.end(), [&](int x, int y) {
            return a[x] < a[y];
        });

        /*
          Final values are p and p + D, with p < p + D.
          We may assume p <= M and D <= V.

          State s_i = 0 means final value p, s_i = 1 means final value p+D.
          Position i can have s_i = 0 only if a_i <= p.

          For fixed D, sweep p increasingly. Positions with a_i <= p become
          allowed to use state 0. Consecutive allowed positions form components.
          Each component is represented by a 2x2 min-plus matrix.
        */
        for (int D = 1; D <= V; ++D) {
            for (int k = 2; k <= n; ++k) {
                int diff = a[k - 1] - a[k];

                // Transition 0 -> 1
                int val01 = D + diff;
                m01[k] = max(0, val01);

                // Transition 1 -> 0
                m10[k] = max(0, dropA[k] - D);
            }

            memset(activePos, 0, sizeof(unsigned char) * (n + 2));

            int sumDelta = 0;
            int baseline = D + prefDrop[n];

            auto activate = [&](int k) {
                activePos[k] = 1;

                int ra = 0, rb = 0;

                if (k > 1 && activePos[k - 1]) {
                    int x = k - 1;
                    while (parentD[x] != x) {
                        parentD[x] = parentD[parentD[x]];
                        x = parentD[x];
                    }
                    ra = x;
                }

                if (k < n && activePos[k + 1]) {
                    int x = k + 1;
                    while (parentD[x] != x) {
                        parentD[x] = parentD[parentD[x]];
                        x = parentD[x];
                    }
                    rb = x;
                }

                int L = k, R = k;

                // Identity matrix for the newly activated singleton.
                int q00 = 0, q01 = INF, q10 = INF, q11 = 0;

                if (ra) {
                    L = compL[ra];
                    sumDelta -= compDelta[ra];

                    // q = P_left (*) M_k
                    int s = dropA[k];
                    int c01 = m01[k];
                    int c10 = m10[k];

                    int a00 = P00[ra], a01 = P01[ra];
                    int a10 = P10[ra], a11 = P11[ra];

                    q00 = min(a00 + s, a01 + c10);
                    q01 = min(a00 + c01, a01 + s);
                    q10 = min(a10 + s, a11 + c10);
                    q11 = min(a10 + c01, a11 + s);
                }

                if (rb) {
                    R = compR[rb];
                    sumDelta -= compDelta[rb];

                    // t = M_{k+1} (*) P_right
                    int s = dropA[k + 1];
                    int c01 = m01[k + 1];
                    int c10 = m10[k + 1];

                    int b00 = P00[rb], b01 = P01[rb];
                    int b10 = P10[rb], b11 = P11[rb];

                    int t00 = min(s + b00, c01 + b10);
                    int t01 = min(s + b01, c01 + b11);
                    int t10 = min(c10 + b00, s + b10);
                    int t11 = min(c10 + b01, s + b11);

                    if (ra) {
                        // q = q (*) t
                        int r00 = min(q00 + t00, q01 + t10);
                        int r01 = min(q00 + t01, q01 + t11);
                        int r10 = min(q10 + t00, q11 + t10);
                        int r11 = min(q10 + t01, q11 + t11);

                        q00 = r00;
                        q01 = r01;
                        q10 = r10;
                        q11 = r11;
                    } else {
                        q00 = t00;
                        q01 = t01;
                        q10 = t10;
                        q11 = t11;
                    }
                }

                parentD[k] = k;
                if (ra) parentD[ra] = k;
                if (rb) parentD[rb] = k;

                compL[k] = L;
                compR[k] = R;
                P00[k] = q00;
                P01[k] = q01;
                P10[k] = q10;
                P11[k] = q11;

                // Left boundary vector
                int lv0, lv1;
                if (L == 1) {
                    lv0 = 0;
                    lv1 = D;
                } else {
                    lv0 = m10[L];
                    lv1 = dropA[L];
                }

                // Right boundary vector
                int rv0, rv1;
                if (R == n) {
                    rv0 = 0;
                    rv1 = 0;
                } else {
                    rv0 = m01[R + 1];
                    rv1 = dropA[R + 1];
                }

                int tmp0 = min(lv0 + q00, lv1 + q10);
                int tmp1 = min(lv0 + q01, lv1 + q11);
                int componentCost = min(tmp0 + rv0, tmp1 + rv1);

                int base = lv1 + (prefDrop[R] - prefDrop[L]) + rv1;
                int delta = componentCost - base;

                compDelta[k] = delta;
                sumDelta += delta;
            };

            int C = M - D; // q = p + D >= M is required, so p >= C
            int idx = 0;

            // At p = C, all positions with a_i <= C are already allowed.
            while (idx < n && a[order[idx]] <= C) {
                activate(order[idx]);
                ++idx;
            }

            int curCost = C + baseline + sumDelta - a[1];
            ans = min(ans, curCost);

            if (ans > 0) {
                while (idx < n) {
                    int v = a[order[idx]];

                    do {
                        activate(order[idx]);
                        ++idx;
                    } while (idx < n && a[order[idx]] == v);

                    curCost = v + baseline + sumDelta - a[1];
                    ans = min(ans, curCost);

                    if (ans == 0) break;
                }
            }

            if (ans == 0) break;
        }

        cout << ans << '\n';
    }

    return 0;
}

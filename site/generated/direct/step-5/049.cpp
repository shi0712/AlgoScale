#include <bits/stdc++.h>
using namespace std;

using ll = long long;
static constexpr ll MOD = 998244353;

ll mod_pow(ll a, ll e) {
    ll r = 1;
    while (e > 0) {
        if (e & 1) r = r * a % MOD;
        a = a * a % MOD;
        e >>= 1;
    }
    return r;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int T;
    cin >> T;

    while (T--) {
        int n;
        cin >> n;
        vector<int> p(n);
        for (int &v : p) cin >> v;

        bool initially_sorted = true;
        for (int i = 0; i < n; ++i) {
            if (p[i] != i + 1) {
                initially_sorted = false;
                break;
            }
        }
        if (initially_sorted) {
            cout << 0 << '\n';
            continue;
        }

        // x = 1 / (n - 1), y = 1 + x.
        ll x = mod_pow(n - 1, MOD - 2);
        ll y = (x + 1) % MOD;
        ll x2 = x * x % MOD;
        ll y2 = y * y % MOD;

        auto norm = [](ll v) {
            v %= MOD;
            if (v < 0) v += MOD;
            return v;
        };

        ll twoY = 2 * y % MOD;
        ll coefC = norm(3 * y2 + 2 * y - 1);
        ll coefE = y * norm(y2 + 2 * y - 1) % MOD;
        ll coefF = norm(2 * y - 1) * y2 % MOD;

        ll num00 = 2 * x2 % MOD;
        ll num10 = norm(-(y + 1)) * x2 % MOD;
        ll num11 = 2 * y % MOD * x2 % MOD;

        int lim = n - 2;
        int stride = n + 1;

        // pref[Z][V] = sum_{U=0}^{Z} W[U][V].
        vector<int> pref((lim + 1) * stride, 0);
        vector<int> prev2(stride, 0), prev1(stride, 0), cur(stride, 0);

        auto addmul = [&](ll &z, ll c, int w) {
            if (w) z = (z + c * w) % MOD;
        };
        auto submul = [&](ll &z, ll c, int w) {
            if (w) {
                z = (z - c * w) % MOD;
                if (z < 0) z += MOD;
            }
        };

        for (int u = 0; u <= lim; ++u) {
            for (int v = 0; v <= lim; ++v) {
                ll val = 0;
                if (u == 0 && v == 0) val = num00;
                else if ((u == 1 && v == 0) || (u == 0 && v == 1)) val = num10;
                else if (u == 1 && v == 1) val = num11;

                if (u >= 1) addmul(val, twoY, prev1[v]);
                if (v >= 1) addmul(val, twoY, cur[v - 1]);
                if (u >= 2) submul(val, y2, prev2[v]);
                if (v >= 2) submul(val, y2, cur[v - 2]);
                if (u >= 1 && v >= 1) submul(val, coefC, prev1[v - 1]);
                if (u >= 2 && v >= 1) addmul(val, coefE, prev2[v - 1]);
                if (u >= 1 && v >= 2) addmul(val, coefE, prev1[v - 2]);
                if (u >= 2 && v >= 2) submul(val, coefF, prev2[v - 2]);

                cur[v] = (int)val;
            }

            for (int v = 0; v <= lim; ++v) {
                if (u == 0) {
                    pref[u * stride + v] = cur[v];
                } else {
                    int s = pref[(u - 1) * stride + v] + cur[v];
                    if (s >= MOD) s -= MOD;
                    pref[u * stride + v] = s;
                }
            }

            prev2.swap(prev1);
            prev1.swap(cur);
        }

        vector<ll> powY(n + 1), prefPowY(n + 1);
        vector<ll> rightMove(n + 1), leftMove(n + 1);

        powY[0] = 1;
        prefPowY[0] = 1;
        for (int i = 1; i <= n; ++i) {
            powY[i] = powY[i - 1] * y % MOD;
            prefPowY[i] = (prefPowY[i - 1] + powY[i]) % MOD;
        }

        for (int v = 2; v <= n; ++v) {
            rightMove[v] = x * powY[v - 2] % MOD;
        }
        for (int z = 2; z <= n; ++z) {
            leftMove[z] = x * prefPowY[z - 2] % MOD;
        }

        vector<char> seen(n + 1, false);
        vector<int> zerosBefore(n + 1, 0);

        int smallestUnseen = 1;
        int largestSeen = 0;
        ll sumH = 0;

        // Enumerate the state after the first operation with cut i.
        for (int i = 1; i < n; ++i) {
            int v = p[i - 1];
            seen[v] = true;
            largestSeen = max(largestSeen, v);

            while (smallestUnseen <= n && seen[smallestUnseen]) {
                ++smallestUnseen;
            }

            int l = smallestUnseen;
            int r = largestSeen;

            // The two runs are already globally sorted.
            if (l > r) continue;

            int z = 0;
            for (int b = l; b <= r; ++b) {
                zerosBefore[b] = z;
                if (!seen[b]) ++z;
            }

            ll H = 1;
            int onesFromRight = 0;

            for (int b = r; b >= l; --b) {
                if (!seen[b]) continue;
                ++onesFromRight;

                int zb = zerosBefore[b];
                ll term = 0;

                if (onesFromRight == 1) {
                    // This is the last 1. Pair it only with non-first zeros.
                    if (zb >= 2) term = leftMove[zb];
                } else {
                    // Pair the first zero with this 1.
                    term = rightMove[onesFromRight];
                    // Pair all remaining earlier zeros with this 1.
                    if (zb >= 2) {
                        int idx = (zb - 2) * stride + (onesFromRight - 2);
                        term += pref[idx];
                        if (term >= MOD) term -= MOD;
                    }
                }

                H += term;
                if (H >= MOD) H -= MOD;
            }

            sumH += H;
            if (sumH >= MOD) sumH -= MOD;
        }

        ll answer = (1 + x * sumH) % MOD;
        cout << answer << '\n';
    }

    return 0;
}

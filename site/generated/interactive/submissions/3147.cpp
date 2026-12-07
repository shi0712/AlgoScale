#include <bits/stdc++.h>
using namespace std;

using int64 = long long;

static int64 n, m;
static unordered_map<int64, int64> memo;

static int64 mod(int64 x, int64 modValue) {
    x %= modValue;
    if (x < 0) x += modValue;
    return x;
}

static int64 ask(int64 p) {
    p = mod(p, n);
    auto it = memo.find(p);
    if (it != memo.end()) return it->second;

    cout << "? " << p + 1 << endl;
    int64 d;
    if (!(cin >> d) || d < 0) exit(0);
    memo[p] = d;
    return d;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;
    m = (n - 1) / 2;

    int64 f0 = ask(0);
    int64 f1 = ask(1);
    int64 delta = f1 - f0;

    int64 a, b;

    if (delta == 1) {
        int64 s = n - f1;
        b = mod(1 - (m + 1 - s), n);
        a = mod(b - s, n);
    } else if (delta == -1) {
        int64 s = n - f0;
        b = mod(-m, n);
        a = mod(b - s, n);
    } else if (delta == 2 || delta == -2) {
        int64 origin, direction, q;
        if (delta == 2) {
            origin = 0;
            direction = 1;
            q = f0;
        } else {
            origin = 1;
            direction = -1;
            q = f1;
        }

        int64 minimumSeparation = (q & 1) ? 1 : 2;
        int64 z = m + 1 - (q + minimumSeparation) / 2;
        int64 raw = mod(origin + direction * z, n);
        int64 d = ask(raw);

        int64 s = n - d;
        int64 u = (q - s) / 2;
        int64 bNorm = mod(-u, n);
        int64 aNorm = mod(bNorm - s, n);

        a = mod(origin + direction * aNorm, n);
        b = mod(origin + direction * bNorm, n);
    } else {
        bool lowPlateau = f0 <= m;
        int64 s = lowPlateau ? f0 : n - f0;
        int64 highValue = n - s;
        int64 gap = m + 1 - s;

        int64 lo = 1;
        int64 hi = lowPlateau ? s : s - 1;
        int64 t = lo;

        while (lo < hi) {
            auto remaining = [&](int64 k) {
                int64 prefixEnd = min(hi, k - gap);
                int64 prefixCount = max<int64>(0, prefixEnd - lo + 1);
                int64 suffixStart = max(lo, k);
                int64 suffixCount = max<int64>(0, hi - suffixStart + 1);
                return max(prefixCount, suffixCount);
            };

            int64 k = (lo + hi + gap) / 2;
            k = min(k, hi);
            k = max(k, lo);
            if (k < hi && remaining(k + 1) < remaining(k)) ++k;

            int64 h;
            if (lowPlateau) {
                h = m + k;
            } else {
                h = m + 1 + k;
            }
            int64 d = ask(h);

            if (lowPlateau) {
                if (d == s) {
                    hi = min(hi, k - gap);
                } else if (d == highValue) {
                    lo = max(lo, k);
                } else {
                    int64 base = n + 1 - s - 2 * k;
                    t = (d - base) / 2;
                    break;
                }
            } else {
                if (d == s) {
                    lo = max(lo, k);
                } else if (d == highValue) {
                    hi = min(hi, k - gap);
                } else {
                    t = k - (d - s) / 2;
                    break;
                }
            }

            t = lo;
        }

        if (lowPlateau) {
            b = mod(t, n);
            a = mod(b - s, n);
        } else {
            b = mod(t - m, n);
            a = mod(b - s, n);
        }
    }

    cout << "! " << a + 1 << ' ' << b + 1 << endl;
    return 0;
}

#include <bits/stdc++.h>
using namespace std;

using ld = long double;

struct ComplexLD {
    ld x, y;
};

static inline ComplexLD operator+(const ComplexLD& a, const ComplexLD& b) {
    return {a.x + b.x, a.y + b.y};
}

static inline ComplexLD operator-(const ComplexLD& a, const ComplexLD& b) {
    return {a.x - b.x, a.y - b.y};
}

static inline ComplexLD operator*(const ComplexLD& a, const ComplexLD& b) {
    return {a.x * b.x - a.y * b.y, a.x * b.y + a.y * b.x};
}

static void fft(vector<ComplexLD>& a, const vector<ComplexLD>& roots, bool inverse) {
    const int n = (int)a.size();

    for (int i = 1, j = 0; i < n; ++i) {
        int bit = n >> 1;
        while (j & bit) {
            j ^= bit;
            bit >>= 1;
        }
        j ^= bit;
        if (i < j) swap(a[i], a[j]);
    }

    for (int len = 2; len <= n; len <<= 1) {
        int half = len >> 1;
        int step = n / len;

        for (int i = 0; i < n; i += len) {
            for (int j = 0; j < half; ++j) {
                ComplexLD w = roots[j * step];
                if (inverse) w.y = -w.y;

                ComplexLD u = a[i + j];
                ComplexLD z = a[i + j + half];

                ld vx = z.x * w.x - z.y * w.y;
                ld vy = z.x * w.y + z.y * w.x;

                a[i + j] = {u.x + vx, u.y + vy};
                a[i + j + half] = {u.x - vx, u.y - vy};
            }
        }
    }

    if (inverse) {
        ld inv_n = 1.0L / (ld)n;
        for (auto& z : a) {
            z.x *= inv_n;
            z.y *= inv_n;
        }
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, k;
    cin >> n >> k;

    vector<int> f(n);
    for (int i = 0; i < n; ++i) cin >> f[i];

    // If all entries except k are zero, setting f_k = 0 makes every DFT value zero.
    bool all_zero = true;
    for (int i = 0; i < n; ++i) {
        if (i != k && f[i] != 0) {
            all_zero = false;
            break;
        }
    }

    if (all_zero) {
        cout << "0.0\n";
        return 0;
    }

    const ld PI = acosl(-1.0L);

    // Rotate indices so that the modifiable entry becomes index 0.
    // Compute the DFT with that entry temporarily set to 0.
    int m = 1;
    while (m < 2 * n - 1) m <<= 1;

    // roots[j] = exp(-2*pi*i*j/m), 0 <= j < m/2
    vector<ComplexLD> roots(m / 2);
    for (int j = 0; j < m / 2; ++j) {
        ld angle = -2.0L * PI * (ld)j / (ld)m;
        roots[j] = {cosl(angle), sinl(angle)};
    }

    // chirp[r] = exp(+i*pi*r^2/n)
    vector<ld> chirp_cos(n), chirp_sin(n);
    long long period = 2LL * n;
    for (int r = 0; r < n; ++r) {
        long long rem = ((long long)r * r) % period;
        ld angle = PI * (ld)rem / (ld)n;
        chirp_cos[r] = cosl(angle);
        chirp_sin[r] = sinl(angle);
    }

    vector<ComplexLD> a(m, {0.0L, 0.0L});
    vector<ComplexLD> b(m, {0.0L, 0.0L});

    // a[r] = g[r] * exp(-i*pi*r^2/n), with g[0] = 0.
    for (int r = 1; r < n; ++r) {
        int idx = k + r;
        if (idx >= n) idx -= n;

        ld val = (ld)f[idx];
        a[r] = {val * chirp_cos[r], -val * chirp_sin[r]};
    }

    // b[j] = exp(+i*pi*j^2/n), also for negative indices.
    b[0] = {chirp_cos[0], chirp_sin[0]};
    for (int j = 1; j < n; ++j) {
        ComplexLD z = {chirp_cos[j], chirp_sin[j]};
        b[j] = z;
        b[m - j] = z;
    }

    fft(a, roots, false);
    fft(b, roots, false);

    for (int i = 0; i < m; ++i) {
        a[i] = a[i] * b[i];
    }

    fft(a, roots, true);

    // Obtain A_t = DFT of the rotated array with its zero-th entry set to zero.
    vector<ld> U(n), V(n);
    for (int t = 0; t < n; ++t) {
        ld ct = chirp_cos[t];
        ld st = chirp_sin[t];
        ld cx = a[t].x;
        ld cy = a[t].y;

        // Multiply by exp(-i*pi*t^2/n) = ct - i*st.
        U[t] = cx * ct + cy * st;
        V[t] = cy * ct - cx * st;
    }

    // Choose integer x minimizing max_t |A_t + x|.
    // Equivalently minimize max_t ((U_t + x)^2 + V_t^2), a convex function of x.
    auto evaluate = [&](long long x) -> ld {
        ld xl = (ld)x;
        ld best = 0.0L;
        for (int t = 0; t < n; ++t) {
            ld dx = U[t] + xl;
            ld val = dx * dx + V[t] * V[t];
            if (val > best) best = val;
        }
        return best;
    };

    ld max_abs_u = 0.0L;
    for (int t = 0; t < n; ++t) {
        ld v = fabsl(U[t]);
        if (v > max_abs_u) max_abs_u = v;
    }

    long long bound = (long long)ceill(max_abs_u) + 10;
    long long left = -bound;
    long long right = bound;

    // Binary search on the discrete convex sequence.
    while (left < right) {
        long long mid = left + (right - left) / 2;
        ld f0 = evaluate(mid);
        ld f1 = evaluate(mid + 1);

        if (f0 <= f1) {
            right = mid;
        } else {
            left = mid + 1;
        }
    }

    ld best_sq = evaluate(left);
    for (long long x = left - 3; x <= left + 3; ++x) {
        best_sq = min(best_sq, evaluate(x));
    }

    ld answer = sqrtl(max((ld)0.0L, best_sq));

    cout << setprecision(20) << answer << '\n';
    return 0;
}

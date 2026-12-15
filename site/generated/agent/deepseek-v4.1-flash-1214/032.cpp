#include <bits/stdc++.h>
using namespace std;

using ld = long double;

struct C {
    ld x, y;
    C(ld x_ = 0, ld y_ = 0) : x(x_), y(y_) {}
};

static inline C operator+(const C& a, const C& b) { return C(a.x + b.x, a.y + b.y); }
static inline C operator-(const C& a, const C& b) { return C(a.x - b.x, a.y - b.y); }
static inline C operator*(const C& a, const C& b) {
    return C(a.x * b.x - a.y * b.y, a.x * b.y + a.y * b.x);
}

static const ld PI = acosl(-1.0L);

void fft(vector<C>& a, bool invert) {
    int n = (int)a.size();
    for (int i = 1, j = 0; i < n; ++i) {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) swap(a[i], a[j]);
    }
    for (int len = 2; len <= n; len <<= 1) {
        ld ang = 2.0L * PI / (ld)len * (invert ? 1.0L : -1.0L);
        C wlen(cosl(ang), sinl(ang));
        int half = len >> 1;
        for (int i = 0; i < n; i += len) {
            C w(1.0L, 0.0L);
            for (int j = 0; j < half; ++j) {
                C u = a[i + j];
                C v = a[i + j + half] * w;
                a[i + j] = u + v;
                a[i + j + half] = u - v;
                w = w * wlen;
            }
        }
    }
    if (invert) {
        ld invn = 1.0L / (ld)n;
        for (int i = 0; i < n; ++i) {
            a[i].x *= invn;
            a[i].y *= invn;
        }
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, k;
    if (!(cin >> n >> k)) return 0;
    vector<long long> f(n);
    for (int i = 0; i < n; ++i) cin >> f[i];

    if (n == 1) {
        cout << "0.0\n";
        return 0;
    }

    // a[d] = f[(k + d) mod n] for d = 1..n-1, and a[0] = 0.
    // B_t = DFT(a)_t = sum_{s != k} f_s * exp(-2*pi*i*(s-k)*t/n).
    // Replacing f_k with integer m gives max_t |m + B_t|.
    vector<ld> a(n, 0.0L);
    for (int d = 1; d < n; ++d) {
        a[d] = (ld)f[(k + d) % n];
    }

    int M = 1;
    while (M < 2 * n - 1) M <<= 1;

    // Precompute chirp c[j] = exp(-pi*i*j^2/n), and its conjugate v[j].
    vector<C> chirp(n);
    for (int j = 0; j < n; ++j) {
        long long jj = (1LL * j * j) % (2LL * n);
        ld ang = PI * (ld)jj / (ld)n;
        chirp[j] = C(cosl(ang), -sinl(ang));
    }

    vector<C> A(M), B(M);
    for (int d = 0; d < n; ++d) {
        A[d] = C(a[d] * chirp[d].x, a[d] * chirp[d].y);
    }
    B[0] = C(1.0L, 0.0L);
    for (int j = 1; j < n; ++j) {
        C v(chirp[j].x, -chirp[j].y); // conjugate = exp(+pi*i*j^2/n)
        B[j] = v;
        B[M - j] = v;
    }

    fft(A, false);
    fft(B, false);
    for (int i = 0; i < M; ++i) A[i] = A[i] * B[i];
    fft(A, true);

    vector<ld> x(n), y(n);
    ld minx = 1e100L, maxx = -1e100L;
    for (int t = 0; t < n; ++t) {
        // B_t = A[t] * chirp[t]
        C bt = A[t] * chirp[t];
        x[t] = bt.x;
        y[t] = bt.y;
        if (bt.x < minx) minx = bt.x;
        if (bt.x > maxx) maxx = bt.x;
    }

    auto Q = [&](long long m) -> ld {
        ld mm = (ld)m;
        ld best = -1.0L;
        for (int t = 0; t < n; ++t) {
            ld dx = mm + x[t];
            ld val = dx * dx + y[t] * y[t];
            if (val > best) best = val;
        }
        return best;
    };

    long long lo = (long long)floorl(-maxx) - 2;
    long long hi = (long long)ceill(-minx) + 2;
    if (lo > hi) swap(lo, hi);

    // Discrete convex binary search for the integer minimizer.
    while (lo < hi) {
        long long mid = lo + (hi - lo) / 2;
        if (Q(mid) <= Q(mid + 1))
            hi = mid;
        else
            lo = mid + 1;
    }

    // Check a small neighborhood for robustness against roundoff.
    ld bestQ = Q(lo);
    for (long long m = lo - 3; m <= lo + 3; ++m) {
        ld v = Q(m);
        if (v < bestQ) bestQ = v;
    }

    ld ans = sqrtl(max((ld)0.0L, bestQ));
    cout << fixed << setprecision(15) << ans << '\n';
    return 0;
}

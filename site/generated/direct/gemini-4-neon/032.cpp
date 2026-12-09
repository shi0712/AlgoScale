#include <algorithm>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <utility>
#include <vector>

using namespace std;

struct Complex {
    long double re, im;
    Complex operator+(const Complex& o) const { return {re + o.re, im + o.im}; }
    Complex operator-(const Complex& o) const { return {re - o.re, im - o.im}; }
    Complex operator*(const Complex& o) const {
        return {re * o.re - im * o.im, re * o.im + im * o.re};
    }
    Complex conj() const { return {re, -im}; }
};

void fft(vector<Complex>& a, const vector<Complex>& w, const vector<int>& rev) {
    int N = static_cast<int>(a.size());
    for (int i = 0; i < N; ++i) {
        if (i < rev[i]) {
            swap(a[i], a[rev[i]]);
        }
    }
    for (int half = 1; half < N; half <<= 1) {
        int step = half << 1;
        for (int i = 0; i < N; i += step) {
            for (int j = 0; j < half; ++j) {
                Complex u = a[i + j];
                Complex v = a[i + j + half] * w[half + j];
                a[i + j] = u + v;
                a[i + j + half] = u - v;
            }
        }
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, k;
    if (!(cin >> n >> k)) {
        return 0;
    }

    vector<int> f(n);
    for (int i = 0; i < n; ++i) {
        cin >> f[i];
    }

    if (n == 1) {
        cout << fixed << setprecision(12) << 0.0L << '\n';
        return 0;
    }

    constexpr long double PI = 3.141592653589793238462643383279502884L;

    int N = 1;
    int logN = 0;
    while (N < 2 * n - 1) {
        N <<= 1;
        ++logN;
    }

    vector<int> rev(N, 0);
    for (int i = 0; i < N; ++i) {
        rev[i] = (rev[i >> 1] >> 1) | ((i & 1) << (logN - 1));
    }

    vector<Complex> w(N);
    int halfN = N >> 1;
    int quarter = N >> 2;
    long double angle_step = (2.0L * PI) / static_cast<long double>(N);
    for (int j = 0; j < quarter; ++j) {
        long double ang = angle_step * static_cast<long double>(j);
        long double c = cosl(ang);
        long double s = sinl(ang);
        w[halfN + j] = {c, s};
        w[halfN + quarter + j] = {-s, c};
    }
    for (int half = quarter; half >= 1; half >>= 1) {
        for (int j = 0; j < half; ++j) {
            w[half + j] = w[(half << 1) + (j << 1)];
        }
    }

    vector<Complex> W(n);
    long long mod = 2LL * n;
    long double pi_over_n = PI / static_cast<long double>(n);
    for (int m = 0; m < n; ++m) {
        long long q = (1LL * m * m) % mod;
        long double ang = pi_over_n * static_cast<long double>(q);
        W[m] = {cosl(ang), sinl(ang)};
    }

    vector<Complex> A(N, {0.0L, 0.0L});
    vector<Complex> C(N, {0.0L, 0.0L});
    for (int r = 1; r < n; ++r) {
        int s = r + k;
        if (s >= n) s -= n;
        long double hr = static_cast<long double>(f[s]);
        A[r] = {hr * W[r].re, -hr * W[r].im};
    }
    C[0] = W[0];
    for (int d = 1; d < n; ++d) {
        C[d] = W[d];
        C[N - d] = W[d];
    }

    fft(A, w, rev);
    fft(C, w, rev);
    for (int i = 0; i < N; ++i) {
        A[i] = A[i] * C[i];
    }
    fft(A, w, rev);
    reverse(A.begin() + 1, A.end());

    long double invN = 1.0L / static_cast<long double>(N);
    vector<long double> u(n), v2(n);
    long double min_u = 1e100L, max_u = -1e100L;
    for (int t = 0; t < n; ++t) {
        Complex y = {A[t].re * invN, A[t].im * invN};
        Complex b = y * W[t].conj();
        u[t] = b.re;
        v2[t] = b.im * b.im;
        if (u[t] < min_u) min_u = u[t];
        if (u[t] > max_u) max_u = u[t];
    }

    auto evalG2 = [&](long long x) -> pair<long double, long double> {
        long double g0 = 0.0L, g1 = 0.0L;
        long double fx0 = static_cast<long double>(x);
        long double fx1 = static_cast<long double>(x + 1);
        for (int t = 0; t < n; ++t) {
            long double d0 = fx0 + u[t];
            long double val0 = d0 * d0 + v2[t];
            if (val0 > g0) g0 = val0;

            long double d1 = fx1 + u[t];
            long double val1 = d1 * d1 + v2[t];
            if (val1 > g1) g1 = val1;
        }
        return {g0, g1};
    };

    long long L = static_cast<long long>(floorl(-max_u)) - 1;
    long long R = static_cast<long long>(ceill(-min_u)) + 1;
    while (L < R) {
        long long mid = L + (R - L) / 2;
        auto [g0, g1] = evalG2(mid);
        if (g0 <= g1) {
            R = mid;
        } else {
            L = mid + 1;
        }
    }

    long double best = 1e100L;
    for (long long x = L - 2; x <= L + 2; ++x) {
        long double cur = 0.0L;
        long double fx = static_cast<long double>(x);
        for (int t = 0; t < n; ++t) {
            long double dx = fx + u[t];
            long double val = dx * dx + v2[t];
            if (val > cur) cur = val;
        }
        if (cur < best) best = cur;
    }

    cout << fixed << setprecision(12) << sqrtl(best) << '\n';
    return 0;
}

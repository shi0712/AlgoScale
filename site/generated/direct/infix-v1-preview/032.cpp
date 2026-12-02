#include <iostream>
#include <vector>
#include <cmath>
#include <iomanip>
#include <algorithm>

using namespace std;

const long double PI = acosl(-1.0L);

struct Complex {
    long double re, im;
    Complex(long double r = 0, long double i = 0) : re(r), im(i) {}
    Complex operator+(const Complex& o) const { return Complex(re + o.re, im + o.im); }
    Complex operator-(const Complex& o) const { return Complex(re - o.re, im - o.im); }
    Complex operator*(const Complex& o) const {
        return Complex(re * o.re - im * o.im, re * o.im + im * o.re);
    }
    Complex& operator*=(const Complex& o) {
        long double r = re * o.re - im * o.im;
        im = re * o.im + im * o.re;
        re = r;
        return *this;
    }
    Complex& operator/=(long double d) {
        re /= d;
        im /= d;
        return *this;
    }
};

void fft(vector<Complex>& a, bool invert) {
    int n = a.size();
    for (int i = 1, j = 0; i < n; i++) {
        int bit = n >> 1;
        for (; j & bit; bit >>= 1) j ^= bit;
        j ^= bit;
        if (i < j) swap(a[i], a[j]);
    }
    for (int len = 2; len <= n; len <<= 1) {
        long double ang = 2 * PI / len * (invert ? 1 : -1);
        Complex wlen(cosl(ang), sinl(ang));
        for (int i = 0; i < n; i += len) {
            Complex w(1);
            for (int j = 0; j < len / 2; j++) {
                Complex u = a[i + j];
                Complex v = a[i + j + len / 2] * w;
                a[i + j] = u + v;
                a[i + j + len / 2] = u - v;
                w *= wlen;
            }
        }
    }
    if (invert) {
        for (auto& x : a) x /= n;
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, k;
    cin >> n >> k;
    vector<long double> f(n);
    for (int i = 0; i < n; i++) {
        int val;
        cin >> val;
        f[i] = val;
    }

    // If all entries except possibly f_k are zero, we can set f_k = 0
    // and make the whole DFT zero.
    bool zero_case = true;
    for (int i = 0; i < n; i++) {
        if (i != k && f[i] != 0) {
            zero_case = false;
            break;
        }
    }
    if (zero_case) {
        cout << "0.0" << endl;
        return 0;
    }

    // Bluestein's algorithm for arbitrary-length DFT
    int N = 1;
    while (N < 2 * n - 1) N <<= 1;
    vector<Complex> A(N, 0), B(N, 0);

    // A_j = f[j] * exp(-π i j^2 / n)
    Complex a(1, 0);
    Complex inc(cosl(-PI / n), sinl(-PI / n));
    Complex step(cosl(-2 * PI / n), sinl(-2 * PI / n));
    for (int j = 0; j < n; j++) {
        A[j] = Complex(f[j], 0) * a;
        a = a * inc;
        inc = inc * step;
    }

    // B_m = exp(π i m^2 / n) for m = 0..n-1, mirrored for negative m
    Complex b(1, 0);
    Complex inc_b(cosl(PI / n), sinl(PI / n));
    Complex step_b(cosl(2 * PI / n), sinl(2 * PI / n));
    for (int m = 0; m < n; m++) {
        B[m + (n - 1)] = b;
        b = b * inc_b;
        inc_b = inc_b * step_b;
    }
    for (int m = 1; m < n; m++) {
        B[(n - 1) - m] = B[(n - 1) + m];
    }

    fft(A, false);
    fft(B, false);
    for (int i = 0; i < N; i++) A[i] = A[i] * B[i];
    fft(A, true);

    // F_k = exp(-π i k^2 / n) * C[k + n - 1]
    vector<Complex> F(n);
    Complex c(1, 0);
    Complex inc_c(cosl(-PI / n), sinl(-PI / n));
    Complex step_c(cosl(-2 * PI / n), sinl(-2 * PI / n));
    for (int k = 0; k < n; k++) {
        F[k] = c * A[k + n - 1];
        c = c * inc_c;
        inc_c = inc_c * step_c;
    }

    // z_t = -F_t * exp(2π i k t / n)
    Complex w1(cosl(2 * PI * k / n), sinl(2 * PI * k / n));
    Complex w(1, 0);
    vector<double> x(n), y(n), y_sq(n);
    double max_F = 0;
    for (int t = 0; t < n; t++) {
        Complex z = F[t] * w;
        z.re = -z.re;
        z.im = -z.im;
        x[t] = (double)z.re;
        y[t] = (double)z.im;
        y_sq[t] = y[t] * y[t];
        double mag = sqrt((double)(z.re * z.re + z.im * z.im));
        if (mag > max_F) max_F = mag;
        w = w * w1;
    }

    // Binary search on the answer R
    double lo = 1.0;
    double hi = max_F;
    for (int iter = 0; iter < 70; iter++) {
        double mid = (lo + hi) / 2;
        double mid_sq = mid * mid;
        bool feasible = true;
        double lower = -1e30, upper = 1e30;
        for (int t = 0; t < n; t++) {
            if (fabs(y[t]) > mid + 1e-12) {
                feasible = false;
                break;
            }
            double val = mid_sq - y_sq[t];
            if (val < 0) val = 0;
            double sqrt_val = sqrt(val);
            double L = x[t] - sqrt_val;
            double U = x[t] + sqrt_val;
            if (L > lower) lower = L;
            if (U < upper) upper = U;
            if (lower > upper + 1e-12) {
                feasible = false;
                break;
            }
        }
        if (feasible) {
            double d_ceil = ceil(lower - 1e-12);
            if (d_ceil <= upper + 1e-12) {
                feasible = true;
            } else {
                feasible = false;
            }
        }
        if (feasible) hi = mid;
        else lo = mid;
    }

    cout << fixed << setprecision(10) << hi << endl;
    return 0;
}

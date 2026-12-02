#include <bits/stdc++.h>
using namespace std;

bool query(long long x, long long y) {
    cout << "? " << x << " " << y << endl;
    string s;
    cin >> s;
    if (s == "-1") exit(0);
    return s == "true";
}

long long findLeft(long long x, long long y, long long N) {
    long long k = 1;
    while (true) {
        if (x - k < 1) {
            return 1;
        }
        if (!query(x - k, y)) {
            long long lo = k / 2;
            long long hi = k;
            while (hi - lo > 1) {
                long long mid = (lo + hi) / 2;
                if (!query(x - mid, y)) {
                    hi = mid;
                } else {
                    lo = mid;
                }
            }
            return x - hi + 1;
        }
        k *= 2;
    }
}

long long findRight(long long x, long long y, long long N) {
    long long k = 1;
    while (true) {
        if (x + k > N) {
            return N;
        }
        if (!query(x + k, y)) {
            long long lo = k / 2;
            long long hi = k;
            while (hi - lo > 1) {
                long long mid = (lo + hi) / 2;
                if (!query(x + mid, y)) {
                    hi = mid;
                } else {
                    lo = mid;
                }
            }
            return x + hi - 1;
        }
        k *= 2;
    }
}

long long findBottom(long long x, long long y, long long N) {
    long long k = 1;
    while (true) {
        if (y - k < 1) {
            return 1;
        }
        if (!query(x, y - k)) {
            long long lo = k / 2;
            long long hi = k;
            while (hi - lo > 1) {
                long long mid = (lo + hi) / 2;
                if (!query(x, y - mid)) {
                    hi = mid;
                } else {
                    lo = mid;
                }
            }
            return y - hi + 1;
        }
        k *= 2;
    }
}

long long findTop(long long x, long long y, long long N) {
    long long k = 1;
    while (true) {
        if (y + k > N) {
            return N;
        }
        if (!query(x, y + k)) {
            long long lo = k / 2;
            long long hi = k;
            while (hi - lo > 1) {
                long long mid = (lo + hi) / 2;
                if (!query(x, y + mid)) {
                    hi = mid;
                } else {
                    lo = mid;
                }
            }
            return y + hi - 1;
        }
        k *= 2;
    }
}

int main() {
    long long N, X0, Y0;
    cin >> N >> X0 >> Y0;

    long long L0 = findLeft(X0, Y0, N);
    long long R0 = findRight(X0, Y0, N);
    long long M = R0 - L0 + 1;

    long long L = L0;
    while (true) {
        long long nextL = L - 2 * M;
        if (nextL < 1) break;
        if (query(nextL, Y0)) {
            L = nextL;
        } else {
            break;
        }
    }

    long long R = R0;
    while (true) {
        long long nextR = R + 2 * M;
        if (nextR > N) break;
        if (query(nextR, Y0)) {
            R = nextR;
        } else {
            break;
        }
    }

    long long Cx = (L + R) / 2;

    long long B0 = findBottom(X0, Y0, N);
    long long T0 = findTop(X0, Y0, N);

    long long B = B0;
    while (true) {
        long long nextB = B - 2 * M;
        if (nextB < 1) break;
        if (query(X0, nextB)) {
            B = nextB;
        } else {
            break;
        }
    }

    long long T = T0;
    while (true) {
        long long nextT = T + 2 * M;
        if (nextT > N) break;
        if (query(X0, nextT)) {
            T = nextT;
        } else {
            break;
        }
    }

    long long Cy = (B + T) / 2;

    cout << "! " << Cx << " " << Cy << endl;

    return 0;
}

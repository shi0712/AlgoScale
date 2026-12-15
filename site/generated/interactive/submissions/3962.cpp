#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    auto finish = [&](int x, int y) {
        cout << "! " << x << ' ' << y << '\n' << flush;
        int r;
        if (cin >> r) {
            if (r == -1) exit(0);
        }
        exit(0);
    };

    if (n == 2) {
        finish(1, 2);
    }

    uint64_t seed = chrono::steady_clock::now().time_since_epoch().count();
    seed ^= (uint64_t)random_device{}() << 32;
    mt19937_64 rng(seed);

    vector<int> ord(n);
    iota(ord.begin(), ord.end(), 1);
    shuffle(ord.begin(), ord.end(), rng);

    auto ask = [&](int i, int j) -> int {
        cout << "? " << i << ' ' << j << '\n' << flush;
        int x;
        if (!(cin >> x)) exit(0);
        if (x == -1) exit(0);
        return x;
    };

    // Active pair: (a,b), with g = gcd(p_a, p_b) known.
    int a = ord[0], b = ord[1];
    int g = ask(a, b);
    if (2 * g >= n) finish(a, b);

    for (int idx = 2; idx < n; ++idx) {
        int c = ord[idx];
        int h = ask(a, c);
        if (2 * h >= n) finish(a, c);

        if (h < g) {
            // c is non-zero; keep (a,b). Randomize orientation.
            if (rng() & 1) swap(a, b);
        } else if (h > g) {
            // b is non-zero; new pair is (a,c) with gcd h.
            if (rng() & 1) {
                b = c;
            } else {
                b = a;
                a = c;
            }
            g = h;
        } else {
            // h == g: a is non-zero; new pair is (b,c).
            if (idx == n - 1) {
                // All elements processed; zero is in {b,c}.
                finish(b, c);
            }
            int g2 = ask(b, c);
            if (2 * g2 >= n) finish(b, c);
            if (rng() & 1) {
                a = b;
                b = c;
            } else {
                a = c;
                // b stays b
            }
            g = g2;
        }
    }

    finish(a, b);
    return 0;
}

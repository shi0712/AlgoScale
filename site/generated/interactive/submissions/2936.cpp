#include <bits/stdc++.h>
using namespace std;

using int64 = long long;

static int64 n, m;
static map<int64, int64> known;

static int64 norm(int64 x) {
    x %= n;
    if (x < 0) x += n;
    return x;
}

static int64 cycleDistance(int64 a, int64 b) {
    int64 d = llabs(norm(a) - norm(b));
    return min(d, n - d);
}

static int64 ask(int64 x) {
    x = norm(x);

    auto it = known.find(x);
    if (it != known.end()) return it->second;

    cout << "? " << x + 1 << endl;

    int64 result;
    if (!(cin >> result)) exit(0);
    if (result < 0) exit(0);

    known[x] = result;
    return result;
}

[[noreturn]] static void answer(int64 a, int64 b) {
    a = norm(a);
    b = norm(b);
    cout << "! " << a + 1 << ' ' << b + 1 << endl;
    exit(0);
}

static bool inInterval(int64 x, int64 lo, int64 len) {
    return norm(x - lo) < len;
}

static void solveFromSum(int64 sum) {
    sum = norm(sum);
    int64 inverseTwo = (n + 1) / 2;
    int64 midpoint =
        static_cast<int64>((__int128)sum * inverseTwo % n);

    int64 value = ask(midpoint);
    int64 radius = value / 2;
    answer(midpoint - radius, midpoint + radius);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;
    m = (n - 1) / 2;

    const int64 x = 0;
    int64 f0 = ask(x);

    if (f0 == n - 1) {
        answer(x - m, x + m);
    }

    if (f0 == 2 && n >= 7) {
        int64 p = norm(x + 2);
        int64 value = ask(p);

        for (int64 offset = 0; offset <= 2; ++offset) {
            int64 a = norm(x - offset);
            int64 expected =
                cycleDistance(p, a) + cycleDistance(p, a + 2);
            if (expected == value) {
                answer(a, a + 2);
            }
        }
        return 0;
    }

    int64 f1 = ask(x + 1);
    int64 delta = f1 - f0;

    if (delta == 1) {
        int64 k = n - 1 - f0;
        int64 a = x - m;
        answer(a, a + k);
    }

    if (delta == -1) {
        int64 k = n - f0;
        int64 a = x - m - k;
        answer(a, a + k);
    }

    if (delta == 2) {
        int64 upper = min({m, f0, n - 3 - f0});
        int64 first = (f0 & 1LL) ? 1 : 2;

        if (upper >= first && upper < first + 2) {
            int64 k = first;
            int64 a = x - (f0 + k) / 2;
            answer(a, a + k);
        }

        solveFromSum(2 * x - f0);
    }

    if (delta == -2) {
        int64 upper = min({m, f0 - 2, n - 1 - f0});
        int64 first = (f0 & 1LL) ? 1 : 2;

        if (upper >= first && upper < first + 2) {
            int64 k = first;
            int64 a = x + (f0 - k) / 2;
            answer(a, a + k);
        }

        solveFromSum(2 * x + f0);
    }

    if (delta != 0) return 0;

    int64 k, lo, len;

    if (f0 <= m) {
        k = f0;
        lo = norm(x + 1 - k);
        len = k;
    } else {
        k = n - f0;
        lo = norm(x + 1 - m - k);
        len = k - 1;
    }

    int64 gap = m - k;

    while (len > 1) {
        int64 leftBucket = 0;
        if (len > gap) {
            leftBucket = (len - gap + 1) / 2;
        }

        int64 p = norm(lo + leftBucket - 1);
        int64 value = ask(p);

        if (value == k) {
            len = leftBucket;
        } else if (value == n - k) {
            lo = norm(lo + leftBucket + gap);
            len -= leftBucket + gap;
        } else {
            int64 u = (value - k) / 2;
            int64 candidate1 = norm(p + u);
            int64 candidate2 = norm(p - k - u);

            int64 a = inInterval(candidate1, lo, len)
                          ? candidate1
                          : candidate2;
            answer(a, a + k);
        }
    }

    answer(lo, lo + k);
}

#include <bits/stdc++.h>
using namespace std;

using u64 = uint64_t;
using u128 = unsigned __int128;
using ld = long double;

u64 N, A, B;

u128 zeroValue(u64 d) {
    return (u128)d * ((u128)A * d + 2 * (u128)B);
}

u128 minValue(u64 d) {
    return zeroValue(d) + (u128)2 * A * d;
}

u128 maxValue(u64 d) {
    return (u128)d *
           ((u128)A * (2 * (u128)N - d) + 2 * (u128)B);
}

// Largest d in [0, N-1] such that the chosen increasing quadratic is <= X.
// mode 0: zeroValue, mode 1: maxValue.
u64 lastLE(u128 X, int mode) {
    u64 lo = 0, hi = N - 1, ans = 0;
    while (lo <= hi) {
        u64 mid = lo + (hi - lo) / 2;
        u128 v = (mode == 0 ? zeroValue(mid) : maxValue(mid));
        if (v <= X) {
            ans = mid;
            lo = mid + 1;
        } else {
            if (mid == 0) break;
            hi = mid - 1;
        }
    }
    return ans;
}

ld harmonic(u64 n) {
    if (n == 0) return 0.0L;

    if (n < 1000) {
        ld result = 0.0L;
        for (u64 i = 1; i <= n; ++i) {
            result += 1.0L / (ld)i;
        }
        return result;
    }

    const ld gamma = 0.577215664901532860606512090082402431L;
    ld x = (ld)n;
    ld x2 = x * x;
    ld x4 = x2 * x2;
    ld x6 = x4 * x2;
    ld x8 = x4 * x4;
    ld x10 = x8 * x2;

    return logl(x) + gamma
         + 1.0L / (2.0L * x)
         - 1.0L / (12.0L * x2)
         + 1.0L / (120.0L * x4)
         - 1.0L / (252.0L * x6)
         + 1.0L / (240.0L * x8)
         - 1.0L / (132.0L * x10);
}

// Continuous approximation of the number of values <= X.
ld approximateCount(u128 X) {
    u64 S = lastLE(X, 1);
    u64 D = lastLE(X, 0);

    ld total = (ld)N * (ld)(N - 1) / 2.0L;

    u128 saturated =
        (u128)S * N - (u128)S * (S + 1) / 2;

    ld result = (ld)saturated;

    if (D > S) {
        ld hD = harmonic(D);
        ld hS = harmonic(S);

        result += (ld)X / (2.0L * (ld)A) * (hD - hS);
        result -= ((ld)D * (ld)(D + 1)
                 - (ld)S * (ld)(S + 1)) / 4.0L;
        result -= (ld)B / (ld)A * (ld)(D - S);
    }

    if (result < 0) result = 0;
    if (result > total) result = total;
    return result;
}

// Fast exact floor(num / den), where the quotient is known to fit in u64.
u64 div128by64(u128 num, u64 den) {
    u64 high = (u64)(num >> 64);
    if (high == 0) {
        return (u64)num / den;
    }

    u64 q = (u64)((ld)num / (ld)den);
    u128 prod = (u128)q * den;

    while (prod > num) {
        --q;
        prod -= den;
    }
    while (prod + den <= num) {
        ++q;
        prod += den;
    }
    return q;
}

u64 partialRows(u128 X) {
    u64 S = lastLE(X, 1);
    u64 D = lastLE(X, 0);
    return D >= S ? D - S : 0;
}

// Exact number of ladder numerators <= X.
u128 exactCount(u128 X) {
    u64 S = lastLE(X, 1);
    u64 D = lastLE(X, 0);

    u128 result =
        (u128)S * N - (u128)S * (S + 1) / 2;

    if (D <= S) return result;

    u64 d = S + 1;
    u128 z = zeroValue(d);
    u64 den = 2 * A * d;
    const u64 denIncrement = 2 * A;

    for (; d <= D; ++d) {
        result += div128by64(X - z, den);

        u128 zIncrement =
            (u128)A * (2 * (u128)d + 1) + 2 * (u128)B;
        z += zIncrement;
        den += denIncrement;
    }

    return result;
}

string toDecimal(u128 x) {
    if (x == 0) return "0";
    string s;
    while (x != 0) {
        s.push_back(char('0' + (int)(x % 10)));
        x /= 10;
    }
    reverse(s.begin(), s.end());
    return s;
}

#pragma pack(push, 1)
struct Cell12 {
    u64 t;
    uint32_t d;
};
#pragma pack(pop)

struct Cell16 {
    u64 t;
    u64 d;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    u64 K;
    cin >> N >> K >> A >> B;

    const u128 maxNumerator = maxValue(N - 1);
    const ld totalPairs =
        (ld)N * (ld)(N - 1) / 2.0L;

    auto approximateRoot = [&](ld target) -> u128 {
        if (target <= 0) return 0;
        if (target >= totalPairs) return maxNumerator;

        u128 lo = 0, hi = maxNumerator;
        while (lo < hi) {
            u128 mid = lo + (hi - lo + 1) / 2;
            if (approximateCount(mid) <= target) {
                lo = mid;
            } else {
                hi = mid - 1;
            }
        }
        return lo;
    };

    // Estimate the average floor error by half the number of partial rows.
    u128 pivot = approximateRoot((ld)K);
    u64 p0 = partialRows(pivot);
    ld center = (ld)K - (ld)p0 / 2.0L;

    u128 low = approximateRoot(max(0.0L, center - 100.0L));
    u128 high = approximateRoot(center + 100.0L);

    u128 countLow = exactCount(low);
    u128 countHigh = exactCount(high);

    // Robust fallbacks. The continuous count is an upper bound, while its
    // deficit from the exact count is less than the number of partial rows.
    if (countLow >= (u128)K) {
        u64 margin = 100;
        while (true) {
            ld target = K > margin ? (ld)(K - margin) : 0.0L;
            low = approximateRoot(target);
            countLow = exactCount(low);
            if (countLow < (u128)K) break;
            margin *= 2;
        }
    }

    if (countHigh < (u128)K) {
        u64 margin = 100;
        while (true) {
            u64 p = partialRows(high);
            u64 nextMargin = max(margin * 2, p + 100);
            high = approximateRoot((ld)K + (ld)nextMargin);
            countHigh = exactCount(high);
            if (countHigh >= (u128)K) break;
            margin = nextMargin;
        }
    }

    u128 candidateCount128 = countHigh - countLow;
    size_t candidateCount = (size_t)candidateCount128;
    size_t needed = (size_t)((u128)K - countLow);

    u64 lastRow = lastLE(high, 0);

    auto valueOf = [&](u64 d, u64 t) -> u128 {
        u128 inside =
            (u128)A * ((u128)d + 2 + 2 * (u128)t)
            + 2 * (u128)B;
        return (u128)d * inside;
    };

    // Enumerate all values in (low, high].
    auto enumerate = [&](auto emit) {
        u128 currentMin = minValue(1);
        u64 step = 2 * A;
        const u64 stepIncrement = 2 * A;

        for (u64 d = 1; d <= lastRow; ++d) {
            u64 first = 0;

            if (low >= currentMin) {
                u64 q = div128by64(low - currentMin, step);
                first = q + 1;
            }

            if (high >= currentMin) {
                u64 last = div128by64(high - currentMin, step);
                last = min(last, N - d - 1);

                for (u64 t = first; t <= last; ++t) {
                    emit(d, t);
                }
            }

            currentMin +=
                (u128)A * (2 * (u128)d + 3) + 2 * (u128)B;
            step += stepIncrement;
        }
    };

    u128 answer = 0;

    int bitsD = (int)std::bit_width(lastRow);
    int bitsT = (int)std::bit_width(N);

    if (bitsD + bitsT <= 64) {
        unique_ptr<u64[]> cells(new u64[candidateCount]);
        size_t pos = 0;

        enumerate([&](u64 d, u64 t) {
            cells[pos++] = d | (t << bitsD);
        });

        if (pos != candidateCount) return 0;

        u64 mask = (1ULL << bitsD) - 1;
        auto comparator = [&](u64 x, u64 y) {
            return valueOf(x & mask, x >> bitsD)
                 < valueOf(y & mask, y >> bitsD);
        };

        nth_element(cells.get(),
                    cells.get() + (needed - 1),
                    cells.get() + candidateCount,
                    comparator);

        u64 code = cells[needed - 1];
        answer = valueOf(code & mask, code >> bitsD);
    } else if (lastRow <= numeric_limits<uint32_t>::max()) {
        unique_ptr<Cell12[]> cells(new Cell12[candidateCount]);
        size_t pos = 0;

        enumerate([&](u64 d, u64 t) {
            cells[pos++] = Cell12{t, (uint32_t)d};
        });

        if (pos != candidateCount) return 0;

        auto comparator = [&](const Cell12& x, const Cell12& y) {
            return valueOf(x.d, x.t) < valueOf(y.d, y.t);
        };

        nth_element(cells.get(),
                    cells.get() + (needed - 1),
                    cells.get() + candidateCount,
                    comparator);

        answer = valueOf(cells[needed - 1].d, cells[needed - 1].t);
    } else {
        unique_ptr<Cell16[]> cells(new Cell16[candidateCount]);
        size_t pos = 0;

        enumerate([&](u64 d, u64 t) {
            cells[pos++] = Cell16{t, d};
        });

        if (pos != candidateCount) return 0;

        auto comparator = [&](const Cell16& x, const Cell16& y) {
            return valueOf(x.d, x.t) < valueOf(y.d, y.t);
        };

        nth_element(cells.get(),
                    cells.get() + (needed - 1),
                    cells.get() + candidateCount,
                    comparator);

        answer = valueOf(cells[needed - 1].d, cells[needed - 1].t);
    }

    u64 remainder = (u64)(answer % (u128)A);
    u64 g = std::gcd(remainder, A);

    u128 numerator = answer / (u128)g;
    u64 denominator = A / g;

    cout << toDecimal(numerator) << ' ' << denominator << '\n';
    return 0;
}

#include <bits/stdc++.h>
using namespace std;

using ull = unsigned long long;

static ull N;

[[noreturn]] static void printAnswer(ull a, ull b, ull c) {
    cout << "ans " << a << ' ' << b << ' ' << c << '\n' << flush;
    exit(0);
}

static ull ask(ull l, ull r) {
    if (l < 1) l = 1;
    if (r > N) r = N;
    if (l > r) return 0;

    cout << "xor " << l << ' ' << r << '\n' << flush;

    long long value;
    cin >> value;
    if (!cin || value < 0) exit(0);
    return static_cast<ull>(value);
}

static int highestBit(ull x) {
    return 63 - __builtin_clzll(x);
}

static bool inferTriple(ull L, ull R, ull total, ull &a, ull &b, ull &c) {
    if (L < 1) L = 1;
    if (R > N) R = N;
    if (L > R || R - L + 1 > 128) return false;

    int found = 0;
    ull xa = 0, xb = 0, xc = 0;

    for (ull x = L; x <= R; ++x) {
        for (ull y = x + 1; y <= R; ++y) {
            for (ull z = y + 1; z <= R; ++z) {
                if ((x ^ y ^ z) == total) {
                    ++found;
                    xa = x;
                    xb = y;
                    xc = z;
                    if (found > 1) return false;
                }
            }
        }
    }

    if (found == 1) {
        a = xa;
        b = xb;
        c = xc;
        return true;
    }
    return false;
}

static bool inferPair(ull L, ull R, ull targetXor, ull &x, ull &y) {
    if (L < 1) L = 1;
    if (R > N) R = N;
    if (L > R || R - L + 1 > 20) return false;

    int found = 0;
    ull rx = 0, ry = 0;

    for (ull u = L; u <= R; ++u) {
        for (ull v = u + 1; v <= R; ++v) {
            if ((u ^ v) == targetXor) {
                ++found;
                rx = u;
                ry = v;
                if (found > 1) return false;
            }
        }
    }

    if (found == 1) {
        x = rx;
        y = ry;
        return true;
    }
    return false;
}

/*
 * The pair is known to lie in the aligned block
 * [start, start + 2^exp - 1], and its XOR is targetXor.
 */
static pair<ull, ull> recoverPair(ull start, int exp, ull targetXor) {
    int h = highestBit(targetXor);
    ull cur = start;

    // Pair members agree at all bits above h. Find that common prefix.
    for (int b = exp - 1; b > h; --b) {
        ull blockSize = (1ULL << (b + 1));
        ull blockEnd = cur + blockSize - 1;

        ull px, py;
        ull effL = max<ull>(1, cur);
        ull effR = min<ull>(N, blockEnd);
        if (effL <= effR && inferPair(effL, effR, targetXor, px, py)) {
            return {px, py};
        }

        ull half = (1ULL << b);
        ull response = ask(cur, cur + half - 1);

        if (response == 0) {
            cur += half;               // Both are in the right half.
        } else if (response == targetXor) {
            // Both are in the left half.
        } else {
            // Exactly one is in the left half; response is its value.
            return {response, response ^ targetXor};
        }
    }

    // Now the containing block has size 2^(h+1).
    if (h == 0) {
        // targetXor == 1, so the two numbers are consecutive.
        return {cur, cur + 1};
    }

    ull px, py;
    ull effL = max<ull>(1, cur);
    ull effR = min<ull>(N, cur + (1ULL << (h + 1)) - 1);
    if (effL <= effR && inferPair(effL, effR, targetXor, px, py)) {
        return {px, py};
    }

    // They differ at bit h, so exactly one is in the lower half.
    ull response = ask(cur, cur + (1ULL << h) - 1);
    return {response, response ^ targetXor};
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cin >> N;

    if (N == 3) {
        printAnswer(1, 2, 3);
    }

    // Smallest B such that 2^B > N.
    int B = 0;
    ull pw = 1;
    while (pw <= N) {
        pw <<= 1;
        ++B;
    }

    // Total XOR of the three stolen types.
    ull total = ask(1, N);

    {
        ull a, b, c;
        if (inferTriple(1, N, total, a, b, c)) {
            printAnswer(a, b, c);
        }
    }

    if (total == 0) {
        /*
         * For total XOR zero, at the highest bit occurring among the three
         * numbers exactly two of them have that bit set. Scan their possible
         * most significant bits from high to low.
         */
        for (int j = B - 1; j >= 1; --j) {
            ull bucketL = (1ULL << j);
            ull bucketR = (1ULL << (j + 1)) - 1;
            ull response = ask(bucketL, bucketR);

            if (response != 0) {
                // response is the XOR of the pair in this bucket,
                // and therefore also equals the third (singleton) value.
                ull singleton = response;
                auto [x, y] = recoverPair(bucketL, j, response);
                printAnswer(singleton, x, y);
            }

            // All three are now known to be below 2^j.
            ull a, b, c;
            ull upper = (1ULL << j) - 1;
            if (inferTriple(1, upper, 0, a, b, c)) {
                printAnswer(a, b, c);
            }
        }

        // The only remaining possibility is {1,2,3}.
        printAnswer(1, 2, 3);
    }

    /*
     * total != 0.
     *
     * Descend through aligned dyadic blocks. A proper nonempty subset can
     * never have XOR equal to 0 or total, so those two answers identify
     * "none" and "all three" exactly.
     *
     * A few levels are checked linearly; afterwards binary search along the
     * prefix of total is used to skip long runs of common leading bits.
     */
    ull blockStart = 0;
    int exp = B;                 // Current block has size 2^exp.
    const int LINEAR_STEPS = 6;
    int doneLinear = 0;

    while (true) {
        ull effL = max<ull>(1, blockStart);
        ull effR = min<ull>(N, blockStart + (1ULL << exp) - 1);

        ull a, b, c;
        if (effL <= effR && inferTriple(effL, effR, total, a, b, c)) {
            printAnswer(a, b, c);
        }

        if (doneLinear < LINEAR_STEPS && exp > 1) {
            int childExp = exp - 1;
            ull half = (1ULL << childExp);

            ull response = ask(blockStart, blockStart + half - 1);

            if (response == 0) {
                // All three are in the right child.
                blockStart += half;
                exp = childExp;
                ++doneLinear;
                continue;
            }

            if (response == total) {
                // All three are in the left child.
                exp = childExp;
                ++doneLinear;
                continue;
            }

            // Proper split found.
            ull rightXor = total ^ response;
            ull leftPrefix = blockStart >> childExp;

            bool leftIsSingleton;
            if (leftPrefix != 0) {
                leftIsSingleton = ((response >> childExp) == leftPrefix);
            } else {
                // Right child's prefix is 1 and is nonzero.
                bool rightIsOdd = ((rightXor >> childExp) == 1ULL);
                leftIsSingleton = !rightIsOdd;
            }

            if (leftIsSingleton) {
                ull singleton = response;
                auto [x, y] = recoverPair(blockStart + half, childExp, rightXor);
                printAnswer(singleton, x, y);
            } else {
                ull singleton = rightXor;
                auto [x, y] = recoverPair(blockStart, childExp, response);
                printAnswer(singleton, x, y);
            }
        }

        /*
         * Binary-search the first depth at which the block following total's
         * prefix stops containing all three hidden values.
         */
        vector<ull> cached(exp + 1, 0);
        vector<char> queried(exp + 1, 0);

        // Depth exp: whole current block, known to contain all three.
        queried[exp] = 1;
        cached[exp] = total;

        // Depth 0: exact number total, which cannot itself be stolen
        // because the three stolen numbers are distinct and nonzero.
        queried[0] = 1;
        cached[0] = 0;

        int lo = 0;   // predicate false: not all three in this block
        int hi = exp; // predicate true: all three in this block

        while (hi - lo > 1) {
            int mid = (lo + hi) / 2;
            ull subStart = (total >> mid) << mid;
            ull subEnd = subStart + (1ULL << mid) - 1;

            ull response = ask(subStart, subEnd);
            cached[mid] = response;
            queried[mid] = 1;

            if (response == total) {
                hi = mid;
            } else {
                lo = mid;
            }
        }

        if (lo == 0) {
            // This cannot occur for three distinct positive numbers;
            // keep a safe fallback just in case.
            lo = 1;
        }

        if (!queried[lo]) {
            ull subStart = (total >> lo) << lo;
            ull subEnd = subStart + (1ULL << lo) - 1;
            cached[lo] = ask(subStart, subEnd);
            queried[lo] = 1;
        }

        int differingBit = lo;
        ull singleton = cached[lo];

        ull parentStart = (total >> (differingBit + 1)) << (differingBit + 1);
        ull pairStart;
        if ((total >> differingBit) & 1ULL) {
            // Singleton matches total's 1-bit; pair is in the lower half.
            pairStart = parentStart;
        } else {
            // Singleton matches total's 0-bit; pair is in the upper half.
            pairStart = parentStart + (1ULL << differingBit);
        }

        ull pairXor = total ^ singleton;
        auto [x, y] = recoverPair(pairStart, differingBit, pairXor);
        printAnswer(singleton, x, y);
    }
}

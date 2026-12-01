#include <bits/stdc++.h>
using namespace std;

using int64 = long long;
using i128 = __int128_t;

struct Candidate {
    int64 i, A, B;
};

static int64 n, totalInv;
static vector<array<int64, 3>> observations;

static int64 choose2(int64 x) {
    return x < 2 ? 0 : x * (x - 1) / 2;
}

static int64 integerSqrt(int64 x) {
    if (x < 0) return -1;

    int64 r = static_cast<int64>(sqrtl(static_cast<long double>(x)));
    while ((i128)r * r > x) --r;
    while ((i128)(r + 1) * (r + 1) <= x) ++r;
    return r;
}

static int64 inverseTriangle(int64 value) {
    if (value < 0) return -1;

    i128 discriminant128 = (i128)8 * value + 1;
    if (discriminant128 > numeric_limits<int64>::max()) return -1;

    int64 discriminant = static_cast<int64>(discriminant128);
    int64 root = integerSqrt(discriminant);

    if ((i128)root * root != discriminant || (root + 1) % 2 != 0)
        return -1;

    return (root + 1) / 2;
}

static int64 ask(int64 l, int64 r) {
    for (const auto &observation : observations) {
        if (observation[0] == l && observation[1] == r)
            return observation[2];
    }

    cout << "? " << l << ' ' << r << endl;

    int64 result;
    if (!(cin >> result) || result < 0) exit(0);

    observations.push_back({l, r, result});
    return result;
}

static int64 predict(const Candidate &candidate, int64 l, int64 r) {
    const int64 j = candidate.i + candidate.A;
    const int64 k = j + candidate.B - 1;

    int64 first = min(r, j - 1) - max(l, candidate.i) + 1;
    int64 second = min(r, k) - max(l, j) + 1;

    first = max<int64>(first, 0);
    second = max<int64>(second, 0);

    return choose2(first) + choose2(second);
}

static bool valid(const Candidate &candidate) {
    if (candidate.i < 1 || candidate.A < 2 || candidate.B < 2)
        return false;

    if (candidate.i + candidate.A + candidate.B - 1 > n)
        return false;

    return choose2(candidate.A) + choose2(candidate.B) == totalInv;
}

static bool consistent(const Candidate &candidate) {
    if (!valid(candidate)) return false;

    for (const auto &observation : observations) {
        if (predict(candidate, observation[0], observation[1]) !=
            observation[2]) {
            return false;
        }
    }
    return true;
}

static void addCandidate(vector<Candidate> &candidates,
                         const Candidate &candidate) {
    if (consistent(candidate))
        candidates.push_back(candidate);
}

static void normalize(vector<Candidate> &candidates) {
    sort(candidates.begin(), candidates.end(),
         [](const Candidate &x, const Candidate &y) {
             return tie(x.i, x.A, x.B) < tie(y.i, y.A, y.B);
         });

    candidates.erase(
        unique(candidates.begin(), candidates.end(),
               [](const Candidate &x, const Candidate &y) {
                   return x.i == y.i && x.A == y.A && x.B == y.B;
               }),
        candidates.end());
}

[[noreturn]] static void answer(const Candidate &candidate) {
    cout << "! " << candidate.i << ' '
         << candidate.i + candidate.A << ' '
         << candidate.i + candidate.A + candidate.B - 1 << endl;
    exit(0);
}

[[noreturn]] static void fallbackSolve() {
    int64 low = 1;
    int64 high = n - 3;

    while (low < high) {
        int64 middle = low + (high - low + 1) / 2;
        if (ask(1, middle) == 0)
            low = middle;
        else
            high = middle - 1;
    }

    const int64 i = low;

    low = 2;
    high = n - i - 1;

    while (low < high) {
        int64 middle = low + (high - low + 1) / 2;
        if (ask(i, i + middle - 1) == choose2(middle))
            low = middle;
        else
            high = middle - 1;
    }

    const int64 A = low;
    const int64 B = inverseTriangle(totalInv - choose2(A));

    answer({i, A, B});
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;

    if (n == 4) {
        cout << "! 1 3 4" << endl;
        return 0;
    }

    totalInv = ask(1, n);

    int64 low = 4;
    int64 high = n;

    while (low < high) {
        int64 middle = low + (high - low) / 2;
        if (1 + choose2(middle - 2) >= totalInv)
            high = middle;
        else
            low = middle + 1;
    }

    const int64 relaxedMinimumSpan = low;

    low = 2;
    high = n - 2;
    int64 maximumBlockLength = 2;

    while (low <= high) {
        int64 middle = low + (high - low) / 2;
        if (choose2(middle) <= totalInv - 1) {
            maximumBlockLength = middle;
            low = middle + 1;
        } else {
            high = middle - 1;
        }
    }

    constexpr int64 ENUMERATION_LIMIT = 50'000'000;
    const bool representationsKnown =
        maximumBlockLength <= ENUMERATION_LIMIT;

    vector<pair<int64, int64>> representations;
    int64 searchMinimumSpan = relaxedMinimumSpan;

    if (representationsKnown) {
        int64 B = maximumBlockLength;
        int64 triangleB = choose2(B);
        int64 triangleA = 1;

        for (int64 A = 2; A <= maximumBlockLength; ++A) {
            const int64 remainder = totalInv - triangleA;

            while (B >= 2 && triangleB > remainder) {
                triangleB -= B - 1;
                --B;
            }

            if (B >= 2 && triangleB == remainder && A + B <= n)
                representations.push_back({A, B});

            triangleA += A;
        }

        if (representations.empty())
            fallbackSolve();

        searchMinimumSpan = n;
        for (const auto &[A, B] : representations)
            searchMinimumSpan = min(searchMinimumSpan, A + B);
    }

    int64 left = 1;
    int64 right = n - searchMinimumSpan + 1;
    int64 hitPosition = -1;
    int64 hitPrefix = -1;

    while (left < right) {
        int64 middle =
            (left + right + searchMinimumSpan - 1) / 2;
        int64 value = ask(1, middle);

        if (value == 0) {
            left = middle;
        } else if (value == totalInv) {
            right = middle - searchMinimumSpan + 1;
        } else {
            hitPosition = middle;
            hitPrefix = value;
            break;
        }
    }

    vector<Candidate> candidates;

    if (representationsKnown) {
        if (hitPosition == -1) {
            for (const auto &[A, B] : representations)
                addCandidate(candidates, {left, A, B});
        } else {
            const int64 firstPrefixLength =
                inverseTriangle(hitPrefix);

            for (const auto &[A, B] : representations) {
                if (firstPrefixLength >= 2 &&
                    firstPrefixLength <= A) {
                    addCandidate(
                        candidates,
                        {hitPosition - firstPrefixLength + 1, A, B});
                }

                if (hitPrefix >= choose2(A)) {
                    const int64 secondPrefixLength =
                        inverseTriangle(hitPrefix - choose2(A));

                    if (secondPrefixLength >= 1 &&
                        secondPrefixLength <= B - 1) {
                        addCandidate(
                            candidates,
                            {hitPosition - A - secondPrefixLength + 1,
                             A, B});
                    }
                }
            }
        }

        normalize(candidates);

        if (candidates.empty())
            fallbackSolve();

        if (candidates.size() == 1)
            answer(candidates.front());
    }

    if (hitPosition != -1) {
        const int64 suffix = ask(hitPosition + 1, n);

        if (representationsKnown) {
            vector<Candidate> remaining;
            for (const Candidate &candidate : candidates) {
                if (predict(candidate, hitPosition + 1, n) == suffix)
                    remaining.push_back(candidate);
            }
            candidates.swap(remaining);
        } else {
            const int64 p = inverseTriangle(hitPrefix);

            if (p >= 2) {
                const int64 numerator =
                    2 * (totalInv - suffix);

                if (numerator >= 0 && numerator % p == 0) {
                    const int64 twiceA =
                        numerator / p + p + 1;

                    if (twiceA % 2 == 0) {
                        const int64 A = twiceA / 2;
                        const int64 B =
                            inverseTriangle(totalInv - choose2(A));

                        if (A >= p && B >= 2) {
                            addCandidate(
                                candidates,
                                {hitPosition - p + 1, A, B});
                        }
                    }
                }
            }

            const int64 z = inverseTriangle(suffix);

            if (z >= 1) {
                const int64 numerator =
                    2 * (totalInv - hitPrefix);

                if (numerator >= 0 && numerator % z == 0) {
                    const int64 twiceQ =
                        numerator / z - z + 1;

                    if (twiceQ >= 2 && twiceQ % 2 == 0) {
                        const int64 q = twiceQ / 2;
                        const int64 B = q + z;
                        const int64 A =
                            inverseTriangle(totalInv - choose2(B));

                        if (A >= 2) {
                            addCandidate(
                                candidates,
                                {hitPosition - q + 1 - A, A, B});
                        }
                    }
                }
            }
        }
    } else {
        const int64 i = left;
        const int64 coveredLength = relaxedMinimumSpan - 1;
        const int64 queryRight = i + coveredLength - 1;
        const int64 value = ask(1, queryRight);

        if (representationsKnown) {
            vector<Candidate> remaining;
            for (const Candidate &candidate : candidates) {
                if (predict(candidate, 1, queryRight) == value)
                    remaining.push_back(candidate);
            }
            candidates.swap(remaining);
        } else {
            i128 discriminant128 =
                (i128)4 * value +
                (i128)2 * coveredLength -
                (i128)coveredLength * coveredLength;

            if (discriminant128 >= 0 &&
                discriminant128 <= numeric_limits<int64>::max()) {
                const int64 discriminant =
                    static_cast<int64>(discriminant128);
                const int64 root = integerSqrt(discriminant);

                if ((i128)root * root == discriminant) {
                    for (int sign : {-1, 1}) {
                        const int64 numerator =
                            coveredLength + sign * root;

                        if (numerator < 0 || numerator % 2 != 0)
                            continue;

                        const int64 A = numerator / 2;
                        const int64 B =
                            inverseTriangle(totalInv - choose2(A));

                        if (A >= 2 && B >= 2)
                            addCandidate(candidates, {i, A, B});
                    }
                }
            }
        }
    }

    normalize(candidates);

    if (candidates.empty() || candidates.size() > 2)
        fallbackSolve();

    if (candidates.size() == 1)
        answer(candidates.front());

    int64 distinguishingPosition;

    if (candidates[0].i != candidates[1].i) {
        distinguishingPosition =
            min(candidates[0].i, candidates[1].i) + 1;
    } else {
        distinguishingPosition =
            candidates[0].i +
            min(candidates[0].A, candidates[1].A);
    }

    const int64 result = ask(1, distinguishingPosition);

    vector<Candidate> remaining;
    for (const Candidate &candidate : candidates) {
        if (predict(candidate, 1, distinguishingPosition) == result)
            remaining.push_back(candidate);
    }

    normalize(remaining);

    if (remaining.size() != 1)
        fallbackSolve();

    answer(remaining.front());
}

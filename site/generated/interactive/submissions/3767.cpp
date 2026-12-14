#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    cin >> n;

    auto answer = [&](long long x) {
        cout << "C " << x << '\n' << flush;
        exit(0);
    };

    if (n == 1) answer(1);

    // Sieve primes up to n.
    vector<bool> isPrime(n + 1, true);
    isPrime[0] = isPrime[1] = false;
    for (int i = 2; 1LL * i * i <= n; ++i) {
        if (isPrime[i]) {
            for (int j = i * i; j <= n; j += i) {
                isPrime[j] = false;
            }
        }
    }

    int sq = (int)sqrt(n);
    while (1LL * (sq + 1) * (sq + 1) <= n) ++sq;
    while (1LL * sq * sq > n) --sq;

    vector<int> smallPrimes, largePrimes;
    for (int i = 2; i <= n; ++i) {
        if (!isPrime[i]) continue;
        if (i <= sq) smallPrimes.push_back(i);
        else largePrimes.push_back(i);
    }

    // T is the set obtained by deleting all multiples of every queried B,
    // without protecting x.
    vector<unsigned char> alive(n + 1, 1);
    alive[0] = 0;
    int tsize = n;

    auto readResponse = [&]() -> int {
        int v;
        if (!(cin >> v)) exit(0);
        if (v == -1) exit(0);
        return v;
    };

    auto countMultiples = [&](int a) -> int {
        if (a == 1) return tsize;
        int cnt = 0;
        for (int j = a; j <= n; j += a) {
            if (alive[j]) ++cnt;
        }
        return cnt;
    };

    auto doA = [&](int a) -> pair<int, int> {
        int expected = countMultiples(a);
        cout << "A " << a << '\n' << flush;
        int got = readResponse();
        return {expected, got};
    };

    auto doB = [&](int a) -> pair<int, int> {
        int expected = countMultiples(a);
        cout << "B " << a << '\n' << flush;
        int got = readResponse();

        for (int j = a; j <= n; j += a) {
            if (alive[j]) {
                alive[j] = 0;
                --tsize;
            }
        }
        return {expected, got};
    };

    bool extra = false; // true once x has been protected by some B.
    vector<int> smallDivisors;
    vector<unsigned char> isSmallDivisor(n + 1, 0);

    auto addSmallDivisor = [&](int p) {
        if (!isSmallDivisor[p]) {
            isSmallDivisor[p] = 1;
            smallDivisors.push_back(p);
        }
    };

    // Process primes <= sqrt(n). Batches are used only before the first divisor
    // of x has been found.
    if (!smallPrimes.empty()) {
        int P = (int)smallPrimes.size();
        int K = max(1, (int)ceil(sqrt((double)P)));

        for (int start = 0; start < P; ) {
            if (extra) {
                for (int j = start; j < P; ++j) {
                    int p = smallPrimes[j];
                    auto [expected, got] = doB(p);
                    if (got > expected) addSmallDivisor(p);
                }
                start = P;
                break;
            }

            int len = min(K, P - start);
            int finish = start + len;

            for (int j = start; j < finish; ++j) {
                int p = smallPrimes[j];
                auto [expected, got] = doB(p);

                if (!extra) {
                    if (got > expected) {
                        // x had already been protected by an earlier prime
                        // in this batch, and p also divides x.
                        extra = true;
                        addSmallDivisor(p);

                        // Find the earlier prime that first protected x.
                        for (int k = start; k < j; ++k) {
                            int prev = smallPrimes[k];
                            auto [e2, g2] = doA(prev);
                            if (g2 > e2) {
                                addSmallDivisor(prev);
                                break;
                            }
                        }
                    }
                } else {
                    if (got > expected) addSmallDivisor(p);
                }
            }

            if (!extra) {
                if (len == 1) {
                    int p = smallPrimes[start];
                    auto [expected, got] = doA(p);
                    if (got > expected) {
                        extra = true;
                        addSmallDivisor(p);
                    }
                } else {
                    // Detect whether any prime in this batch protected x.
                    auto [expected, got] = doA(1);
                    if (got > expected) {
                        extra = true;
                        for (int j = start; j < finish; ++j) {
                            int p = smallPrimes[j];
                            auto [e2, g2] = doA(p);
                            if (g2 > e2) {
                                addSmallDivisor(p);
                                break;
                            }
                        }
                    }
                }
            }

            start = finish;
        }
    }

    if (extra) {
        // Determine exponents of all small prime divisors.
        sort(smallDivisors.begin(), smallDivisors.end());

        long long D = 1;
        for (int p : smallDivisors) D *= p;

        for (int p : smallDivisors) {
            long long power = 1LL * p * p;

            // D currently contains one confirmed copy of every small divisor.
            // Another copy of p is possible only if D * p <= n.
            while (D <= n / p) {
                if (power > n) break;

                auto [expected, got] = doA((int)power);
                if (got > expected) {
                    D *= p;
                    if (power > n / p) break;
                    power *= p;
                } else {
                    break;
                }
            }
        }

        // The remaining factor is either 1 or one prime > sqrt(n).
        for (int q : largePrimes) {
            if (1LL * q * D > n) break;

            auto [expected, got] = doA(q);
            if (got > expected) {
                D *= q;
                break;
            }
        }

        answer(D);
    } else {
        // No small prime divides x. Thus x is either 1 or a prime > sqrt(n).
        int P = (int)largePrimes.size();
        int K = max(1, (int)ceil(sqrt((double)max(1, P))));

        for (int start = 0; start < P; ) {
            int remaining = P - start;
            int len = min(K, remaining);

            if (len == 1) {
                int q = largePrimes[start];
                doB(q);

                auto [expected, got] = doA(q);
                if (got > expected) answer(q);

                ++start;
                continue;
            }

            int finish = start + len;

            for (int j = start; j < finish; ++j) {
                doB(largePrimes[j]);
            }

            // Check whether one of these primes protected x.
            auto [expected, got] = doA(1);
            if (got > expected) {
                for (int j = start; j < finish; ++j) {
                    int q = largePrimes[j];
                    auto [e2, g2] = doA(q);
                    if (g2 > e2) answer(q);
                }
            }

            start = finish;
        }

        answer(1);
    }

    return 0;
}

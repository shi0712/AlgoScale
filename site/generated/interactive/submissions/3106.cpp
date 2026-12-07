#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    vector<char> isPrime(n + 1, true);
    isPrime[0] = false;
    if (n >= 1) isPrime[1] = false;
    for (int i = 2; 1LL * i * i <= n; ++i) {
        if (!isPrime[i]) continue;
        for (long long j = 1LL * i * i; j <= n; j += i) {
            isPrime[(int)j] = false;
        }
    }

    vector<int> smallPrimes, largePrimes;
    for (int p = 2; p <= n; ++p) {
        if (!isPrime[p]) continue;
        if (1LL * p * p <= n) smallPrimes.push_back(p);
        else largePrimes.push_back(p);
    }

    vector<char> alive(n + 1, true);
    alive[0] = false;
    int normalCount = n;

    auto finish = [&](long long x) {
        cout << "C " << x << '\n' << flush;
        std::exit(0);
    };

    auto ask = [&](char type, int a) {
        cout << type << ' ' << a << '\n' << flush;
        int response;
        if (!(cin >> response) || response < 0) std::exit(0);
        return response;
    };

    auto countNormal = [&](int a) {
        int result = 0;
        for (int i = a; i <= n; i += a) result += alive[i];
        return result;
    };

    auto doB = [&](int a) {
        int base = countNormal(a);
        int response = ask('B', a);
        int difference = response - base;
        for (int i = a; i <= n; i += a) {
            if (alive[i]) {
                alive[i] = false;
                --normalCount;
            }
        }
        return difference;
    };

    vector<char> knownFactor(n + 1, false);
    for (int p : smallPrimes) {
        if (doB(p) == 1) knownFactor[p] = true;
    }

    auto solveByFactoring = [&](int knownLarge) {
        vector<int> factors;
        int firstKnown = INT_MAX;

        for (int p : smallPrimes) {
            if (knownFactor[p]) {
                factors.push_back(p);
                firstKnown = min(firstKnown, p);
            }
        }

        for (int p : smallPrimes) {
            if (p >= firstKnown) break;
            if (knownFactor[p]) continue;

            int base = countNormal(p);
            int response = ask('A', p);
            if (response - base == 1) {
                knownFactor[p] = true;
                factors.push_back(p);
                break;
            }
        }

        sort(factors.begin(), factors.end());

        long long product = 1;
        for (int p : factors) {
            int exponent = 1;
            long long power = p;

            while (power <= n / p) {
                power *= p;
                int base = countNormal((int)power);
                int response = ask('A', (int)power);
                if (response - base != 1) break;
                ++exponent;
            }

            for (int i = 0; i < exponent; ++i) product *= p;
        }

        if (knownLarge != 0) {
            finish(product * knownLarge);
        }

        for (int q : largePrimes) {
            if (product > n / q) continue;
            int value = (int)(product * q);
            int base = countNormal(value);
            int response = ask('A', value);
            if (response - base == 1) {
                finish(value);
            }
        }

        finish(product);
    };

    bool hasKnownFactor = false;
    for (int p : smallPrimes) {
        if (knownFactor[p]) {
            hasKnownFactor = true;
            break;
        }
    }

    if (hasKnownFactor || largePrimes.empty()) {
        solveByFactoring(0);
    }

    int detector = largePrimes[0];
    int detectorDifference = doB(detector);

    if (detectorDifference == 1) {
        solveByFactoring(detector);
    }

    {
        int response = ask('A', 1);
        if (response - normalCount == 1) {
            int base = countNormal(detector);
            int check = ask('A', detector);
            if (check - base == 1) {
                finish(detector);
            }
            solveByFactoring(0);
        }
    }

    int remaining = (int)largePrimes.size() - 1;

    vector<int> dp(remaining + 1, 0);
    vector<int> pick(remaining + 1, 1);
    vector<int> noPath(remaining + 1, 0);

    for (int r = 1; r <= remaining; ++r) {
        int best = INT_MAX;
        int bestNoPath = INT_MAX;
        int bestGroup = 1;

        for (int g = 1; g <= r; ++g) {
            int worst = max(2 * g, g + 1 + dp[r - g]);
            int noCost = g + 1 + noPath[r - g];
            if (worst < best || (worst == best && noCost < bestNoPath)) {
                best = worst;
                bestNoPath = noCost;
                bestGroup = g;
            }
        }

        dp[r] = best;
        pick[r] = bestGroup;
        noPath[r] = bestNoPath;
    }

    int position = 1;
    int left = remaining;

    while (left > 0) {
        int groupSize = pick[left];
        vector<int> batch;
        for (int i = 0; i < groupSize; ++i) {
            batch.push_back(largePrimes[position + i]);
        }

        for (int p : batch) doB(p);

        int response = ask('A', 1);
        if (response - normalCount == 1) {
            for (int i = 0; i + 1 < groupSize; ++i) {
                int p = batch[i];
                int base = countNormal(p);
                int check = ask('A', p);
                if (check - base == 1) finish(p);
            }
            finish(batch.back());
        }

        position += groupSize;
        left -= groupSize;
    }

    finish(1);
}

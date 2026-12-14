#include <bits/stdc++.h>
using namespace std;

using u32 = uint32_t;
using i64 = long long;

static mt19937_64 rng(0x9E3779B97F4A7C15ULL);

static long long binomTable[31][31];

static void initBinom() {
    for (int i = 0; i <= 30; ++i) {
        binomTable[i][0] = binomTable[i][i] = 1;
        for (int j = 1; j < i; ++j) {
            binomTable[i][j] = binomTable[i - 1][j - 1] + binomTable[i - 1][j];
        }
    }
}

static int askQuery(long long x) {
    cout << "- " << x << '\n';
    cout.flush();

    int response;
    if (!(cin >> response)) {
        exit(0);
    }
    if (response < 0) {
        exit(0);
    }
    return response;
}

static void giveAnswer(long long n) {
    cout << "! " << n << '\n';
    cout.flush();
    exit(0);
}

static bool findUniqueCompletionDFS(int pos, int left, long long sum,
                                    long long budget, int &count,
                                    u32 &uniqueMask, u32 currentMask) {
    if (count >= 2) return false;
    if (left == 0) {
        if (sum <= budget) {
            ++count;
            uniqueMask = currentMask;
        }
        return count < 2;
    }
    if (pos > 29 || left > 29 - pos + 1) return false;

    long long minPossible = 0;
    for (int i = 0; i < left; ++i) {
        minPossible += (1LL << (pos + i));
    }
    if (sum + minPossible > budget) return false;

    // Include bit pos.
    findUniqueCompletionDFS(pos + 1, left - 1, sum + (1LL << pos),
                            budget, count, uniqueMask,
                            currentMask | (1u << pos));
    if (count >= 2) return false;

    // Exclude bit pos.
    findUniqueCompletionDFS(pos + 1, left, sum, budget,
                            count, uniqueMask, currentMask);
    return count < 2;
}

static bool tryUniqueCompletion(int previousBit, int remaining,
                                long long budget, u32 &mask) {
    if (remaining == 0) {
        mask = 0;
        return budget >= 0;
    }

    int firstPos = previousBit + 1;
    if (firstPos > 29) return false;

    int positions = 30 - firstPos;
    if (remaining > positions || remaining < 0) return false;

    long long ways = binomTable[positions][remaining];
    if (ways > 5000) return false;

    int count = 0;
    u32 candidateMask = 0;
    findUniqueCompletionDFS(firstPos, remaining, 0, budget,
                            count, candidateMask, 0u);

    if (count == 1) {
        mask = candidateMask;
        return true;
    }
    return false;
}

// Recovers the current unknown value using one query per set bit.
static void reconstructByBits(int currentPopcount, long long alreadySubtracted) {
    if (currentPopcount == 0) {
        giveAnswer(alreadySubtracted);
    }

    int remaining = currentPopcount;
    int previousBit = -1;
    long long knownValue = 0;

    while (true) {
        u32 inferredMask = 0;
        long long budget = 1000000000LL - alreadySubtracted - knownValue;
        if (tryUniqueCompletion(previousBit, remaining, budget, inferredMask)) {
            giveAnswer(alreadySubtracted + knownValue + inferredMask);
        }

        long long amount = (previousBit == -1 ? 1LL : (1LL << previousBit));
        int newPopcount = askQuery(amount);

        int bitPosition = newPopcount - (remaining - 1);
        knownValue += (1LL << bitPosition);
        --remaining;
        previousBit = bitPosition;

        if (remaining == 0) {
            giveAnswer(alreadySubtracted + knownValue);
        }
    }
}

static void generateAllCandidates(int k, vector<u32> &out) {
    out.clear();

    u32 limit = (1u << 30);
    u32 comb = (1u << k) - 1u;

    while (comb < limit) {
        if (comb <= 1000000000u) {
            out.push_back(comb);
        }

        u32 lowbit = comb & (~comb + 1u);
        u32 r = comb + lowbit;
        if (r >= limit) break;

        int trailing = __builtin_ctz(comb);
        int shift = trailing + 2;
        u32 quotient = (shift >= 32 ? 0u : ((r ^ comb) >> shift));
        comb = quotient | r;
    }
}

static bool generateFilteredCandidates(int k, long long subtracted,
                                       int wantedPopcount, vector<u32> &out,
                                       size_t maximumStored) {
    out.clear();

    u32 limit = (1u << 30);
    u32 comb = (1u << k) - 1u;
    u32 sub = static_cast<u32>(subtracted);

    bool overflow = false;

    while (comb < limit) {
        if (comb <= 1000000000u && comb >= sub) {
            u32 remaining = comb - sub;
            if (__builtin_popcount(remaining) == wantedPopcount) {
                if (out.size() >= maximumStored) {
                    overflow = true;
                    break;
                }
                out.push_back(comb);
            }
        }

        u32 lowbit = comb & (~comb + 1u);
        u32 r = comb + lowbit;
        if (r >= limit) break;

        int trailing = __builtin_ctz(comb);
        int shift = trailing + 2;
        u32 quotient = (shift >= 32 ? 0u : ((r ^ comb) >> shift));
        comb = quotient | r;
    }

    return !overflow;
}

static vector<long long> generateQueryAmounts(long long maxAmount,
                                              int randomCount) {
    vector<long long> xs;
    xs.reserve(randomCount + 120);

    auto add = [&](long long x) {
        if (x >= 1 && x <= maxAmount) xs.push_back(x);
    };

    add(1);
    add(maxAmount);
    add(maxAmount - 1);

    for (int q = 1; q <= 7; ++q) {
        add(maxAmount * q / 8);
    }

    for (int b = 0; b <= 30; ++b) {
        long long p = 1LL << b;
        if (p <= maxAmount) add(p);
        if (p - 1 >= 1 && p - 1 <= maxAmount) add(p - 1);
        if (maxAmount >= p) add(maxAmount - p);
    }

    if (maxAmount <= 500) {
        for (long long x = 1; x <= maxAmount; ++x) add(x);
    }

    if (maxAmount > 0) {
        uniform_int_distribution<long long> dist(1, maxAmount);
        for (int i = 0; i < randomCount; ++i) {
            add(dist(rng));
        }
    }

    sort(xs.begin(), xs.end());
    xs.erase(unique(xs.begin(), xs.end()), xs.end());
    return xs;
}

// Returns 0 if no tested query splits the sample.
static long long chooseQueryFromSample(const vector<u32> &sampleValues,
                                       long long subtracted,
                                       long long maxAmount,
                                       int &bestLargestBucket) {
    bestLargestBucket = INT_MAX;
    if (sampleValues.empty() || maxAmount <= 0) return 0;

    vector<long long> xs = generateQueryAmounts(maxAmount, 350);

    long long bestX = 0;
    unsigned long long bestSumSquares = ULLONG_MAX;

    for (long long x : xs) {
        int counts[32] = {};
        for (u32 value : sampleValues) {
            long long rem = static_cast<long long>(value) - subtracted - x;
            int pc = __builtin_popcount(static_cast<u32>(rem));
            ++counts[pc];
        }

        int largest = 0;
        unsigned long long sumSquares = 0;
        for (int c : counts) {
            largest = max(largest, c);
            sumSquares += 1ULL * c * c;
        }

        if (largest < bestLargestBucket ||
            (largest == bestLargestBucket && sumSquares < bestSumSquares)) {
            bestLargestBucket = largest;
            bestSumSquares = sumSquares;
            bestX = x;
        }
    }

    if (bestLargestBucket >= static_cast<int>(sampleValues.size())) return 0;
    return bestX;
}

static vector<u32> makeSampleFromCandidates(const vector<u32> &cands,
                                            int sampleSize) {
    vector<u32> sample;
    if (cands.empty()) return sample;

    if (cands.size() <= static_cast<size_t>(sampleSize)) {
        return cands;
    }

    sample.reserve(sampleSize);
    uniform_int_distribution<size_t> dist(0, cands.size() - 1);
    for (int i = 0; i < sampleSize; ++i) {
        sample.push_back(cands[dist(rng)]);
    }
    return sample;
}

static vector<u32> makeRandomValidSample(int k, int sampleSize) {
    vector<u32> sample;
    sample.reserve(sampleSize);

    int attempts = 0;
    const int maxAttempts = 500000;

    while (static_cast<int>(sample.size()) < sampleSize &&
           attempts < maxAttempts) {
        ++attempts;

        int positions[30];
        for (int i = 0; i < 30; ++i) positions[i] = i;

        u32 mask = 0;
        for (int i = 0; i < k; ++i) {
            int remaining = 30 - i;
            int j = i + static_cast<int>(rng() % remaining);
            swap(positions[i], positions[j]);
            mask |= (1u << positions[i]);
        }

        if (mask >= 1u && mask <= 1000000000u) {
            sample.push_back(mask);
        }
    }

    return sample;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    initBinom();

    int initialCount;
    if (!(cin >> initialCount)) return 0;
    if (initialCount < 0) return 0;

    // For very small popcounts, direct bit extraction is already optimal.
    if (initialCount <= 4) {
        reconstructByBits(initialCount, 0);
    }

    if (initialCount >= 30) {
        reconstructByBits(initialCount, 0);
    }

    long long totalCombinations = binomTable[30][initialCount];

    vector<u32> candidates;
    long long cumulativeSubtracted = 0;
    int lastResponse = initialCount;
    int queriesUsed = 0;

    constexpr size_t MAX_STORED_CANDIDATES = 45000000ULL;

    if (totalCombinations <= 1000000LL) {
        candidates.reserve(static_cast<size_t>(totalCombinations));
        generateAllCandidates(initialCount, candidates);
    } else {
        // Choose a useful first query using a sample, then enumerate only
        // candidates consistent with the observed response.
        vector<u32> initialSample = makeRandomValidSample(initialCount, 12000);
        if (initialSample.empty()) {
            reconstructByBits(initialCount, 0);
        }

        long long minimumPossible = (1LL << initialCount) - 1;
        int sampleLargest = 0;
        long long firstX = chooseQueryFromSample(
            initialSample, 0, minimumPossible, sampleLargest
        );

        if (firstX == 0 ||
            sampleLargest >= static_cast<int>(initialSample.size())) {
            reconstructByBits(initialCount, 0);
        }

        int response = askQuery(firstX);
        queriesUsed = 1;
        cumulativeSubtracted = firstX;
        lastResponse = response;

        size_t reserveCount = static_cast<size_t>(
            min<unsigned long long>(
                static_cast<unsigned long long>(totalCombinations),
                static_cast<unsigned long long>(MAX_STORED_CANDIDATES)
            )
        );
        candidates.reserve(reserveCount);

        bool ok = generateFilteredCandidates(
            initialCount, cumulativeSubtracted, response,
            candidates, MAX_STORED_CANDIDATES
        );

        if (!ok) {
            candidates.clear();
            reconstructByBits(lastResponse, cumulativeSubtracted);
        }
    }

    if (candidates.empty()) {
        reconstructByBits(lastResponse, cumulativeSubtracted);
    }

    while (true) {
        if (candidates.size() == 1) {
            giveAnswer(candidates.front());
        }

        int maxQueries = (initialCount <= 8 ? initialCount + 2 : 16);
        if (queriesUsed >= maxQueries) {
            reconstructByBits(lastResponse, cumulativeSubtracted);
        }

        long long minimumCurrent =
            static_cast<long long>(candidates.front()) - cumulativeSubtracted;
        if (minimumCurrent <= 0) {
            reconstructByBits(lastResponse, cumulativeSubtracted);
        }

        vector<u32> sample = makeSampleFromCandidates(candidates, 8000);

        int largestBucket = 0;
        long long x = chooseQueryFromSample(
            sample, cumulativeSubtracted, minimumCurrent, largestBucket
        );

        if (x == 0 ||
            largestBucket >= static_cast<int>(sample.size())) {
            reconstructByBits(lastResponse, cumulativeSubtracted);
        }

        int response = askQuery(x);
        ++queriesUsed;
        cumulativeSubtracted += x;
        lastResponse = response;

        size_t writePos = 0;
        long long sub = cumulativeSubtracted;

        for (size_t i = 0; i < candidates.size(); ++i) {
            long long remaining =
                static_cast<long long>(candidates[i]) - sub;
            if (remaining >= 0 &&
                __builtin_popcount(static_cast<u32>(remaining)) == response) {
                candidates[writePos++] = candidates[i];
            }
        }
        candidates.resize(writePos);

        if (candidates.empty()) {
            reconstructByBits(lastResponse, cumulativeSubtracted);
        }
    }
}

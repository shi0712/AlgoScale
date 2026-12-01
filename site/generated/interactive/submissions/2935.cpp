#include <bits/stdc++.h>
using namespace std;

using u64 = unsigned long long;

static int n;
static string baseline;
static vector<double> logTable;
static int bucketCount[65];

static int ask(const string& sheet) {
    cout << sheet << '\n';
    cout.flush();

    int reply;
    if (!(cin >> reply) || reply < 0) exit(0);
    if (reply == n) exit(0);
    return reply;
}

static double evaluateMask(
    u64 mask,
    const vector<u64>& candidates,
    bool mayFinish
) {
    int bits = __builtin_popcountll(mask);
    fill(bucketCount, bucketCount + bits + 1, 0);

    for (u64 candidate : candidates) {
        ++bucketCount[__builtin_popcountll(candidate & mask)];
    }

    double total = static_cast<double>(candidates.size());
    double score = 0.0;

    for (int value = 0; value <= bits; ++value) {
        int count = bucketCount[value];
        if (count == 0) continue;

        double remaining;
        if (mayFinish && value == 0 && count == 1) {
            remaining = 0.0;
        } else {
            remaining = 1.0 + logTable[count] / 2.8;
        }

        score += static_cast<double>(count) / total * remaining;
    }

    return score;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;

    constexpr size_t LIMIT = size_t{1} << 17;

    logTable.resize(LIMIT + 1);
    for (size_t i = 1; i <= LIMIT; ++i) {
        logTable[i] = log2(static_cast<double>(i));
    }

    u64 seed = static_cast<u64>(
        chrono::high_resolution_clock::now().time_since_epoch().count()
    );
    seed ^= static_cast<u64>(random_device{}()) << 1;
    seed ^= 0x9E3779B97F4A7C15ULL;
    mt19937_64 rng(seed);

    baseline.assign(n, 'T');
    for (char& answer : baseline) {
        if (rng() & 1ULL) answer = 'F';
    }

    int baselineScore = ask(baseline);

    vector<int> value(n, -1);

    int slotPosition[64];
    fill(begin(slotPosition), end(slotPosition), -1);

    vector<int> freeSlots;
    for (int bit = 63; bit >= 0; --bit) {
        freeSlots.push_back(bit);
    }

    u64 activeMask = 0;
    vector<u64> candidates(1, 0);
    vector<u64> temporary;
    vector<u64> sample;

    int nextPosition = 0;
    int resolvedOnes = 0;

    while (true) {
        while (
            nextPosition < n &&
            candidates.size() * 2 <= LIMIT &&
            !freeSlots.empty()
        ) {
            int bit = freeSlots.back();
            freeSlots.pop_back();

            slotPosition[bit] = nextPosition++;
            activeMask |= 1ULL << bit;

            u64 bitMask = 1ULL << bit;
            temporary.clear();
            temporary.reserve(candidates.size() * 2);

            for (u64 candidate : candidates) {
                candidate &= ~bitMask;
                temporary.push_back(candidate);
                temporary.push_back(candidate | bitMask);
            }

            candidates.swap(temporary);
        }

        int remainingPositions = n - nextPosition;
        int requiredOnes = baselineScore - resolvedOnes;

        temporary.clear();
        temporary.reserve(candidates.size());

        for (u64 candidate : candidates) {
            int activeOnes =
                __builtin_popcountll(candidate & activeMask);

            if (
                activeOnes <= requiredOnes &&
                requiredOnes <= activeOnes + remainingPositions
            ) {
                temporary.push_back(candidate);
            }
        }

        candidates.swap(temporary);
        if (candidates.empty()) return 0;

        u64 allOnes = ~0ULL;
        u64 anyOnes = 0;

        for (u64 candidate : candidates) {
            allOnes &= candidate;
            anyOnes |= candidate;
        }

        u64 determined = activeMask & (allOnes | ~anyOnes);

        while (determined) {
            int bit = __builtin_ctzll(determined);
            determined &= determined - 1;

            int bitValue = static_cast<int>((allOnes >> bit) & 1ULL);
            int position = slotPosition[bit];

            value[position] = bitValue;
            resolvedOnes += bitValue;

            activeMask &= ~(1ULL << bit);
            slotPosition[bit] = -1;
            freeSlots.push_back(bit);
        }

        if (activeMask == 0) {
            if (nextPosition == n) break;
            continue;
        }

        if (
            nextPosition < n &&
            candidates.size() * 2 <= LIMIT &&
            !freeSlots.empty()
        ) {
            continue;
        }

        int activeSlots[64];
        int activeCount = 0;

        for (int bit = 0; bit < 64; ++bit) {
            if ((activeMask >> bit) & 1ULL) {
                activeSlots[activeCount++] = bit;
            }
        }

        size_t candidateCount = candidates.size();
        bool exactEvaluation = candidateCount <= 4096;

        const vector<u64>* evaluationSet;

        if (exactEvaluation) {
            evaluationSet = &candidates;
        } else {
            sample.clear();
            sample.reserve(2048);

            for (int i = 0; i < 2048; ++i) {
                sample.push_back(candidates[rng() % candidateCount]);
            }

            evaluationSet = &sample;
        }

        u64 bestMask = 0;
        double bestScore = numeric_limits<double>::infinity();

        bool useCompleteGuesses =
            nextPosition == n &&
            exactEvaluation &&
            candidateCount <= 256;

        if (useCompleteGuesses) {
            for (u64 candidate : candidates) {
                u64 mask = (~candidate) & activeMask;
                if (mask == 0) continue;

                double score =
                    evaluateMask(mask, *evaluationSet, true);

                if (score < bestScore) {
                    bestScore = score;
                    bestMask = mask;
                }
            }
        }

        for (int i = 0; i < activeCount; ++i) {
            u64 mask = 1ULL << activeSlots[i];
            double score =
                evaluateMask(mask, *evaluationSet, false);

            if (score < bestScore) {
                bestScore = score;
                bestMask = mask;
            }
        }

        for (int iteration = 0; iteration < 120; ++iteration) {
            int threshold;

            switch (iteration & 3) {
                case 0: threshold = 500; break;
                case 1: threshold = 300; break;
                case 2: threshold = 700; break;
                default:
                    threshold = 100 + static_cast<int>(rng() % 800);
                    break;
            }

            u64 mask = 0;

            for (int i = 0; i < activeCount; ++i) {
                if (static_cast<int>(rng() % 1000) < threshold) {
                    mask |= 1ULL << activeSlots[i];
                }
            }

            if (mask == 0) continue;

            double score =
                evaluateMask(mask, *evaluationSet, false);

            if (score < bestScore) {
                bestScore = score;
                bestMask = mask;
            }
        }

        u64 currentMask = bestMask;
        double currentScore = bestScore;

        for (int iteration = 0; iteration < 250; ++iteration) {
            int bit = activeSlots[rng() % activeCount];
            u64 nextMask = currentMask ^ (1ULL << bit);

            if (nextMask == 0) continue;

            double score =
                evaluateMask(nextMask, *evaluationSet, false);

            if (score + 1e-12 < currentScore) {
                currentScore = score;
                currentMask = nextMask;
            }
        }

        if (currentScore < bestScore) {
            bestScore = currentScore;
            bestMask = currentMask;
        }

        if (bestMask == 0) {
            bestMask = 1ULL << activeSlots[0];
        }

        int firstResult = -1;
        bool informative = false;

        for (u64 candidate : candidates) {
            int result = __builtin_popcountll(candidate & bestMask);

            if (firstResult == -1) {
                firstResult = result;
            } else if (result != firstResult) {
                informative = true;
                break;
            }
        }

        if (!informative) {
            bestMask = 1ULL << activeSlots[0];
        }

        string sheet = baseline;

        for (int position = 0; position < n; ++position) {
            if (value[position] == 0) {
                sheet[position] =
                    baseline[position] == 'T' ? 'F' : 'T';
            }
        }

        u64 selected = bestMask;

        while (selected) {
            int bit = __builtin_ctzll(selected);
            selected &= selected - 1;

            int position = slotPosition[bit];
            sheet[position] =
                baseline[position] == 'T' ? 'F' : 'T';
        }

        int flipped = 0;
        for (int position = 0; position < n; ++position) {
            flipped += sheet[position] != baseline[position];
        }

        int reply = ask(sheet);
        int doubledSubsetSum =
            baselineScore + flipped - reply;

        if (doubledSubsetSum < 0 || (doubledSubsetSum & 1)) {
            return 0;
        }

        int subsetSum = doubledSubsetSum / 2;

        temporary.clear();
        temporary.reserve(candidates.size());

        for (u64 candidate : candidates) {
            if (
                __builtin_popcountll(candidate & bestMask) ==
                subsetSum
            ) {
                temporary.push_back(candidate);
            }
        }

        candidates.swap(temporary);
        if (candidates.empty()) return 0;
    }

    string answer = baseline;

    for (int position = 0; position < n; ++position) {
        if (value[position] == 0) {
            answer[position] =
                baseline[position] == 'T' ? 'F' : 'T';
        }
    }

    ask(answer);
    return 0;
}

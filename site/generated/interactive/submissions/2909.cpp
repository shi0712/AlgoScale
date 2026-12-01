#include <bits/stdc++.h>
using namespace std;

int main() {
    int n;
    if (scanf("%d", &n) != 1) return 0;

    vector<int> rankAt(n + 3), posOfRank(n + 3);
    vector<int> candidates(n + 3), countLess(n + 3);
    vector<char> intervalParity(n + 3);
    vector<char> selectedRank(n + 3), suffixParity(n + 3);
    vector<char> pattern(n + 3), queried(n + 3);
    vector<unsigned long long> bitset((n >> 6) + 3);

    rankAt[1] = 1;
    posOfRank[1] = 1;

    if (n == 1) {
        printf("! 1\n");
        fflush(stdout);
        return 0;
    }

    for (int k = 2; k <= n; ++k) {
        const int previous = k - 1;

        fill(queried.begin(), queried.begin() + k + 1, 0);
        queried[k] = 1;

        int candidateCount = previous + 1;
        for (int r = 0; r <= previous; ++r)
            candidates[r] = r;

        auto computePattern = [&](int suffixLength) {
            fill(selectedRank.begin(),
                 selectedRank.begin() + previous + 1, 0);

            for (int j = 1; j <= suffixLength; ++j)
                selectedRank[rankAt[k - j]] = 1;

            suffixParity[previous] = 0;
            for (int r = previous - 1; r >= 0; --r)
                suffixParity[r] =
                    suffixParity[r + 1] ^ selectedRank[r + 1];

            for (int i = 0; i < candidateCount; ++i)
                pattern[i] = suffixParity[candidates[i]];
        };

        auto issueQuery = [&](int left) {
            computePattern(k - left);

            printf("? %d %d\n", left, k);
            fflush(stdout);

            int response;
            if (scanf("%d", &response) != 1 || response == -1)
                exit(0);

            int wanted = response ^ intervalParity[left];
            queried[left] = 1;

            int newCount = 0;
            for (int i = 0; i < candidateCount; ++i) {
                if (pattern[i] == wanted)
                    candidates[newCount++] = candidates[i];
            }

            if (newCount == 0) exit(0);
            candidateCount = newCount;
        };

        bool firstQuery = true;

        while (candidateCount > 1) {
            int bestLength = -1;
            int bestScore = -1;

            if (firstQuery) {
                firstQuery = false;
                bestLength = previous;
                bestScore = candidateCount / 2;
            } else {
                int pointer = 0;
                for (int value = 1; value <= previous; ++value) {
                    while (pointer < candidateCount &&
                           candidates[pointer] < value)
                        ++pointer;
                    countLess[value] = pointer;
                }

                int words = (candidateCount + 63) >> 6;
                fill(bitset.begin(), bitset.begin() + words, 0ULL);

                bool globalFlip = false;
                int ones = 0;

                for (int length = 1; length <= previous; ++length) {
                    int value = rankAt[k - length];
                    int prefixSize = countLess[value];

                    if (prefixSize == candidateCount) {
                        globalFlip = !globalFlip;
                        ones = candidateCount - ones;
                    } else if (prefixSize > 0) {
                        int fullWords = prefixSize >> 6;
                        int remainingBits = prefixSize & 63;
                        int rawOnesBefore = 0;

                        for (int w = 0; w < fullWords; ++w) {
                            rawOnesBefore +=
                                __builtin_popcountll(bitset[w]);
                            bitset[w] = ~bitset[w];
                        }

                        if (remainingBits) {
                            unsigned long long mask =
                                (1ULL << remainingBits) - 1;
                            rawOnesBefore += __builtin_popcountll(
                                bitset[fullWords] & mask);
                            bitset[fullWords] ^= mask;
                        }

                        int actualOnesBefore =
                            globalFlip
                                ? prefixSize - rawOnesBefore
                                : rawOnesBefore;
                        ones += prefixSize - 2 * actualOnesBefore;
                    }

                    int left = k - length;
                    if (queried[left]) continue;

                    int score = min(ones, candidateCount - ones);
                    if (score > bestScore) {
                        bestScore = score;
                        bestLength = length;
                        if (bestScore == candidateCount / 2)
                            break;
                    }
                }
            }

            if (bestScore <= 0) exit(0);

            if (bestScore * 7 >= candidateCount * 2) {
                issueQuery(k - bestLength);
                continue;
            }

            int threshold = candidates[candidateCount / 2];
            int position = posOfRank[threshold];
            int possibleLeft[2] = {position, position + 1};

            for (int step = 0; step < 2; ++step) {
                if (candidates[0] >= threshold ||
                    candidates[candidateCount - 1] < threshold)
                    break;

                int chosenLeft = -1;
                int chosenScore = 0;

                for (int index = 0; index < 2; ++index) {
                    int left = possibleLeft[index];
                    if (left < 1 || left > k || queried[left])
                        continue;

                    computePattern(k - left);

                    int ones = 0;
                    for (int i = 0; i < candidateCount; ++i)
                        ones += pattern[i];

                    int score = min(ones, candidateCount - ones);
                    if (score > chosenScore) {
                        chosenScore = score;
                        chosenLeft = left;
                    }
                }

                if (chosenLeft == -1) exit(0);
                issueQuery(chosenLeft);
            }
        }

        int insertionRank = candidates[0];

        int greaterParity = 0;
        for (int left = k - 1; left >= 1; --left) {
            greaterParity ^= (rankAt[left] > insertionRank);
            intervalParity[left] ^= greaterParity;
        }
        intervalParity[k] = 0;

        for (int i = 1; i < k; ++i) {
            if (rankAt[i] > insertionRank)
                ++rankAt[i];
        }
        rankAt[k] = insertionRank + 1;

        for (int i = 1; i <= k; ++i)
            posOfRank[rankAt[i]] = i;
    }

    printf("!");
    for (int i = 1; i <= n; ++i)
        printf(" %d", rankAt[i]);
    printf("\n");
    fflush(stdout);

    return 0;
}

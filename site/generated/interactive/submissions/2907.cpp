#include <bits/stdc++.h>
using namespace std;

static int n, missingColumn, xorLimit;
static vector<int> rowAnswer, answerPosition;
static vector<int> candidateValue, candidateMissing;

static int query(int i, int j) {
    cout << "? " << i << ' ' << j << '\n' << flush;

    int result;
    if (!(cin >> result) || result < 0)
        exit(0);

    return result;
}

static inline int permutationValue(int candidate, int index) {
    int x = candidateValue[candidate] ^ index;
    int position = answerPosition[x];
    return position == -1 ? missingColumn : position;
}

static void answer(int classSize, int candidate) {
    cout << "!\n" << classSize << '\n';

    for (int i = 0; i < n; ++i) {
        if (i)
            cout << ' ';
        cout << permutationValue(candidate, i);
    }

    cout << '\n' << flush;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n))
        return 0;

    if (n == 1) {
        cout << "!\n1\n0\n" << flush;
        return 0;
    }

    if (n == 2) {
        cout << "!\n2\n0 1\n" << flush;
        return 0;
    }

    xorLimit = 1;
    while (xorLimit < n)
        xorLimit <<= 1;

    missingColumn = n - 1;
    rowAnswer.resize(n - 1);
    answerPosition.assign(xorLimit, -1);

    for (int j = 0; j < n - 1; ++j) {
        rowAnswer[j] = query(0, j);
        answerPosition[rowAnswer[j]] = j;
    }

    int totalXor = 0;
    for (int value = 0; value < n; ++value)
        totalXor ^= value;

    vector<int> seen(n, -1);

    for (int value = 0; value < n; ++value) {
        bool valid = true;
        int usedXor = 0;

        for (int j = 0; j < n - 1; ++j) {
            int x = value ^ rowAnswer[j];

            if (x >= n || seen[x] == value) {
                valid = false;
                break;
            }

            seen[x] = value;
            usedXor ^= x;
        }

        if (!valid)
            continue;

        int missingValue = totalXor ^ usedXor;
        int p0;

        if (answerPosition[value] != -1) {
            p0 = answerPosition[value];
        } else {
            if (missingValue != 0)
                continue;
            p0 = missingColumn;
        }

        if (p0 != value)
            continue;

        candidateValue.push_back(value);
        candidateMissing.push_back(missingValue);
    }

    const int candidateCount = static_cast<int>(candidateValue.size());
    if (candidateCount == 0)
        return 0;

    const int signatureLength = n + 1;
    vector<uint16_t> signatures(
        static_cast<size_t>(candidateCount) * signatureLength
    );

    for (int candidate = 0; candidate < candidateCount; ++candidate) {
        size_t base = static_cast<size_t>(candidate) * signatureLength;

        for (int i = 0; i < n; ++i) {
            signatures[base + i] = static_cast<uint16_t>(
                permutationValue(candidate, i) ^ candidateValue[candidate]
            );
        }

        signatures[base + n] = static_cast<uint16_t>(
            candidateMissing[candidate] ^ candidateValue[candidate]
        );
    }

    vector<int> order(candidateCount), temporary(candidateCount);
    iota(order.begin(), order.end(), 0);

    vector<int> counts(xorLimit);

    for (int position = signatureLength - 1; position >= 0; --position) {
        fill(counts.begin(), counts.end(), 0);

        for (int candidate : order) {
            uint16_t value =
                signatures[static_cast<size_t>(candidate) * signatureLength +
                           position];
            ++counts[value];
        }

        int prefix = 0;
        for (int value = 0; value < xorLimit; ++value) {
            int amount = counts[value];
            counts[value] = prefix;
            prefix += amount;
        }

        for (int candidate : order) {
            uint16_t value =
                signatures[static_cast<size_t>(candidate) * signatureLength +
                           position];
            temporary[counts[value]++] = candidate;
        }

        order.swap(temporary);
    }

    vector<int> classRepresentative;
    vector<int> classSize;

    for (int candidate : order) {
        bool sameAsPrevious = false;

        if (!classRepresentative.empty()) {
            int representative = classRepresentative.back();
            const uint16_t* first =
                signatures.data() +
                static_cast<size_t>(candidate) * signatureLength;
            const uint16_t* second =
                signatures.data() +
                static_cast<size_t>(representative) * signatureLength;

            sameAsPrevious =
                memcmp(first, second,
                       static_cast<size_t>(signatureLength) *
                           sizeof(uint16_t)) == 0;
        }

        if (!sameAsPrevious) {
            classRepresentative.push_back(candidate);
            classSize.push_back(1);
        } else {
            ++classSize.back();
        }
    }

    vector<uint16_t>().swap(signatures);
    vector<int>().swap(order);
    vector<int>().swap(temporary);
    vector<int>().swap(counts);

    int classCount = static_cast<int>(classRepresentative.size());

    if (classCount == 1) {
        answer(classSize[0], classRepresentative[0]);
        return 0;
    }

    const int queryCount = 2 * n;
    const size_t frequencySize =
        static_cast<size_t>(queryCount) * xorLimit;

    vector<uint16_t> frequency(frequencySize, 0);
    vector<long long> squareSum(queryCount, 0);
    vector<int> distinctCount(queryCount, 0);

    auto addValue = [&](int queryId, int value) {
        uint16_t& current =
            frequency[static_cast<size_t>(queryId) * xorLimit + value];

        squareSum[queryId] += 2LL * current + 1;
        if (current == 0)
            ++distinctCount[queryId];
        ++current;
    };

    for (int classId = 0; classId < classCount; ++classId) {
        int candidate = classRepresentative[classId];

        for (int i = 0; i < n; ++i) {
            int p = permutationValue(candidate, i);

            addValue(i, p ^ candidateValue[candidate] ^ rowAnswer[0]);
            addValue(n + i, p ^ candidateMissing[candidate]);
        }
    }

    vector<int> activeClasses(classCount);
    iota(activeClasses.begin(), activeClasses.end(), 0);

    vector<char> usedQuery(queryCount, false);
    usedQuery[0] = true;

    auto predictedAnswer = [&](int classId, int queryId) {
        int candidate = classRepresentative[classId];
        int i = queryId % n;
        int p = permutationValue(candidate, i);

        if (queryId < n)
            return p ^ candidateValue[candidate] ^ rowAnswer[0];

        return p ^ candidateMissing[candidate];
    };

    auto removeValue = [&](int queryId, int value) {
        uint16_t& current =
            frequency[static_cast<size_t>(queryId) * xorLimit + value];

        squareSum[queryId] -= 2LL * current - 1;
        if (current == 1)
            --distinctCount[queryId];
        --current;
    };

    while (activeClasses.size() > 1) {
        long long bestSquareSum = LLONG_MAX;
        int bestDistinctCount = -1;
        int bestQuery = -1;

        for (int queryId = 0; queryId < queryCount; ++queryId) {
            if (usedQuery[queryId] || distinctCount[queryId] <= 1)
                continue;

            if (squareSum[queryId] < bestSquareSum ||
                (squareSum[queryId] == bestSquareSum &&
                 distinctCount[queryId] > bestDistinctCount)) {
                bestSquareSum = squareSum[queryId];
                bestDistinctCount = distinctCount[queryId];
                bestQuery = queryId;
            }
        }

        if (bestQuery == -1)
            return 0;

        usedQuery[bestQuery] = true;

        int i = bestQuery % n;
        int actualAnswer =
            query(i, bestQuery < n ? 0 : missingColumn);

        vector<int> nextActive;
        vector<int> removed;
        nextActive.reserve(activeClasses.size());
        removed.reserve(activeClasses.size());

        for (int classId : activeClasses) {
            if (predictedAnswer(classId, bestQuery) == actualAnswer)
                nextActive.push_back(classId);
            else
                removed.push_back(classId);
        }

        if (nextActive.empty())
            return 0;

        for (int classId : removed) {
            int candidate = classRepresentative[classId];

            for (int row = 0; row < n; ++row) {
                int p = permutationValue(candidate, row);

                removeValue(
                    row,
                    p ^ candidateValue[candidate] ^ rowAnswer[0]
                );
                removeValue(
                    n + row,
                    p ^ candidateMissing[candidate]
                );
            }
        }

        activeClasses.swap(nextActive);
    }

    int finalClass = activeClasses[0];
    answer(classSize[finalClass], classRepresentative[finalClass]);
    return 0;
}

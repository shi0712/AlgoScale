#include <bits/stdc++.h>
using namespace std;

static constexpr int K = 8;

static constexpr int A = 0;
static constexpr int B = 1;
static constexpr int C = 2;
static constexpr int D = 3;
static constexpr int FRESH = 4;

static constexpr int honestNext[4] = {-1, A, B, B};
static constexpr int dishonestNext[4] = {C, C, D, -1};

static int offsets[K + 2];
static vector<int> valueDP;
static vector<int> childStart;
static vector<int> children;
static bool dpBuilt = false;

static int encodeState(const int* state, int size) {
    int code = 0;
    for (int i = 0; i < size; ++i) {
        code |= state[i] << (2 * i);
    }
    return offsets[size] + code;
}

static void buildEndgameDP() {
    if (dpBuilt) return;
    dpBuilt = true;

    offsets[0] = 0;
    for (int size = 0; size <= K; ++size) {
        offsets[size + 1] = offsets[size] + (1 << (2 * size));
    }

    const int totalStates = offsets[K + 1];
    childStart.assign(totalStates + 1, 0);

    for (int size = 3; size <= K; ++size) {
        const int entriesPerState = size * (size + 1);
        const int stateCount = 1 << (2 * size);

        for (int code = 0; code < stateCount; ++code) {
            childStart[offsets[size] + code + 1] = entriesPerState;
        }
    }

    for (int i = 0; i < totalStates; ++i) {
        childStart[i + 1] += childStart[i];
    }

    children.assign(childStart[totalStates], 0);

    int state[K];

    for (int size = 3; size <= K; ++size) {
        const int stateCount = 1 << (2 * size);

        for (int code = 0; code < stateCount; ++code) {
            const int index = offsets[size] + code;

            for (int i = 0; i < size; ++i) {
                state[i] = (code >> (2 * i)) & 3;
            }

            int pointer = childStart[index];

            for (int left = 0; left < size; ++left) {
                for (int right = left; right < size; ++right) {
                    int codeOne = 0;
                    int codeZero = 0;
                    int sizeOne = 0;
                    int sizeZero = 0;

                    for (int candidate = 0; candidate < size; ++candidate) {
                        const bool inside =
                            left <= candidate && candidate <= right;

                        int nextOne = inside
                            ? honestNext[state[candidate]]
                            : dishonestNext[state[candidate]];

                        if (nextOne >= 0) {
                            codeOne |= nextOne << (2 * sizeOne);
                            ++sizeOne;
                        }

                        int nextZero = inside
                            ? dishonestNext[state[candidate]]
                            : honestNext[state[candidate]];

                        if (nextZero >= 0) {
                            codeZero |= nextZero << (2 * sizeZero);
                            ++sizeZero;
                        }
                    }

                    children[pointer++] = offsets[sizeOne] + codeOne;
                    children[pointer++] = offsets[sizeZero] + codeZero;
                }
            }
        }
    }

    valueDP.assign(totalStates, INT_MAX);

    for (int size = 0; size <= 2; ++size) {
        const int stateCount = 1 << (2 * size);
        for (int code = 0; code < stateCount; ++code) {
            valueDP[offsets[size] + code] = 0;
        }
    }

    for (int depth = 1;; ++depth) {
        bool changed = false;

        for (int size = 3; size <= K; ++size) {
            const int stateCount = 1 << (2 * size);

            for (int code = 0; code < stateCount; ++code) {
                const int index = offsets[size] + code;
                if (valueDP[index] != INT_MAX) continue;

                for (int pointer = childStart[index];
                     pointer < childStart[index + 1];
                     pointer += 2) {
                    const int first = valueDP[children[pointer]];
                    const int second = valueDP[children[pointer + 1]];

                    if (first < depth && second < depth) {
                        valueDP[index] = depth;
                        changed = true;
                        break;
                    }
                }
            }
        }

        if (!changed) break;
    }
}

static pair<int, int> greedyInterval(
    const vector<int>& alive,
    const vector<int>& state
) {
    static constexpr long long LARGE = 165580141LL;
    static constexpr long long SMALL = 63245986LL;

    const int size = static_cast<int>(alive.size());
    vector<long long> prefix(size + 1, 0);

    for (int i = 0; i < size; ++i) {
        long long contribution;

        switch (state[alive[i]]) {
            case A:
                contribution = LARGE;
                break;
            case B:
                contribution = SMALL;
                break;
            case C:
                contribution = -SMALL;
                break;
            default:
                contribution = -LARGE;
                break;
        }

        prefix[i + 1] = prefix[i] + contribution;
    }

    const long long total = prefix[size];
    set<pair<long long, int>> previous;

    long long bestDifference = LLONG_MAX;
    int bestLeft = 0;
    int bestRightExclusive = 1;

    for (int rightExclusive = 1;
         rightExclusive <= size;
         ++rightExclusive) {
        previous.insert({
            2 * prefix[rightExclusive - 1],
            rightExclusive - 1
        });

        const long long target =
            2 * prefix[rightExclusive] - total;

        auto consider = [&](set<pair<long long, int>>::iterator it) {
            if (it == previous.end()) return;

            const long long difference =
                llabs(it->first - target);

            if (difference < bestDifference) {
                bestDifference = difference;
                bestLeft = it->second;
                bestRightExclusive = rightExclusive;
            }
        };

        auto it = previous.lower_bound({target, INT_MIN});
        consider(it);

        if (it != previous.begin()) {
            consider(prev(it));
        }
    }

    return {
        alive[bestLeft],
        alive[bestRightExclusive - 1]
    };
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    vector<int> state(n + 1, FRESH);
    vector<int> alive(n);
    iota(alive.begin(), alive.end(), 1);

    bool firstQuery = true;

    while (alive.size() > 2) {
        const int size = static_cast<int>(alive.size());
        int left = -1;
        int right = -1;

        if (firstQuery) {
            if (n <= K) {
                buildEndgameDP();

                int bestWorst = INT_MAX;
                long long bestSum = LLONG_MAX;
                int branchOne[K];
                int branchZero[K];

                for (int queryLeft = 1;
                     queryLeft <= n;
                     ++queryLeft) {
                    for (int queryRight = queryLeft;
                         queryRight <= n;
                         ++queryRight) {
                        for (int candidate = 1;
                             candidate <= n;
                             ++candidate) {
                            const bool inside =
                                queryLeft <= candidate &&
                                candidate <= queryRight;

                            branchOne[candidate - 1] =
                                inside ? B : C;
                            branchZero[candidate - 1] =
                                inside ? C : B;
                        }

                        const int oneValue =
                            valueDP[encodeState(branchOne, n)];
                        const int zeroValue =
                            valueDP[encodeState(branchZero, n)];

                        const int worst =
                            max(oneValue, zeroValue);
                        const long long sum =
                            static_cast<long long>(oneValue) +
                            zeroValue;

                        if (worst < bestWorst ||
                            (worst == bestWorst &&
                             sum < bestSum)) {
                            bestWorst = worst;
                            bestSum = sum;
                            left = queryLeft;
                            right = queryRight;
                        }
                    }
                }
            }

            if (left < 0) {
                left = 1;
                right = max(1, n / 2);
            }
        } else if (size <= K) {
            buildEndgameDP();

            int compactState[K];
            for (int i = 0; i < size; ++i) {
                compactState[i] = state[alive[i]];
            }

            const int index = encodeState(compactState, size);
            int bestWorst = INT_MAX;
            long long bestSum = LLONG_MAX;
            int pointer = childStart[index];

            for (int intervalLeft = 0;
                 intervalLeft < size;
                 ++intervalLeft) {
                for (int intervalRight = intervalLeft;
                     intervalRight < size;
                     ++intervalRight) {
                    const int oneValue =
                        valueDP[children[pointer]];
                    const int zeroValue =
                        valueDP[children[pointer + 1]];
                    pointer += 2;

                    const int worst =
                        max(oneValue, zeroValue);
                    const long long sum =
                        static_cast<long long>(oneValue) +
                        zeroValue;

                    if (worst < bestWorst ||
                        (worst == bestWorst &&
                         sum < bestSum)) {
                        bestWorst = worst;
                        bestSum = sum;
                        left = alive[intervalLeft];
                        right = alive[intervalRight];
                    }
                }
            }
        }

        if (left < 0) {
            tie(left, right) = greedyInterval(alive, state);
        }

        cout << "? " << left << ' ' << right << '\n' << flush;

        int raised;
        if (!(cin >> raised)) return 0;
        if (raised == -1) return 0;

        const int length = right - left + 1;
        if (raised != length && raised != length - 1) {
            return 0;
        }

        const int claimedInside = (raised == length - 1);

        vector<int> nextAlive;
        nextAlive.reserve(alive.size());

        for (int candidate : alive) {
            const int actuallyInside =
                left <= candidate && candidate <= right;
            const int dishonest =
                claimedInside ^ actuallyInside;

            int nextState;

            if (state[candidate] == FRESH) {
                nextState = dishonest ? C : B;
            } else {
                nextState = dishonest
                    ? dishonestNext[state[candidate]]
                    : honestNext[state[candidate]];
            }

            if (nextState >= 0) {
                state[candidate] = nextState;
                nextAlive.push_back(candidate);
            }
        }

        alive.swap(nextAlive);
        firstQuery = false;

        if (alive.empty()) return 0;
    }

    const int firstAnswer = alive[0];
    const int secondAnswer =
        alive.size() == 2
            ? alive[1]
            : (firstAnswer == 1 ? 2 : 1);

    cout << "! " << firstAnswer << '\n' << flush;

    int result;
    if (!(cin >> result)) return 0;
    if (result == -1) return 0;
    if (result != 0 && result != 1) return 0;

    if (result == 0) {
        cout << "! " << secondAnswer << '\n' << flush;

        if (!(cin >> result)) return 0;
        if (result == -1) return 0;
        if (result != 0 && result != 1) return 0;
    }

    cout << "#\n" << flush;
    return 0;
}

#include <bits/stdc++.h>
using namespace std;

using u64 = unsigned long long;

struct Hypothesis {
    int position;
    bool unique;
};

int n;
int currentK;

[[noreturn]] void terminateNow() {
    exit(0);
}

int readResponse() {
    int value;
    if (!(cin >> value)) terminateNow();
    if (value == -1 || value == 1) terminateNow();
    return value;
}

void rotateWheel(int wheel, int delta) {
    delta %= n;
    if (delta == 0) return;

    cout << wheel << ' ' << delta << '\n';
    cout.flush();
    currentK = readResponse();
}

int popcount(u64 mask) {
    return __builtin_popcountll(mask);
}

bool deduceOccupancy(const vector<int>& observations,
                     vector<int>& status) {
    int visited = 0;
    int minimum = INT_MAX;
    int maximum = INT_MIN;

    for (int value : observations) {
        if (value == -1) continue;
        ++visited;
        minimum = min(minimum, value);
        maximum = max(maximum, value);
    }

    int unvisited = n - visited;
    status.assign(n, -1);

    if (minimum != maximum) {
        if (maximum != minimum + 1) return false;

        int occupiedCount = minimum;
        int knownOccupied = 0;

        for (int position = 0; position < n; ++position) {
            if (observations[position] == -1) continue;
            if (observations[position] == minimum) {
                status[position] = 1;
                ++knownOccupied;
            } else {
                status[position] = 0;
            }
        }

        int remainingOccupied = occupiedCount - knownOccupied;
        if (remainingOccupied < 0 || remainingOccupied > unvisited) {
            return false;
        }

        if (remainingOccupied == 0) {
            for (int& value : status) {
                if (value == -1) value = 0;
            }
            return true;
        }

        if (remainingOccupied == unvisited) {
            for (int& value : status) {
                if (value == -1) value = 1;
            }
            return true;
        }

        return false;
    }

    int response = minimum;

    bool allVisitedAreOccupied = false;
    bool allVisitedAreEmpty = false;

    {
        int occupiedCount = response;
        int remainingOccupied = occupiedCount - visited;

        allVisitedAreOccupied =
            occupiedCount >= 1 &&
            occupiedCount <= n - 1 &&
            remainingOccupied >= 0 &&
            remainingOccupied <= unvisited;
    }

    {
        int occupiedCount = response - 1;

        allVisitedAreEmpty =
            occupiedCount >= 1 &&
            occupiedCount <= n - 1 &&
            occupiedCount <= unvisited;
    }

    if (allVisitedAreOccupied == allVisitedAreEmpty) return false;

    if (allVisitedAreOccupied) {
        int remainingOccupied = response - visited;
        if (remainingOccupied != 0 &&
            remainingOccupied != unvisited) {
            return false;
        }

        for (int position = 0; position < n; ++position) {
            if (observations[position] != -1) {
                status[position] = 1;
            } else {
                status[position] =
                    (remainingOccupied == unvisited ? 1 : 0);
            }
        }
        return true;
    }

    int occupiedCount = response - 1;
    if (occupiedCount != 0 && occupiedCount != unvisited) {
        return false;
    }

    for (int position = 0; position < n; ++position) {
        if (observations[position] != -1) {
            status[position] = 0;
        } else {
            status[position] =
                (occupiedCount == unvisited ? 1 : 0);
        }
    }
    return true;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;
    if (!(cin >> currentK)) return 0;
    if (currentK == -1 || currentK == 1) return 0;

    vector<int> observations(n, -1);
    observations[0] = currentK;

    vector<int> occupancyStatus;
    int anchorPosition = 0;
    int visited = 1;

    while (!deduceOccupancy(observations, occupancyStatus)) {
        if (visited == n) return 0;

        rotateWheel(1, 1);
        anchorPosition = (anchorPosition + 1) % n;

        if (observations[anchorPosition] != -1) return 0;
        observations[anchorPosition] = currentK;
        ++visited;
    }

    u64 unresolvedMask = 0;
    int target = -1;

    for (int position = 0; position < n; ++position) {
        if (occupancyStatus[position] == 1) {
            unresolvedMask |= 1ULL << position;
        } else if (target == -1) {
            target = position;
        }
    }

    if (target == -1 || unresolvedMask == 0) return 0;

    rotateWheel(1, target - anchorPosition);
    anchorPosition = target;

    int unresolvedWheels = n - 1;
    int fixedAtTarget = 0;

    for (int wheel = 2; wheel <= n; ++wheel) {
        int occupiedPositions = popcount(unresolvedMask);
        vector<Hypothesis> hypotheses;

        bool uniqueFeasible =
            (unresolvedWheels == 1 && occupiedPositions == 1) ||
            (unresolvedWheels >= 2 && occupiedPositions >= 2);

        bool duplicateFeasible =
            unresolvedWheels >= 2 &&
            occupiedPositions <= unresolvedWheels - 1;

        for (int position = 0; position < n; ++position) {
            if (((unresolvedMask >> position) & 1ULL) == 0) {
                continue;
            }

            if (uniqueFeasible) {
                hypotheses.push_back({position, true});
            }
            if (duplicateFeasible) {
                hypotheses.push_back({position, false});
            }
        }

        int displacement = 0;

        auto predict = [&](const Hypothesis& hypothesis,
                           int nextAnchor,
                           int nextDisplacement) {
            u64 occupied = unresolvedMask;

            if (hypothesis.unique) {
                occupied &= ~(1ULL << hypothesis.position);
            }

            if (fixedAtTarget > 0) {
                occupied |= 1ULL << target;
            }

            occupied |= 1ULL << nextAnchor;

            int movedPosition =
                (hypothesis.position + nextDisplacement) % n;
            occupied |= 1ULL << movedPosition;

            return popcount(occupied);
        };

        auto filterHypotheses = [&]() {
            vector<Hypothesis> remaining;
            remaining.reserve(hypotheses.size());

            for (const Hypothesis& hypothesis : hypotheses) {
                if (predict(hypothesis,
                            anchorPosition,
                            displacement) == currentK) {
                    remaining.push_back(hypothesis);
                }
            }

            hypotheses.swap(remaining);
        };

        filterHypotheses();
        if (hypotheses.empty()) return 0;

        while (hypotheses.size() > 1) {
            struct Choice {
                bool valid = false;
                bool moveAnchor = false;
                int value = -1;
                int worstBucket = INT_MAX;
                long long squareSum = LLONG_MAX;
                int savedPlacement = -1;
            } best;

            auto evaluate = [&](bool moveAnchor, int value) {
                int nextAnchor =
                    moveAnchor ? value : anchorPosition;
                int nextDisplacement =
                    moveAnchor ? displacement : value;

                int buckets[55] = {};
                for (const Hypothesis& hypothesis : hypotheses) {
                    int result = predict(
                        hypothesis, nextAnchor, nextDisplacement
                    );
                    ++buckets[result];
                }

                int worstBucket = 0;
                long long squareSum = 0;

                for (int result = 1; result <= n; ++result) {
                    worstBucket = max(worstBucket, buckets[result]);
                    squareSum +=
                        1LL * buckets[result] * buckets[result];
                }

                if (worstBucket ==
                    static_cast<int>(hypotheses.size())) {
                    return;
                }

                int savedPlacement = 0;
                for (const Hypothesis& hypothesis : hypotheses) {
                    int result = predict(
                        hypothesis, nextAnchor, nextDisplacement
                    );

                    int movedPosition =
                        (hypothesis.position + nextDisplacement) % n;

                    if (buckets[result] == 1 &&
                        movedPosition == target) {
                        ++savedPlacement;
                    }
                }

                auto candidateScore = make_tuple(
                    worstBucket, squareSum, -savedPlacement,
                    moveAnchor ? 1 : 0
                );

                auto bestScore = make_tuple(
                    best.worstBucket, best.squareSum,
                    -best.savedPlacement,
                    best.moveAnchor ? 1 : 0
                );

                if (!best.valid || candidateScore < bestScore) {
                    best.valid = true;
                    best.moveAnchor = moveAnchor;
                    best.value = value;
                    best.worstBucket = worstBucket;
                    best.squareSum = squareSum;
                    best.savedPlacement = savedPlacement;
                }
            };

            for (int nextDisplacement = 0;
                 nextDisplacement < n;
                 ++nextDisplacement) {
                if (nextDisplacement != displacement) {
                    evaluate(false, nextDisplacement);
                }
            }

            for (int nextAnchor = 0;
                 nextAnchor < n;
                 ++nextAnchor) {
                if (nextAnchor != anchorPosition) {
                    evaluate(true, nextAnchor);
                }
            }

            if (best.valid) {
                if (best.moveAnchor) {
                    rotateWheel(
                        1, best.value - anchorPosition
                    );
                    anchorPosition = best.value;
                } else {
                    rotateWheel(
                        wheel, best.value - displacement
                    );
                    displacement = best.value;
                }

                filterHypotheses();
                if (hypotheses.empty()) return 0;
                continue;
            }

            int setupAnchor = -1;
            int setupDisplacement = -1;
            int bestWorst = INT_MAX;
            long long bestSquareSum = LLONG_MAX;

            for (int nextAnchor = 0;
                 nextAnchor < n;
                 ++nextAnchor) {
                for (int nextDisplacement = 0;
                     nextDisplacement < n;
                     ++nextDisplacement) {
                    int buckets[55] = {};

                    for (const Hypothesis& hypothesis : hypotheses) {
                        int result = predict(
                            hypothesis,
                            nextAnchor,
                            nextDisplacement
                        );
                        ++buckets[result];
                    }

                    int worstBucket = 0;
                    long long squareSum = 0;

                    for (int result = 1; result <= n; ++result) {
                        worstBucket =
                            max(worstBucket, buckets[result]);
                        squareSum +=
                            1LL * buckets[result] * buckets[result];
                    }

                    if (worstBucket ==
                        static_cast<int>(hypotheses.size())) {
                        continue;
                    }

                    if (make_pair(worstBucket, squareSum) <
                        make_pair(bestWorst, bestSquareSum)) {
                        bestWorst = worstBucket;
                        bestSquareSum = squareSum;
                        setupAnchor = nextAnchor;
                        setupDisplacement = nextDisplacement;
                    }
                }
            }

            if (setupAnchor == -1) return 0;

            if (setupAnchor != anchorPosition) {
                rotateWheel(1, setupAnchor - anchorPosition);
                anchorPosition = setupAnchor;
            } else if (setupDisplacement != displacement) {
                rotateWheel(
                    wheel, setupDisplacement - displacement
                );
                displacement = setupDisplacement;
            } else {
                return 0;
            }

            filterHypotheses();
            if (hypotheses.empty()) return 0;
        }

        Hypothesis actual = hypotheses.front();
        int currentPosition =
            (actual.position + displacement) % n;

        if (currentPosition != target) {
            rotateWheel(wheel, target - currentPosition);
        }

        if (actual.unique) {
            unresolvedMask &= ~(1ULL << actual.position);
        }

        --unresolvedWheels;
        ++fixedAtTarget;
    }

    if (anchorPosition != target) {
        rotateWheel(1, target - anchorPosition);
    }

    return 0;
}

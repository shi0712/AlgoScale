#include <bits/stdc++.h>
using namespace std;

using int64 = long long;

static constexpr int64 MAX_M = 100000000000000LL;
static constexpr int64 CAP = 1000000000000000LL;
static constexpr int TMAX = 160;
static constexpr int CMAX = 170;
static constexpr int INF = 1000000000;

static int64 ways[TMAX + 1][CMAX + 2];

static int minimumQueries(int credit, int64 candidates) {
    if (candidates <= 1) return 0;

    credit = max(0, min(credit, CMAX + 1));
    if (ways[TMAX][credit] < candidates) return INF;

    int low = 0;
    int high = TMAX;

    while (low < high) {
        int mid = (low + high) / 2;
        if (ways[mid][credit] >= candidates) {
            high = mid;
        } else {
            low = mid + 1;
        }
    }

    return low;
}

static int estimate(int64 lower, int64 candidates, int64 balance) {
    if (candidates <= 1) return 0;
    if (lower <= 0 || balance < 0) return INF;

    int64 unit = lower + (candidates - 1) / 2;
    int best = INF;

    for (int farms = 0; farms <= 80; ++farms) {
        int64 available = balance + static_cast<int64>(farms) * lower;
        int64 credit64 = available / unit;
        int credit = static_cast<int>(min<int64>(credit64, CMAX + 1));

        int remaining = minimumQueries(credit, candidates);
        if (remaining < INF) {
            best = min(best, farms + remaining);
        }

        if (credit >= 60) break;
    }

    return best;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    for (int credit = 0; credit <= CMAX + 1; ++credit) {
        ways[0][credit] = 1;
    }

    for (int turns = 1; turns <= TMAX; ++turns) {
        ways[turns][CMAX + 1] =
            min(CAP, 2 * ways[turns - 1][CMAX + 1]);

        for (int credit = CMAX; credit >= 1; --credit) {
            ways[turns][credit] = min(
                CAP,
                ways[turns - 1][credit - 1] +
                ways[turns - 1][credit + 1]
            );
        }

        ways[turns][0] = ways[turns - 1][1];
    }

    int64 lower = 0;
    int64 upper = MAX_M;
    int64 balance = 1;

    int queryCount = 0;
    int consecutiveFarms = 0;

    while (lower < upper) {
        int64 candidates = upper - lower + 1;
        int64 query = 1;
        bool farm = false;

        if (queryCount >= 220) {
            if (lower == 0) {
                query = 1;
            } else if (upper > 2 * lower) {
                int64 target = min(upper, 2 * lower);
                if (balance >= target) {
                    query = target;
                } else {
                    query = lower;
                    farm = true;
                }
            } else {
                int64 middle = lower + (upper - lower + 1) / 2;
                if (balance >= middle) {
                    query = middle;
                } else {
                    query = lower;
                    farm = true;
                }
            }
        } else if (lower == 0) {
            query = min(balance, upper);
        } else if (balance <= lower) {
            query = lower;
            farm = true;
        } else {
            int64 maximumOffset =
                min(candidates - 1, balance - lower);

            int64 firstUsefulOffset = 1;
            if (candidates > lower) {
                firstUsefulOffset = (candidates - lower + 1) / 2;
            }
            firstUsefulOffset = max<int64>(1, firstUsefulOffset);

            if (firstUsefulOffset > maximumOffset) {
                query = min(balance, upper);
            } else {
                auto failedEstimate = [&](int64 offset) {
                    return estimate(
                        lower,
                        offset,
                        balance - lower - offset
                    );
                };

                auto successfulEstimate = [&](int64 offset) {
                    return estimate(
                        lower + offset,
                        candidates - offset,
                        balance + lower + offset
                    );
                };

                auto splitCost = [&](int64 offset) {
                    int failed = failedEstimate(offset);
                    int successful = successfulEstimate(offset);

                    if (failed >= INF || successful >= INF) return INF;
                    return 1 + max(failed, successful);
                };

                vector<int64> offsets;
                offsets.push_back(firstUsefulOffset);
                offsets.push_back(maximumOffset);

                if (firstUsefulOffset < maximumOffset) {
                    long double start = firstUsefulOffset;
                    long double finish = maximumOffset;

                    for (int i = 1; i < 80; ++i) {
                        long double ratio =
                            static_cast<long double>(i) / 80.0L;
                        long double value =
                            start * pow(finish / start, ratio);
                        int64 offset = llround(value);

                        if (firstUsefulOffset <= offset &&
                            offset <= maximumOffset) {
                            offsets.push_back(offset);
                        }
                    }
                }

                int64 left = firstUsefulOffset;
                int64 right = maximumOffset;

                while (left < right) {
                    int64 middle = left + (right - left) / 2;

                    if (failedEstimate(middle) >=
                        successfulEstimate(middle)) {
                        right = middle;
                    } else {
                        left = middle + 1;
                    }
                }

                for (int delta = -4; delta <= 4; ++delta) {
                    int64 offset = left + delta;
                    if (firstUsefulOffset <= offset &&
                        offset <= maximumOffset) {
                        offsets.push_back(offset);
                    }
                }

                sort(offsets.begin(), offsets.end());
                offsets.erase(
                    unique(offsets.begin(), offsets.end()),
                    offsets.end()
                );

                int bestCost = INF;
                int64 bestOffset = -1;

                for (int64 offset : offsets) {
                    int cost = splitCost(offset);
                    if (cost < bestCost) {
                        bestCost = cost;
                        bestOffset = offset;
                    }
                }

                int farmCost =
                    1 + estimate(lower, candidates, balance + lower);

                if (bestOffset >= 1 &&
                    (bestCost <= farmCost || consecutiveFarms >= 6)) {
                    query = lower + bestOffset;
                } else {
                    query = lower;
                    farm = true;
                }
            }
        }

        if (farm) {
            ++consecutiveFarms;
        } else {
            consecutiveFarms = 0;
        }

        query = max<int64>(1, min(query, upper));

        if (query > balance && query > lower) {
            if (balance > lower) {
                query = min(balance, upper);
            } else {
                query = lower;
            }
        }

        if (query < 1 || query > MAX_M) return 0;

        cout << "? " << query << '\n' << flush;

        string response;
        if (!(cin >> response)) return 0;

        ++queryCount;

        if (response == "Lucky!") {
            lower = max(lower, query);
            balance += query;
        } else if (response == "Fraudster!") {
            upper = query - 1;
            balance -= query;
            if (balance < 0) return 0;
        } else {
            return 0;
        }
    }

    cout << "! " << lower << '\n' << flush;
    return 0;
}

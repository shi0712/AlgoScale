#include <bits/stdc++.h>
using namespace std;

using int64 = long long;

static int64 N, X0, Y0;
static map<pair<int64, int64>, bool> memo;

static bool query(int64 x, int64 y) {
    if (x < 1 || x > N || y < 1 || y > N) return false;

    auto key = make_pair(x, y);
    auto it = memo.find(key);
    if (it != memo.end()) return it->second;

    printf("? %lld %lld\n", x, y);
    fflush(stdout);

    char response[16];
    if (scanf("%15s", response) != 1) exit(0);

    bool result;
    if (strcmp(response, "true") == 0) {
        result = true;
    } else if (strcmp(response, "false") == 0) {
        result = false;
    } else {
        exit(0);
    }

    memo[key] = result;
    return result;
}

int main() {
    if (scanf("%lld %lld %lld", &N, &X0, &Y0) != 3) return 0;

    memo[{X0, Y0}] = true;

    int64 maxM = N / 5;
    if ((maxM & 1LL) == 0) --maxM;

    int64 leftLow = 0;
    int64 leftHigh = min(X0 - 1, maxM - 1);
    int64 rightLow = 0;
    int64 rightHigh = min(N - X0, maxM - 1);

    auto propagate = [&]() {
        while (true) {
            int64 oldLeftLow = leftLow;
            int64 oldLeftHigh = leftHigh;
            int64 oldRightLow = rightLow;
            int64 oldRightHigh = rightHigh;

            leftHigh = min(leftHigh, maxM - 1 - rightLow);
            rightHigh = min(rightHigh, maxM - 1 - leftLow);

            leftLow = max(leftLow, 2LL - rightHigh);
            rightLow = max(rightLow, 2LL - leftHigh);

            if (rightLow == rightHigh && leftLow < leftHigh) {
                int parity = int(rightLow & 1LL);
                if ((leftLow & 1LL) != parity) ++leftLow;
                if ((leftHigh & 1LL) != parity) --leftHigh;
            }

            if (leftLow == leftHigh && rightLow < rightHigh) {
                int parity = int(leftLow & 1LL);
                if ((rightLow & 1LL) != parity) ++rightLow;
                if ((rightHigh & 1LL) != parity) --rightHigh;
            }

            if (oldLeftLow == leftLow &&
                oldLeftHigh == leftHigh &&
                oldRightLow == rightLow &&
                oldRightHigh == rightHigh) {
                break;
            }
        }
    };

    propagate();

    int turn = 0;

    while (leftLow < leftHigh || rightLow < rightHigh) {
        bool searchLeft;

        if (leftLow == leftHigh) {
            searchLeft = false;
        } else if (rightLow == rightHigh) {
            searchLeft = true;
        } else {
            searchLeft = ((turn++ & 1) == 0);
        }

        int64 low, high, safeDistance, step;

        if (searchLeft) {
            low = leftLow;
            high = leftHigh;
            safeDistance = max(2 * leftLow + rightLow + 1,
                               leftLow + 3);
            step = (rightLow == rightHigh ? 2 : 1);
        } else {
            low = rightLow;
            high = rightHigh;
            safeDistance = max(2 * rightLow + leftLow + 1,
                               rightLow + 3);
            step = (leftLow == leftHigh ? 2 : 1);
        }

        int64 distance;

        if (safeDistance >= high) {
            int64 count = (high - low) / step + 1;
            distance = low + step * (count / 2);
        } else {
            distance = low + step * ((safeDistance - low) / step);
        }

        if (distance < low + step) distance = low + step;
        if (distance > high) distance = high;

        bool flattened = searchLeft
            ? query(X0 - distance, Y0)
            : query(X0 + distance, Y0);

        if (searchLeft) {
            if (flattened) leftLow = distance;
            else leftHigh = distance - 1;
        } else {
            if (flattened) rightLow = distance;
            else rightHigh = distance - 1;
        }

        propagate();
    }

    const int64 leftOffset = leftLow;
    const int64 rightOffset = rightLow;
    const int64 M = leftOffset + rightOffset + 1;
    const int64 squareLeft = X0 - leftOffset;

    vector<int> possibleColumns;
    for (int column = 1; column <= 5; ++column) {
        int64 boardLeft =
            squareLeft - static_cast<int64>(column - 1) * M;

        if (boardLeft >= 1 && boardLeft + 5 * M - 1 <= N) {
            possibleColumns.push_back(column);
        }
    }

    const int64 minimumBottom = max(1LL, Y0 - M + 1);
    const int64 maximumBoardBottom = N - 5 * M + 1;

    vector<pair<int64, int64>> intervals;

    for (int row = 1; row <= 5; ++row) {
        bool possible = false;
        for (int column : possibleColumns) {
            if (((column + row) & 1) == 0) {
                possible = true;
                break;
            }
        }
        if (!possible) continue;

        int64 first = 1 + static_cast<int64>(row - 1) * M;
        int64 last = maximumBoardBottom
                   + static_cast<int64>(row - 1) * M;

        first = max(first, minimumBottom);
        last = min(last, Y0);

        if (first > last) continue;

        if (!intervals.empty() && first <= intervals.back().second + 1) {
            intervals.back().second = max(intervals.back().second, last);
        } else {
            intervals.push_back({first, last});
        }
    }

    int64 candidateCount = 0;
    for (auto [first, last] : intervals) {
        candidateCount += last - first + 1;
    }

    auto candidateAt = [&](int64 index) -> int64 {
        for (auto [first, last] : intervals) {
            int64 length = last - first + 1;
            if (index < length) return first + index;
            index -= length;
        }
        return intervals.back().second;
    };

    int64 lowIndex = 0;
    int64 highIndex = candidateCount - 1;

    while (lowIndex < highIndex) {
        int64 middle = lowIndex + (highIndex - lowIndex) / 2;
        int64 y = candidateAt(middle);

        bool flattened = (y == Y0) ? true : query(X0, y);

        if (flattened) highIndex = middle;
        else lowIndex = middle + 1;
    }

    const int64 squareBottom = candidateAt(lowIndex);

    vector<pair<int, int>> candidates;

    for (int column = 1; column <= 5; ++column) {
        for (int row = 1; row <= 5; ++row) {
            if ((column + row) & 1) continue;

            int64 boardLeft =
                squareLeft - static_cast<int64>(column - 1) * M;
            int64 boardBottom =
                squareBottom - static_cast<int64>(row - 1) * M;

            if (boardLeft >= 1 &&
                boardBottom >= 1 &&
                boardLeft + 5 * M - 1 <= N &&
                boardBottom + 5 * M - 1 <= N) {
                candidates.push_back({column, row});
            }
        }
    }

    while (candidates.size() > 1) {
        int bestDX = 0;
        int bestDY = 0;
        size_t bestWorstPart = numeric_limits<size_t>::max();
        bool found = false;

        for (int dx = -4; dx <= 4; ++dx) {
            for (int dy = -4; dy <= 4; ++dy) {
                if ((dx + dy) & 1) continue;
                if (dx == 0 && dy == 0) continue;

                int64 x = squareLeft + static_cast<int64>(dx) * M;
                int64 y = squareBottom + static_cast<int64>(dy) * M;

                if (x < 1 || x > N || y < 1 || y > N) continue;

                size_t trueCount = 0;

                for (auto [column, row] : candidates) {
                    int shiftedColumn = column + dx;
                    int shiftedRow = row + dy;

                    if (1 <= shiftedColumn && shiftedColumn <= 5 &&
                        1 <= shiftedRow && shiftedRow <= 5) {
                        ++trueCount;
                    }
                }

                if (trueCount == 0 || trueCount == candidates.size()) continue;

                size_t worstPart =
                    max(trueCount, candidates.size() - trueCount);

                if (!found || worstPart < bestWorstPart) {
                    found = true;
                    bestWorstPart = worstPart;
                    bestDX = dx;
                    bestDY = dy;
                }
            }
        }

        if (!found) return 0;

        bool flattened = query(
            squareLeft + static_cast<int64>(bestDX) * M,
            squareBottom + static_cast<int64>(bestDY) * M
        );

        vector<pair<int, int>> remaining;

        for (auto [column, row] : candidates) {
            int shiftedColumn = column + bestDX;
            int shiftedRow = row + bestDY;

            bool predicted =
                1 <= shiftedColumn && shiftedColumn <= 5 &&
                1 <= shiftedRow && shiftedRow <= 5;

            if (predicted == flattened) {
                remaining.push_back({column, row});
            }
        }

        candidates.swap(remaining);
    }

    if (candidates.empty()) return 0;

    int boardColumn = candidates[0].first;
    int boardRow = candidates[0].second;

    int64 centerX =
        squareLeft
        + static_cast<int64>(3 - boardColumn) * M
        + (M - 1) / 2;

    int64 centerY =
        squareBottom
        + static_cast<int64>(3 - boardRow) * M
        + (M - 1) / 2;

    printf("! %lld %lld\n", centerX, centerY);
    fflush(stdout);

    return 0;
}

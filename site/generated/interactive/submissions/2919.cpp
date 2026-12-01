#include <bits/stdc++.h>
using namespace std;

static constexpr int INF = 1000000000;
static constexpr int NEG_INF = -1000000000;

class LowerBeats {
    int n;
    const vector<int>& priorityRank;
    vector<int> minimumValue, secondMinimum, bestIndex;

    int betterIndex(int a, int b) const {
        if (a < 0) return b;
        if (b < 0) return a;
        return priorityRank[a] >= priorityRank[b] ? a : b;
    }

    void pull(int node) {
        int left = node << 1;
        int right = left | 1;

        minimumValue[node] = min(minimumValue[left], minimumValue[right]);

        int leftCandidate =
            minimumValue[left] == minimumValue[node]
                ? secondMinimum[left]
                : minimumValue[left];
        int rightCandidate =
            minimumValue[right] == minimumValue[node]
                ? secondMinimum[right]
                : minimumValue[right];

        secondMinimum[node] = min(leftCandidate, rightCandidate);

        bestIndex[node] = -1;
        if (minimumValue[left] == minimumValue[node])
            bestIndex[node] = betterIndex(bestIndex[node], bestIndex[left]);
        if (minimumValue[right] == minimumValue[node])
            bestIndex[node] = betterIndex(bestIndex[node], bestIndex[right]);
    }

    void applyChmax(int node, int value) {
        if (value > minimumValue[node])
            minimumValue[node] = value;
    }

    void push(int node) {
        int left = node << 1;
        int right = left | 1;

        if (minimumValue[left] < minimumValue[node])
            applyChmax(left, minimumValue[node]);
        if (minimumValue[right] < minimumValue[node])
            applyChmax(right, minimumValue[node]);
    }

    void build(int node, int left, int right, const vector<int>& values) {
        if (left == right) {
            minimumValue[node] = values[left];
            secondMinimum[node] = INF;
            bestIndex[node] = left;
            return;
        }

        int middle = (left + right) >> 1;
        build(node << 1, left, middle, values);
        build(node << 1 | 1, middle + 1, right, values);
        pull(node);
    }

    void rangeChmax(int node, int left, int right,
                    int queryLeft, int queryRight, int value) {
        if (queryRight < left || right < queryLeft ||
            value <= minimumValue[node])
            return;

        if (queryLeft <= left && right <= queryRight &&
            value < secondMinimum[node]) {
            applyChmax(node, value);
            return;
        }

        push(node);
        int middle = (left + right) >> 1;
        rangeChmax(node << 1, left, middle,
                   queryLeft, queryRight, value);
        rangeChmax(node << 1 | 1, middle + 1, right,
                   queryLeft, queryRight, value);
        pull(node);
    }

    void removePoint(int node, int left, int right, int position) {
        if (left == right) {
            minimumValue[node] = INF;
            secondMinimum[node] = INF;
            bestIndex[node] = left;
            return;
        }

        push(node);
        int middle = (left + right) >> 1;
        if (position <= middle)
            removePoint(node << 1, left, middle, position);
        else
            removePoint(node << 1 | 1, middle + 1, right, position);
        pull(node);
    }

public:
    LowerBeats(const vector<int>& values, const vector<int>& rank)
        : n((int)values.size()),
          priorityRank(rank),
          minimumValue(4 * max(1, n), INF),
          secondMinimum(4 * max(1, n), INF),
          bestIndex(4 * max(1, n), -1) {
        build(1, 0, n - 1, values);
    }

    void rangeChmax(int left, int right, int value) {
        if (left <= right)
            rangeChmax(1, 0, n - 1, left, right, value);
    }

    void removePoint(int position) {
        removePoint(1, 0, n - 1, position);
    }

    int minValue() const {
        return minimumValue[1];
    }

    int minIndex() const {
        return bestIndex[1];
    }
};

class UpperBeats {
    int n;
    vector<int> maximumValue, secondMaximum;

    void pull(int node) {
        int left = node << 1;
        int right = left | 1;

        maximumValue[node] = max(maximumValue[left], maximumValue[right]);

        int leftCandidate =
            maximumValue[left] == maximumValue[node]
                ? secondMaximum[left]
                : maximumValue[left];
        int rightCandidate =
            maximumValue[right] == maximumValue[node]
                ? secondMaximum[right]
                : maximumValue[right];

        secondMaximum[node] = max(leftCandidate, rightCandidate);
    }

    void applyChmin(int node, int value) {
        if (value < maximumValue[node])
            maximumValue[node] = value;
    }

    void push(int node) {
        int left = node << 1;
        int right = left | 1;

        if (maximumValue[left] > maximumValue[node])
            applyChmin(left, maximumValue[node]);
        if (maximumValue[right] > maximumValue[node])
            applyChmin(right, maximumValue[node]);
    }

    void build(int node, int left, int right, const vector<int>& values) {
        if (left == right) {
            maximumValue[node] = values[left];
            secondMaximum[node] = NEG_INF;
            return;
        }

        int middle = (left + right) >> 1;
        build(node << 1, left, middle, values);
        build(node << 1 | 1, middle + 1, right, values);
        pull(node);
    }

    void rangeChmin(int node, int left, int right,
                    int queryLeft, int queryRight, int value) {
        if (queryRight < left || right < queryLeft ||
            value >= maximumValue[node])
            return;

        if (queryLeft <= left && right <= queryRight &&
            value > secondMaximum[node]) {
            applyChmin(node, value);
            return;
        }

        push(node);
        int middle = (left + right) >> 1;
        rangeChmin(node << 1, left, middle,
                   queryLeft, queryRight, value);
        rangeChmin(node << 1 | 1, middle + 1, right,
                   queryLeft, queryRight, value);
        pull(node);
    }

    int rangeMax(int node, int left, int right,
                 int queryLeft, int queryRight) {
        if (queryRight < left || right < queryLeft)
            return NEG_INF;

        if (queryLeft <= left && right <= queryRight)
            return maximumValue[node];

        push(node);
        int middle = (left + right) >> 1;
        return max(
            rangeMax(node << 1, left, middle, queryLeft, queryRight),
            rangeMax(node << 1 | 1, middle + 1, right,
                     queryLeft, queryRight)
        );
    }

public:
    explicit UpperBeats(const vector<int>& values)
        : n((int)values.size()),
          maximumValue(4 * max(1, n), NEG_INF),
          secondMaximum(4 * max(1, n), NEG_INF) {
        build(1, 0, n - 1, values);
    }

    void rangeChmin(int left, int right, int value) {
        if (left <= right)
            rangeChmin(1, 0, n - 1, left, right, value);
    }

    int rangeMax(int left, int right) {
        return rangeMax(1, 0, n - 1, left, right);
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m;
    if (!(cin >> n >> m))
        return 0;

    const int pathLength = 2 * n - 1;
    const int totalFunctions = n * pathLength;

    vector<vector<int>> grid(n + 1, vector<int>(n + 1));
    vector<int> positionX(n * n + 1), positionY(n * n + 1);

    for (int x = 1; x <= n; ++x) {
        for (int y = 1; y <= n; ++y) {
            cin >> grid[x][y];
            positionX[grid[x][y]] = x;
            positionY[grid[x][y]] = y;
        }
    }

    vector<int> rowPrefixMaximum(n + 1, 0);
    for (int y = 1; y <= n; ++y)
        rowPrefixMaximum[y] =
            max(rowPrefixMaximum[y - 1], grid[1][y]);

    vector<int> pathLower(pathLength + 1, INF);
    vector<int> pathUpper(pathLength + 1, NEG_INF);

    pathLower[1] = pathUpper[1] = grid[1][1];

    for (int time = 2; time <= pathLength; ++time) {
        int xLow = max(2, time + 1 - n);
        int xHigh = min(n, time);

        for (int x = xLow; x <= xHigh; ++x) {
            int y = time + 1 - x;
            pathLower[time] = min(pathLower[time], grid[x][y]);
            pathUpper[time] = max(pathUpper[time], grid[x][y]);
        }
    }

    pathLower[2] = pathUpper[2] = grid[2][1];
    pathLower[pathLength] =
        pathUpper[pathLength] = grid[n][n];

    vector<int> lowerInitial(totalFunctions);
    vector<int> upperInitial(totalFunctions);
    vector<int> rank(totalFunctions);
    vector<unsigned char> knownPathCell(totalFunctions, 0);

    priority_queue<int> best;

    auto addExactValue = [&](int value) {
        if ((int)best.size() < m) {
            best.push(value);
        } else if (value < best.top()) {
            best.pop();
            best.push(value);
        }
    };

    for (int length = 1; length <= n; ++length) {
        int offset = (length - 1) * pathLength;

        knownPathCell[offset] = 1;
        knownPathCell[offset + 1] = 1;
        knownPathCell[offset + pathLength - 1] = 1;

        deque<int> lowerDeque;
        deque<int> upperDeque;

        for (int time = 1; time <= pathLength; ++time) {
            while (!lowerDeque.empty() &&
                   pathLower[lowerDeque.back()] <= pathLower[time])
                lowerDeque.pop_back();
            lowerDeque.push_back(time);

            while (!upperDeque.empty() &&
                   pathUpper[upperDeque.back()] <= pathUpper[time])
                upperDeque.pop_back();
            upperDeque.push_back(time);

            int windowLeft = max(1, time - length + 1);

            while (lowerDeque.front() < windowLeft)
                lowerDeque.pop_front();
            while (upperDeque.front() < windowLeft)
                upperDeque.pop_front();

            int lowerBound = pathLower[lowerDeque.front()];
            int upperBound = pathUpper[upperDeque.front()];

            if (time <= length) {
                int remainingPrefix = length - time + 1;
                lowerBound =
                    max(lowerBound, rowPrefixMaximum[remainingPrefix]);
                upperBound =
                    max(upperBound, rowPrefixMaximum[remainingPrefix]);
            }

            int id = offset + time - 1;
            int coveredPathCells = min(length, time);

            rank[id] =
                ((coveredPathCells * (n + 1) + length) *
                 (pathLength + 1) + time);

            if (lowerBound == upperBound) {
                lowerInitial[id] = INF;
                addExactValue(lowerBound);
            } else {
                lowerInitial[id] = lowerBound;
            }
        }

        for (int time = 1; time <= pathLength; ++time)
            upperInitial[offset + time - 1] = pathUpper[time];
    }

    LowerBeats lowerTree(lowerInitial, rank);
    UpperBeats upperTree(upperInitial);

    while (true) {
        int smallestLowerBound = lowerTree.minValue();

        if ((int)best.size() == m &&
            smallestLowerBound >= best.top())
            break;

        if (smallestLowerBound >= INF)
            break;

        int id = lowerTree.minIndex();
        int length = id / pathLength + 1;
        int time = id % pathLength + 1;
        int offset = (length - 1) * pathLength;

        int pathLeft = max(1, time - length + 1);
        int pathRight = time;

        int upperBound = upperTree.rangeMax(
            offset + pathLeft - 1,
            offset + pathRight - 1
        );

        if (time <= length) {
            int remainingPrefix = length - time + 1;
            upperBound =
                max(upperBound, rowPrefixMaximum[remainingPrefix]);
        }

        if (upperBound <= smallestLowerBound) {
            lowerTree.removePoint(id);
            addExactValue(smallestLowerBound);
            continue;
        }

        cout << "? " << length << ' ' << time << '\n';
        cout.flush();

        int response;
        if (!(cin >> response))
            return 0;
        if (response < 0)
            return 0;

        lowerTree.removePoint(id);
        addExactValue(response);

        upperTree.rangeChmin(
            offset + pathLeft - 1,
            offset + pathRight - 1,
            response
        );

        int x = positionX[response];
        int y = positionY[response];

        if (x >= 2) {
            int pathTime = x + y - 1;
            int pathId = offset + pathTime - 1;

            if (!knownPathCell[pathId]) {
                knownPathCell[pathId] = 1;

                int firstAffectedTime = pathTime;
                int lastAffectedTime =
                    min(pathLength, pathTime + length - 1);

                lowerTree.rangeChmax(
                    offset + firstAffectedTime - 1,
                    offset + lastAffectedTime - 1,
                    response
                );
            }
        }
    }

    vector<int> answer;
    answer.reserve(m);

    while (!best.empty()) {
        answer.push_back(best.top());
        best.pop();
    }

    sort(answer.begin(), answer.end());

    cout << '!';
    for (int value : answer)
        cout << ' ' << value;
    cout << '\n';
    cout.flush();

    return 0;
}

#include <bits/stdc++.h>
using namespace std;

static int n;
static vector<char> inComponent;
static int componentSize;
static unordered_map<string, int> queryCache;
static vector<int> degreeCache;

static int frontierSize;
static vector<char> state;
static int positiveCount;
static int unknownCount;
static int batchLimit;
static bool stopRound;
static vector<int> foundVertices;

static int query(const vector<char>& selected) {
    int selectedCount = 0;
    string bits(n, '0');

    for (int i = 0; i < n; ++i) {
        if (selected[i]) {
            ++selectedCount;
            bits[i] = '1';
        }
    }

    if (selectedCount == 0 || selectedCount == n) return 0;

    auto it = queryCache.find(bits);
    if (it != queryCache.end()) return it->second;

    cout << "? " << bits << endl;

    int answer;
    if (!(cin >> answer) || answer < 0) exit(0);

    queryCache.emplace(bits, answer);
    return answer;
}

static int degreeOf(int vertex) {
    if (degreeCache[vertex] != -1) return degreeCache[vertex];

    vector<char> selected(n, 0);
    selected[vertex] = 1;
    degreeCache[vertex] = query(selected);
    return degreeCache[vertex];
}

static bool containsCloseVertex(const vector<int>& vertices) {
    int qVertices;

    if (vertices.size() == 1) {
        qVertices = degreeOf(vertices[0]);
    } else {
        vector<char> selected(n, 0);
        for (int vertex : vertices) selected[vertex] = 1;
        qVertices = query(selected);
    }

    vector<char> combined = inComponent;
    for (int vertex : vertices) combined[vertex] = 1;

    int qCombined = query(combined);
    return frontierSize + qVertices - qCombined > 0;
}

static void markPositive(int vertex) {
    if (state[vertex] != 0) return;

    state[vertex] = 1;
    ++positiveCount;
    --unknownCount;
    foundVertices.push_back(vertex);
}

static void markNegative(int vertex) {
    if (state[vertex] != 0) return;

    state[vertex] = 2;
    --unknownCount;
}

static void applyDeductions() {
    if (unknownCount > 0 &&
        frontierSize - positiveCount >= unknownCount) {
        for (int vertex = 0; vertex < n; ++vertex) {
            if (state[vertex] == 0) markPositive(vertex);
        }
    }

    if (unknownCount == 0) stopRound = true;
}

static double estimatedDensity() {
    int testedCount = 0;
    for (int vertex = 0; vertex < n; ++vertex) {
        if (state[vertex] == 1 || state[vertex] == 2) {
            ++testedCount;
        }
    }

    double observed = testedCount == 0
        ? 0.0
        : static_cast<double>(positiveCount) / testedCount;

    double lowerBound = unknownCount == 0
        ? 0.0
        : static_cast<double>(max(0, frontierSize - positiveCount))
              / unknownCount;

    return max({observed, lowerBound, 1e-9});
}

static void processRange(int left, int right, bool knownPositive) {
    if (stopRound || left >= right) return;

    vector<int> candidates;
    for (int vertex = left; vertex < right; ++vertex) {
        if (state[vertex] == 0) candidates.push_back(vertex);
    }

    if (candidates.empty()) return;

    if (!knownPositive && !containsCloseVertex(candidates)) {
        for (int vertex : candidates) markNegative(vertex);
        applyDeductions();
        return;
    }

    if (candidates.size() == 1) {
        markPositive(candidates[0]);
        applyDeductions();
        return;
    }

    double density = estimatedDensity();

    if (candidates.size() <= 3 || density >= 0.12) {
        int positivesInRange = 0;

        for (size_t i = 0; i < candidates.size(); ++i) {
            if (stopRound) return;

            if (i + 1 == candidates.size() && positivesInRange == 0) {
                markPositive(candidates[i]);
                applyDeductions();
                return;
            }

            vector<int> singleton{candidates[i]};
            if (containsCloseVertex(singleton)) {
                markPositive(candidates[i]);
                ++positivesInRange;

                if (density >= 0.12 &&
                    positiveCount >= batchLimit) {
                    stopRound = true;
                    return;
                }
            } else {
                markNegative(candidates[i]);
            }

            applyDeductions();
        }
        return;
    }

    size_t half = candidates.size() / 2;
    int middle = candidates[half];

    vector<int> firstHalf(candidates.begin(),
                          candidates.begin() + half);

    if (containsCloseVertex(firstHalf)) {
        processRange(left, middle, true);
        if (stopRound) return;
        processRange(middle, right, false);
    } else {
        for (int vertex : firstHalf) markNegative(vertex);
        applyDeductions();

        if (stopRound) return;
        processRange(middle, right, true);
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;

    if (n <= 1) {
        cout << "! 1" << endl;
        return 0;
    }

    inComponent.assign(n, 0);
    degreeCache.assign(n, -1);
    queryCache.reserve(16384);

    inComponent[0] = 1;
    componentSize = 1;

    while (true) {
        if (componentSize == n) {
            cout << "! 1" << endl;
            return 0;
        }

        frontierSize = query(inComponent);
        int remainingSize = n - componentSize;

        if (frontierSize == 0) {
            cout << "! 0" << endl;
            return 0;
        }

        if (frontierSize == remainingSize) {
            cout << "! 1" << endl;
            return 0;
        }

        state.assign(n, 0);
        for (int vertex = 0; vertex < n; ++vertex) {
            if (inComponent[vertex]) state[vertex] = 3;
        }

        positiveCount = 0;
        unknownCount = remainingSize;
        batchLimit = max(
            4,
            static_cast<int>(
                floor(sqrt(2.0 * static_cast<double>(componentSize)))
            )
        );
        stopRound = false;
        foundVertices.clear();

        processRange(0, n, true);

        if (foundVertices.empty()) {
            for (int vertex = 0;
                 vertex < n && foundVertices.empty();
                 ++vertex) {
                if (state[vertex] != 0) continue;

                vector<int> singleton{vertex};
                if (containsCloseVertex(singleton)) {
                    markPositive(vertex);
                }
            }
        }

        if (foundVertices.empty()) {
            cout << "! 0" << endl;
            return 0;
        }

        for (int vertex : foundVertices) {
            if (!inComponent[vertex]) {
                inComponent[vertex] = 1;
                ++componentSize;
            }
        }
    }
}

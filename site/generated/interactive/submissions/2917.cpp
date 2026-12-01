#include <bits/stdc++.h>
using namespace std;

static int n;

static vector<int> segL, segR, segCnt;
static vector<long long> segEdges;
static vector<char> segCached;

static vector<int> visitedVertices;
static long long visitedEdges = 0;

static vector<vector<int>> layers;
static vector<int> depthOf;
static vector<long long> degreeToPrevious;

static vector<int> foundVertices;
static vector<long long> foundDegrees;
static int previousLayerSize;

static long long ask(const vector<int>& vertices) {
    printf("? %d\n", (int)vertices.size());
    for (int i = 0; i < (int)vertices.size(); ++i) {
        printf("%d%c", vertices[i],
               i + 1 == (int)vertices.size() ? '\n' : ' ');
    }
    fflush(stdout);

    long long answer;
    if (scanf("%lld", &answer) != 1 || answer < 0) exit(0);
    return answer;
}

static void buildSegmentTree(int node, int left, int right) {
    segL[node] = left;
    segR[node] = right;
    segCnt[node] = right - left + 1;
    segEdges[node] = 0;
    segCached[node] = false;

    if (left < right) {
        int middle = (left + right) / 2;
        buildSegmentTree(node * 2, left, middle);
        buildSegmentTree(node * 2 + 1, middle + 1, right);
    }
}

static void removeVertex(int node, int vertex) {
    --segCnt[node];
    segCached[node] = false;

    if (segL[node] == segR[node]) return;

    int middle = (segL[node] + segR[node]) / 2;
    if (vertex <= middle) removeVertex(node * 2, vertex);
    else removeVertex(node * 2 + 1, vertex);
}

static void collectVertices(int node, vector<int>& result) {
    if (segCnt[node] == 0) return;

    if (segL[node] == segR[node]) {
        result.push_back(segL[node]);
        return;
    }

    collectVertices(node * 2, result);
    collectVertices(node * 2 + 1, result);
}

static long long getInducedEdges(int node) {
    if (segCnt[node] <= 1) return 0;
    if (segCached[node]) return segEdges[node];

    vector<int> query;
    collectVertices(node, query);
    segEdges[node] = ask(query);
    segCached[node] = true;
    return segEdges[node];
}

static void addFoundVertex(int vertex, long long degree) {
    foundVertices.push_back(vertex);
    foundDegrees.push_back(degree);
}

static void addAllVertices(int node, long long commonDegree = -1) {
    vector<int> vertices;
    collectVertices(node, vertices);
    for (int vertex : vertices) {
        addFoundVertex(vertex, commonDegree);
    }
}

static void scanNode(int node, long long totalCross) {
    vector<int> vertices;
    collectVertices(node, vertices);

    long long remainingCross = totalCross;
    int remainingVertices = (int)vertices.size();

    for (int vertex : vertices) {
        if (remainingCross == 0) return;

        if (remainingVertices == 1) {
            addFoundVertex(vertex, remainingCross);
            return;
        }

        if (remainingCross >
            1LL * previousLayerSize * (remainingVertices - 1)) {
            long long commonDegree = -1;

            if (remainingCross == remainingVertices) {
                commonDegree = 1;
            } else if (remainingCross ==
                       1LL * previousLayerSize * remainingVertices) {
                commonDegree = previousLayerSize;
            }

            bool started = false;
            for (int candidate : vertices) {
                if (candidate == vertex) started = true;
                if (started) addFoundVertex(candidate, commonDegree);
            }
            return;
        }

        vector<int> query = visitedVertices;
        query.push_back(vertex);

        long long degree = ask(query) - visitedEdges;
        if (degree > 0) addFoundVertex(vertex, degree);

        remainingCross -= degree;
        --remainingVertices;
    }
}

static void discoverPositiveVertices(int node, long long crossEdges) {
    int size = segCnt[node];
    if (size == 0 || crossEdges == 0) return;

    if (size == 1) {
        int current = node;
        while (segL[current] != segR[current]) {
            if (segCnt[current * 2] > 0) current *= 2;
            else current = current * 2 + 1;
        }
        addFoundVertex(segL[current], crossEdges);
        return;
    }

    if (crossEdges > 1LL * previousLayerSize * (size - 1)) {
        long long commonDegree = -1;

        if (crossEdges == size) {
            commonDegree = 1;
        } else if (crossEdges == 1LL * previousLayerSize * size) {
            commonDegree = previousLayerSize;
        }

        addAllVertices(node, commonDegree);
        return;
    }

    long long minimumPositive =
        (crossEdges + previousLayerSize - 1) / previousLayerSize;

    if (3 * minimumPositive >= size) {
        scanNode(node, crossEdges);
        return;
    }

    int leftChild = node * 2;
    int rightChild = node * 2 + 1;

    if (segCnt[leftChild] == 0) {
        discoverPositiveVertices(rightChild, crossEdges);
        return;
    }
    if (segCnt[rightChild] == 0) {
        discoverPositiveVertices(leftChild, crossEdges);
        return;
    }

    auto cacheCost = [&](int child) {
        return (segCnt[child] <= 1 || segCached[child]) ? 0 : 1;
    };

    int queriedChild, otherChild;
    int leftCost = cacheCost(leftChild);
    int rightCost = cacheCost(rightChild);

    if (leftCost < rightCost ||
        (leftCost == rightCost &&
         segCnt[leftChild] <= segCnt[rightChild])) {
        queriedChild = leftChild;
        otherChild = rightChild;
    } else {
        queriedChild = rightChild;
        otherChild = leftChild;
    }

    long long induced = getInducedEdges(queriedChild);

    vector<int> query = visitedVertices;
    collectVertices(queriedChild, query);

    long long queriedCross = ask(query) - visitedEdges - induced;
    long long otherCross = crossEdges - queriedCross;

    discoverPositiveVertices(queriedChild, queriedCross);
    discoverPositiveVertices(otherChild, otherCross);
}

static int getParent(int vertex) {
    const vector<int>& candidates = layers[depthOf[vertex] - 1];
    int candidateCount = (int)candidates.size();

    if (candidateCount == 1) return candidates[0];

    long long knownDegree = degreeToPrevious[vertex];
    int guaranteedCount = candidateCount;

    if (knownDegree > 0) {
        guaranteedCount =
            candidateCount - static_cast<int>(knownDegree) + 1;
    }

    int left = 0;
    int right = guaranteedCount - 1;

    while (left < right) {
        int middle = (left + right) / 2;

        vector<int> query;
        query.reserve(middle - left + 2);
        for (int i = left; i <= middle; ++i) {
            query.push_back(candidates[i]);
        }
        query.push_back(vertex);

        if (ask(query) > 0) right = middle;
        else left = middle + 1;
    }

    return candidates[left];
}

[[noreturn]] static void outputOddCycle(const vector<int>& layer,
                                        long long layerEdges) {
    int size = (int)layer.size();
    int u, v;

    if (size == 2 ||
        layerEdges == 1LL * size * (size - 1) / 2) {
        u = layer[0];
        v = layer[1];
    } else {
        vector<long long> prefixEdges(size, 0);
        vector<char> prefixKnown(size, false);

        prefixKnown[0] = true;
        prefixKnown[size - 1] = true;
        prefixEdges[size - 1] = layerEdges;

        auto getPrefixEdges = [&](int index) -> long long {
            if (index <= 0) return 0;
            if (prefixKnown[index]) return prefixEdges[index];

            vector<int> query(layer.begin(), layer.begin() + index + 1);
            prefixEdges[index] = ask(query);
            prefixKnown[index] = true;
            return prefixEdges[index];
        };

        int left = 1;
        int right = size - 1;

        while (left < right) {
            int middle = (left + right) / 2;
            if (getPrefixEdges(middle) > 0) right = middle;
            else left = middle + 1;
        }

        int vIndex = left;
        v = layer[vIndex];

        long long neighborCount = getPrefixEdges(vIndex);
        int guaranteedCount =
            vIndex - static_cast<int>(neighborCount) + 1;

        left = 0;
        right = guaranteedCount - 1;

        while (left < right) {
            int middle = (left + right) / 2;

            vector<int> query;
            query.reserve(middle - left + 2);
            for (int i = left; i <= middle; ++i) {
                query.push_back(layer[i]);
            }
            query.push_back(v);

            if (ask(query) > 0) right = middle;
            else left = middle + 1;
        }

        u = layer[left];
    }

    vector<int> pathU{u};
    vector<int> pathV{v};

    while (pathU.back() != pathV.back()) {
        int parentU = getParent(pathU.back());
        int parentV = getParent(pathV.back());

        pathU.push_back(parentU);
        pathV.push_back(parentV);
    }

    vector<int> cycle;
    for (int vertex : pathU) cycle.push_back(vertex);
    for (int i = (int)pathV.size() - 2; i >= 0; --i) {
        cycle.push_back(pathV[i]);
    }

    printf("N %d\n", (int)cycle.size());
    for (int i = 0; i < (int)cycle.size(); ++i) {
        printf("%d%c", cycle[i],
               i + 1 == (int)cycle.size() ? '\n' : ' ');
    }
    fflush(stdout);
    exit(0);
}

int main() {
    if (scanf("%d", &n) != 1) return 0;

    if (n <= 2) {
        printf("Y 1\n1\n");
        fflush(stdout);
        return 0;
    }

    vector<int> allVertices(n);
    iota(allVertices.begin(), allVertices.end(), 1);

    long long totalEdges = ask(allVertices);

    if (totalEdges == 1LL * n * (n - 1) / 2) {
        printf("N 3\n1 2 3\n");
        fflush(stdout);
        return 0;
    }

    bool knownTree = (totalEdges == n - 1);

    int treeSize = 4 * (n + 2);
    segL.assign(treeSize, 0);
    segR.assign(treeSize, 0);
    segCnt.assign(treeSize, 0);
    segEdges.assign(treeSize, 0);
    segCached.assign(treeSize, false);
    buildSegmentTree(1, 1, n);

    depthOf.assign(n + 1, -1);
    degreeToPrevious.assign(n + 1, -1);

    visitedVertices.push_back(1);
    depthOf[1] = 0;
    removeVertex(1, 1);

    layers.push_back({1});

    long long sumCrossEdges = 0;

    while (segCnt[1] > 0) {
        long long unvisitedEdges = getInducedEdges(1);
        long long crossing =
            totalEdges - visitedEdges - unvisitedEdges;

        if (crossing <= 0) return 0;

        foundVertices.clear();
        foundDegrees.clear();
        previousLayerSize = (int)layers.back().size();

        discoverPositiveVertices(1, crossing);
        if (foundVertices.empty()) return 0;

        int newDepth = (int)layers.size();

        for (int i = 0; i < (int)foundVertices.size(); ++i) {
            int vertex = foundVertices[i];

            depthOf[vertex] = newDepth;
            degreeToPrevious[vertex] = foundDegrees[i];

            removeVertex(1, vertex);
            visitedVertices.push_back(vertex);
        }

        layers.push_back(foundVertices);
        sumCrossEdges += crossing;

        long long layerEdges = 0;

        if (!knownTree) {
            if (segCnt[1] == 0) {
                layerEdges = totalEdges - sumCrossEdges;
            } else if (foundVertices.size() > 1) {
                layerEdges = ask(foundVertices);
            }
        }

        visitedEdges += crossing + layerEdges;

        if (layerEdges > 0) {
            outputOddCycle(foundVertices, layerEdges);
        }
    }

    vector<int> oneSide;
    for (int vertex = 1; vertex <= n; ++vertex) {
        if (depthOf[vertex] % 2 == 0) {
            oneSide.push_back(vertex);
        }
    }

    printf("Y %d\n", (int)oneSide.size());
    for (int i = 0; i < (int)oneSide.size(); ++i) {
        printf("%d%c", oneSide[i],
               i + 1 == (int)oneSide.size() ? '\n' : ' ');
    }
    fflush(stdout);

    return 0;
}

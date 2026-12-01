#include <bits/stdc++.h>
using namespace std;

struct Operation {
    int vertex;
    int exception;
    int glue;
    int glueException;
    bool consumed;
};

struct Glue {
    int vertex;
    int exception;
    int operationIndex;
};

int n;
int remainingVertices;
long long missingUpperBound;
int missingLowerBound;

vector<char> present;
vector<Operation> operations;
vector<Glue> glues;
vector<vector<int>> glueBuckets;
vector<int> reserveGlues;
set<int> liveExceptions;
int unusedGlues = 0;

pair<int, int> query(int degree) {
    printf("? %d\n", degree);
    fflush(stdout);

    int v, u;
    if (scanf("%d", &v) != 1 || v < 0) exit(0);
    if (scanf("%d", &u) != 1 || u < 0) exit(0);
    return {v, u};
}

void removeVertex(int vertex) {
    present[vertex] = false;
    --remainingVertices;

    if (!glueBuckets[vertex].empty()) {
        for (int glueIndex : glueBuckets[vertex]) {
            reserveGlues.push_back(glueIndex);
        }
        glueBuckets[vertex].clear();
        liveExceptions.erase(vertex);
    }
}

void addGlue(int vertex, int exception, int operationIndex) {
    int index = (int)glues.size();
    glues.push_back({vertex, exception, operationIndex});
    ++unusedGlues;

    if (exception == 0 || !present[exception]) {
        reserveGlues.push_back(index);
    } else {
        glueBuckets[exception].push_back(index);
        liveExceptions.insert(exception);
    }
}

int takeCompatibleGlue(int vertex) {
    for (int exception : liveExceptions) {
        if (exception == vertex) continue;

        int index = glueBuckets[exception].back();
        glueBuckets[exception].pop_back();

        if (glueBuckets[exception].empty()) {
            liveExceptions.erase(exception);
        }

        --unusedGlues;
        return index;
    }

    if (!reserveGlues.empty()) {
        int index = reserveGlues.back();
        reserveGlues.pop_back();
        --unusedGlues;
        return index;
    }

    return -1;
}

int takeReserveGlue() {
    if (reserveGlues.empty()) return -1;

    int index = reserveGlues.back();
    reserveGlues.pop_back();
    --unusedGlues;
    return index;
}

void addOrphanOperation(int vertex, int glueIndex) {
    removeVertex(vertex);

    const Glue &glue = glues[glueIndex];
    operations[glue.operationIndex].consumed = true;
    operations.push_back({
        vertex,
        0,
        glue.vertex,
        glue.exception,
        false
    });
}

int main() {
    if (scanf("%d", &n) != 1) return 0;

    present.assign(n + 1, true);
    present[0] = false;
    glueBuckets.resize(n + 1);

    remainingVertices = n;
    missingUpperBound = n - 2;
    missingLowerBound = 1;

    long long successfulRemovals = 0;
    long long lastFailedProbe = -(1LL << 60);
    int failedProbes = 0;

    while (true) {
        if (remainingVertices <= 1 || missingUpperBound <= 0) break;

        if (remainingVertices == 2) {
            auto [vertex, nonNeighbor] = query(0);
            if (vertex == 0) exit(0);

            ++successfulRemovals;

            if (nonNeighbor == 0) {
                removeVertex(vertex);
                operations.push_back({vertex, 0, 0, 0, false});
            } else {
                int glueIndex = takeReserveGlue();
                if (glueIndex < 0) exit(0);
                addOrphanOperation(vertex, glueIndex);
            }

            missingUpperBound = 0;
            break;
        }

        long long potential =
            (long long)(remainingVertices - 2) - missingUpperBound;

        bool hasReserve = !reserveGlues.empty();
        bool canRemoveOrphan =
            hasReserve || liveExceptions.size() >= 2;

        bool removeOrphan = false;
        bool probeUniversal = false;

        if (canRemoveOrphan &&
            (potential + missingLowerBound - 1 >= 0 ||
             (unusedGlues >= 2 && hasReserve))) {
            removeOrphan = true;
        } else if (canRemoveOrphan && potential <= -2) {
            removeOrphan = true;
        } else if (!canRemoveOrphan &&
                   potential >= 0 &&
                   liveExceptions.size() == 1 &&
                   unusedGlues >= 2 &&
                   remainingVertices >= 8 &&
                   failedProbes < 3 &&
                   (failedProbes == 0 ||
                    successfulRemovals - lastFailedProbe >=
                        (1LL << failedProbes))) {
            probeUniversal = true;
        }

        if (removeOrphan) {
            auto [vertex, nonNeighbor] = query(0);
            if (vertex == 0) exit(0);

            ++successfulRemovals;

            if (nonNeighbor == 0) {
                removeVertex(vertex);
                operations.push_back({vertex, 0, 0, 0, false});
                missingUpperBound = 0;
                break;
            }

            int glueIndex = takeCompatibleGlue(vertex);
            if (glueIndex < 0) exit(0);
            addOrphanOperation(vertex, glueIndex);

            missingUpperBound -= missingLowerBound;
            if (missingUpperBound < 0) missingUpperBound = 0;
            missingLowerBound = 1;
        } else if (probeUniversal) {
            auto [vertex, nonNeighbor] = query(remainingVertices - 1);

            if (vertex == 0) {
                ++failedProbes;
                lastFailedProbe = successfulRemovals;
            } else {
                ++successfulRemovals;
                removeVertex(vertex);
                operations.push_back({vertex, 0, 0, 0, false});
                addGlue(vertex, 0, (int)operations.size() - 1);
            }
        } else {
            auto [vertex, nonNeighbor] = query(remainingVertices - 2);
            if (vertex == 0) exit(0);

            ++successfulRemovals;
            removeVertex(vertex);
            operations.push_back(
                {vertex, nonNeighbor, 0, 0, false}
            );
            addGlue(
                vertex,
                nonNeighbor,
                (int)operations.size() - 1
            );

            if (nonNeighbor == 0) {
                if (missingUpperBound <= 2) {
                    missingUpperBound = 0;
                    break;
                }
                missingLowerBound = 2;
            } else {
                --missingUpperBound;
                missingLowerBound = 1;
            }
        }
    }

    deque<int> path;

    for (int vertex = 1; vertex <= n; ++vertex) {
        if (present[vertex]) path.push_back(vertex);
    }

    for (int index = (int)operations.size() - 1; index >= 0; --index) {
        const Operation &operation = operations[index];
        if (operation.consumed) continue;

        if (operation.glue == 0) {
            if (path.empty()) {
                path.push_back(operation.vertex);
            } else if (path.front() != operation.exception) {
                path.push_front(operation.vertex);
            } else {
                path.push_back(operation.vertex);
            }
        } else {
            if (!path.empty() &&
                path.front() != operation.glueException) {
                path.push_front(operation.glue);
                path.push_front(operation.vertex);
            } else {
                path.push_back(operation.glue);
                path.push_back(operation.vertex);
            }
        }
    }

    printf("!");
    for (int vertex : path) {
        printf(" %d", vertex);
    }
    printf("\n");
    fflush(stdout);

    return 0;
}

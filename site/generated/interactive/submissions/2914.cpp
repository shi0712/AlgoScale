#include <bits/stdc++.h>
using namespace std;

static int R, C, stateCount;
static vector<string> gridMap;
static vector<int> wallDistance, componentOf, classOf;

static constexpr int DR[4] = {-1, 0, 1, 0};
static constexpr int DC[4] = {0, 1, 0, -1};

static bool isOpen(int r, int c) {
    return 0 <= r && r < R && 0 <= c && c < C && gridMap[r][c] == '.';
}

static int stateIndex(int r, int c, int direction) {
    return ((r * C + c) << 2) | direction;
}

static void rotatePoint(int rotation, int r, int c, int &nr, int &nc) {
    if (rotation == 0) {
        nr = r;
        nc = c;
    } else if (rotation == 1) {
        nr = c;
        nc = -r;
    } else if (rotation == 2) {
        nr = -r;
        nc = -c;
    } else {
        nr = -c;
        nc = r;
    }
}

static int applyAction(int state, int action) {
    int cell = state >> 2;
    int direction = state & 3;

    if (action == 0)
        return (cell << 2) | ((direction + 3) & 3);
    if (action == 1)
        return (cell << 2) | ((direction + 1) & 3);

    int r = cell / C;
    int c = cell % C;
    return stateIndex(r + DR[direction], c + DC[direction], direction);
}

static void preprocess() {
    stateCount = R * C * 4;
    wallDistance.assign(stateCount, -1);

    for (int r = 0; r < R; ++r) {
        for (int c = 0; c < C; ++c) {
            if (gridMap[r][c] == '.') {
                wallDistance[stateIndex(r, c, 0)] =
                    isOpen(r - 1, c)
                        ? wallDistance[stateIndex(r - 1, c, 0)] + 1
                        : 0;
            }
        }
    }

    for (int r = R - 1; r >= 0; --r) {
        for (int c = 0; c < C; ++c) {
            if (gridMap[r][c] == '.') {
                wallDistance[stateIndex(r, c, 2)] =
                    isOpen(r + 1, c)
                        ? wallDistance[stateIndex(r + 1, c, 2)] + 1
                        : 0;
            }
        }
    }

    for (int r = 0; r < R; ++r) {
        for (int c = C - 1; c >= 0; --c) {
            if (gridMap[r][c] == '.') {
                wallDistance[stateIndex(r, c, 1)] =
                    isOpen(r, c + 1)
                        ? wallDistance[stateIndex(r, c + 1, 1)] + 1
                        : 0;
            }
        }
    }

    for (int r = 0; r < R; ++r) {
        for (int c = 0; c < C; ++c) {
            if (gridMap[r][c] == '.') {
                wallDistance[stateIndex(r, c, 3)] =
                    isOpen(r, c - 1)
                        ? wallDistance[stateIndex(r, c - 1, 3)] + 1
                        : 0;
            }
        }
    }

    componentOf.assign(R * C, -1);
    classOf.assign(stateCount, -1);

    vector<vector<int>> components;

    for (int r = 0; r < R; ++r) {
        for (int c = 0; c < C; ++c) {
            int start = r * C + c;
            if (!isOpen(r, c) || componentOf[start] != -1)
                continue;

            int componentId = static_cast<int>(components.size());
            components.push_back({});

            vector<int> stack = {start};
            componentOf[start] = componentId;

            while (!stack.empty()) {
                int cell = stack.back();
                stack.pop_back();
                components[componentId].push_back(cell);

                int cr = cell / C;
                int cc = cell % C;

                for (int d = 0; d < 4; ++d) {
                    int nr = cr + DR[d];
                    int nc = cc + DC[d];

                    if (!isOpen(nr, nc))
                        continue;

                    int next = nr * C + nc;
                    if (componentOf[next] == -1) {
                        componentOf[next] = componentId;
                        stack.push_back(next);
                    }
                }
            }
        }
    }

    map<vector<int>, int> shapeIds;
    vector<vector<array<int, 3>>> automorphisms;
    unordered_map<long long, int> classIds;

    for (const vector<int> &cells : components) {
        vector<int> canonicalShape;
        int canonicalRotation = 0;
        int canonicalMinR = 0;
        int canonicalMinC = 0;

        for (int rotation = 0; rotation < 4; ++rotation) {
            vector<pair<int, int>> points;
            points.reserve(cells.size());

            int minR = INT_MAX;
            int minC = INT_MAX;

            for (int cell : cells) {
                int nr, nc;
                rotatePoint(rotation, cell / C, cell % C, nr, nc);
                points.push_back({nr, nc});
                minR = min(minR, nr);
                minC = min(minC, nc);
            }

            vector<int> shape;
            shape.reserve(points.size());

            for (auto [pr, pc] : points)
                shape.push_back((pr - minR) * 128 + (pc - minC));

            sort(shape.begin(), shape.end());

            if (rotation == 0 || shape < canonicalShape) {
                canonicalShape = move(shape);
                canonicalRotation = rotation;
                canonicalMinR = minR;
                canonicalMinC = minC;
            }
        }

        int shapeId;
        auto shapeIt = shapeIds.find(canonicalShape);

        if (shapeIt == shapeIds.end()) {
            shapeId = static_cast<int>(shapeIds.size());
            shapeIds.emplace(canonicalShape, shapeId);

            vector<pair<int, int>> points;
            points.reserve(canonicalShape.size());

            for (int value : canonicalShape)
                points.push_back({value / 128, value % 128});

            vector<array<int, 3>> currentAutomorphisms;

            for (int rotation = 0; rotation < 4; ++rotation) {
                vector<pair<int, int>> transformed;
                transformed.reserve(points.size());

                int minR = INT_MAX;
                int minC = INT_MAX;

                for (auto [pr, pc] : points) {
                    int nr, nc;
                    rotatePoint(rotation, pr, pc, nr, nc);
                    transformed.push_back({nr, nc});
                    minR = min(minR, nr);
                    minC = min(minC, nc);
                }

                vector<int> shape;
                shape.reserve(transformed.size());

                for (auto [pr, pc] : transformed)
                    shape.push_back((pr - minR) * 128 + (pc - minC));

                sort(shape.begin(), shape.end());

                if (shape == canonicalShape)
                    currentAutomorphisms.push_back({rotation, minR, minC});
            }

            automorphisms.push_back(move(currentAutomorphisms));
        } else {
            shapeId = shapeIt->second;
        }

        for (int cell : cells) {
            int r = cell / C;
            int c = cell % C;

            int canonicalR, canonicalC;
            rotatePoint(
                canonicalRotation, r, c, canonicalR, canonicalC
            );
            canonicalR -= canonicalMinR;
            canonicalC -= canonicalMinC;

            for (int direction = 0; direction < 4; ++direction) {
                int canonicalDirection =
                    (direction + canonicalRotation) & 3;

                long long representative = LLONG_MAX;

                for (const auto &automorphism : automorphisms[shapeId]) {
                    int nr, nc;
                    rotatePoint(
                        automorphism[0],
                        canonicalR,
                        canonicalC,
                        nr,
                        nc
                    );

                    nr -= automorphism[1];
                    nc -= automorphism[2];

                    long long value =
                        (((long long)nr * 128 + nc) * 4) +
                        ((canonicalDirection + automorphism[0]) & 3);

                    representative = min(representative, value);
                }

                long long key =
                    ((long long)shapeId << 20) | representative;

                auto classIt = classIds.find(key);
                int classId;

                if (classIt == classIds.end()) {
                    classId = static_cast<int>(classIds.size());
                    classIds.emplace(key, classId);
                } else {
                    classId = classIt->second;
                }

                classOf[stateIndex(r, c, direction)] = classId;
            }
        }
    }
}

static bool identifiable(
    const vector<int> &equivalentStates,
    int &targetCell
) {
    int reference = equivalentStates[0];
    int referenceCell = reference >> 2;
    int referenceDirection = reference & 3;
    int referenceR = referenceCell / C;
    int referenceC = referenceCell % C;

    bool hasFixedPoint = false;
    int fixedR = 0;
    int fixedC = 0;

    for (int state : equivalentStates) {
        if (state == reference)
            continue;

        int cell = state >> 2;
        int direction = state & 3;
        int r = cell / C;
        int c = cell % C;
        int rotation =
            (direction - referenceDirection + 4) & 3;

        int candidateR, candidateC;

        if (rotation == 0) {
            if (cell != referenceCell)
                return false;
            continue;
        }

        if (rotation == 2) {
            int sumR = r + referenceR;
            int sumC = c + referenceC;

            if (sumR % 2 != 0 || sumC % 2 != 0)
                return false;

            candidateR = sumR / 2;
            candidateC = sumC / 2;
        } else if (rotation == 1) {
            int a = r - referenceC;
            int b = c + referenceR;

            if ((a + b) % 2 != 0 || (b - a) % 2 != 0)
                return false;

            candidateR = (a + b) / 2;
            candidateC = (b - a) / 2;
        } else {
            int a = r + referenceC;
            int b = c - referenceR;

            if ((a - b) % 2 != 0 || (a + b) % 2 != 0)
                return false;

            candidateR = (a - b) / 2;
            candidateC = (a + b) / 2;
        }

        if (!hasFixedPoint) {
            hasFixedPoint = true;
            fixedR = candidateR;
            fixedC = candidateC;
        } else if (fixedR != candidateR || fixedC != candidateC) {
            return false;
        }
    }

    if (!hasFixedPoint) {
        targetCell = referenceCell;
        return true;
    }

    if (!isOpen(fixedR, fixedC))
        return false;

    int fixedCell = fixedR * C + fixedC;

    if (componentOf[fixedCell] != componentOf[referenceCell])
        return false;

    targetCell = fixedCell;
    return true;
}

static deque<int> navigationPlan(int start, int targetCell) {
    vector<int> parent(stateCount, -2);
    vector<int> parentAction(stateCount, -1);
    queue<int> bfs;

    parent[start] = -1;
    bfs.push(start);

    int targetState = -1;

    while (!bfs.empty()) {
        int current = bfs.front();
        bfs.pop();

        if ((current >> 2) == targetCell) {
            targetState = current;
            break;
        }

        for (int action = 0; action < 3; ++action) {
            if (action == 2 && wallDistance[current] == 0)
                continue;

            int next = applyAction(current, action);

            if (parent[next] == -2) {
                parent[next] = current;
                parentAction[next] = action;
                bfs.push(next);
            }
        }
    }

    deque<int> result;

    if (targetState == -1)
        return result;

    for (int state = targetState; state != start; state = parent[state])
        result.push_front(parentAction[state]);

    return result;
}

static long long evaluate(const vector<int> &states, int depth) {
    if (states.empty())
        return 0;

    array<vector<int>, 100> groups;

    for (int state : states)
        groups[wallDistance[state]].push_back(state);

    long long worst = 0;

    for (int observation = 0; observation < 100; ++observation) {
        vector<int> &group = groups[observation];

        if (group.empty())
            continue;

        int firstCell = group[0] >> 2;
        bool sameCell = true;

        for (int state : group) {
            if ((state >> 2) != firstCell) {
                sameCell = false;
                break;
            }
        }

        if (sameCell)
            continue;

        if (depth == 0) {
            worst = max<long long>(worst, group.size());
            continue;
        }

        long long best = LLONG_MAX;

        for (int action = 0; action < 3; ++action) {
            if (action == 2 && observation == 0)
                continue;

            vector<int> nextStates;
            nextStates.reserve(group.size());

            for (int state : group)
                nextStates.push_back(applyAction(state, action));

            best = min(best, evaluate(nextStates, depth - 1));
        }

        worst = max(worst, best);
    }

    return worst;
}

static int chooseAction(const vector<int> &states, int observation) {
    int depth = 0;
    long long estimatedWork = states.size();

    while (depth < 3 && estimatedWork * 3 <= 1000000) {
        estimatedWork *= 3;
        ++depth;
    }

    int bestAction = -1;
    long long bestWorst = LLONG_MAX;
    long long bestSquareSum = LLONG_MAX;
    int bestImmediateSplit = -1;

    for (int action = 0; action < 3; ++action) {
        if (action == 2 && observation == 0)
            continue;

        vector<int> nextStates;
        nextStates.reserve(states.size());

        array<long long, 100> counts{};

        for (int state : states) {
            int next = applyAction(state, action);
            nextStates.push_back(next);
            ++counts[wallDistance[next]];
        }

        long long worst = evaluate(nextStates, depth);
        long long squareSum = 0;
        int nonemptyGroups = 0;

        for (long long count : counts) {
            if (count > 0) {
                ++nonemptyGroups;
                squareSum += count * count;
            }
        }

        int immediateSplit = nonemptyGroups > 1;

        if (worst < bestWorst ||
            (worst == bestWorst &&
             (immediateSplit > bestImmediateSplit ||
              (immediateSplit == bestImmediateSplit &&
               squareSum < bestSquareSum)))) {
            bestWorst = worst;
            bestImmediateSplit = immediateSplit;
            bestSquareSum = squareSum;
            bestAction = action;
        }
    }

    return bestAction == -1 ? 1 : bestAction;
}

static deque<int> separatingPlan(const vector<int> &states) {
    int reference = states[0];
    int referenceClass = classOf[reference];

    vector<int> candidates;
    unordered_set<int> usedClasses;

    for (int state : states) {
        int cls = classOf[state];
        if (cls != referenceClass && usedClasses.insert(cls).second) {
            candidates.push_back(state);
            if (candidates.size() == 64)
                break;
        }
    }

    if (candidates.empty())
        return {};

    vector<int> parent(stateCount, -2);
    vector<int> parentAction(stateCount, -1);
    vector<int> reachableOrder;
    queue<int> bfs;

    parent[reference] = -1;
    bfs.push(reference);

    while (!bfs.empty()) {
        int current = bfs.front();
        bfs.pop();
        reachableOrder.push_back(current);

        for (int action = 0; action < 3; ++action) {
            if (action == 2 && wallDistance[current] == 0)
                continue;

            int next = applyAction(current, action);

            if (parent[next] == -2) {
                parent[next] = current;
                parentAction[next] = action;
                bfs.push(next);
            }
        }
    }

    int referenceCell = reference >> 2;
    int referenceDirection = reference & 3;
    int referenceR = referenceCell / C;
    int referenceC = referenceCell % C;

    vector<int> rotations(candidates.size());
    vector<int> candidateR(candidates.size());
    vector<int> candidateC(candidates.size());

    for (size_t i = 0; i < candidates.size(); ++i) {
        int cell = candidates[i] >> 2;
        int direction = candidates[i] & 3;

        rotations[i] =
            (direction - referenceDirection + 4) & 3;
        candidateR[i] = cell / C;
        candidateC[i] = cell % C;
    }

    int found = -1;

    for (int state : reachableOrder) {
        int cell = state >> 2;
        int direction = state & 3;
        int r = cell / C;
        int c = cell % C;

        int deltaR = r - referenceR;
        int deltaC = c - referenceC;
        int expected = wallDistance[state];

        for (size_t i = 0; i < candidates.size(); ++i) {
            int transformedR, transformedC;

            rotatePoint(
                rotations[i],
                deltaR,
                deltaC,
                transformedR,
                transformedC
            );

            transformedR += candidateR[i];
            transformedC += candidateC[i];

            if (!isOpen(transformedR, transformedC)) {
                found = state;
                break;
            }

            int transformedDirection =
                (direction + rotations[i]) & 3;

            int transformedState = stateIndex(
                transformedR,
                transformedC,
                transformedDirection
            );

            if (wallDistance[transformedState] != expected) {
                found = state;
                break;
            }
        }

        if (found != -1)
            break;
    }

    deque<int> result;

    if (found == -1)
        return result;

    for (int state = found; state != reference; state = parent[state])
        result.push_front(parentAction[state]);

    return result;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> R >> C))
        return 0;

    gridMap.resize(R);

    for (int r = 0; r < R; ++r) {
        if (!(cin >> gridMap[r]))
            return 0;
    }

    preprocess();

    vector<int> possibleStates;

    for (int r = 0; r < R; ++r) {
        for (int c = 0; c < C; ++c) {
            if (!isOpen(r, c))
                continue;

            for (int direction = 0; direction < 4; ++direction)
                possibleStates.push_back(stateIndex(r, c, direction));
        }
    }

    deque<int> plan;
    size_t previousSize = numeric_limits<size_t>::max();
    int stagnantRounds = 0;

    while (true) {
        int observation;

        if (!(cin >> observation))
            return 0;

        if (observation < 0 || observation > 99)
            return 0;

        vector<int> filtered;
        filtered.reserve(possibleStates.size());

        for (int state : possibleStates) {
            if (wallDistance[state] == observation)
                filtered.push_back(state);
        }

        possibleStates.swap(filtered);

        if (possibleStates.empty())
            return 0;

        int commonCell = possibleStates[0] >> 2;
        bool sameCell = true;

        for (int state : possibleStates) {
            if ((state >> 2) != commonCell) {
                sameCell = false;
                break;
            }
        }

        if (sameCell) {
            cout << "yes "
                 << commonCell / C + 1 << ' '
                 << commonCell % C + 1 << endl;
            return 0;
        }

        unordered_map<int, vector<int>> classes;
        classes.reserve(possibleStates.size() * 2);

        for (int state : possibleStates)
            classes[classOf[state]].push_back(state);

        bool someClassIdentifiable = false;
        int onlyClassTarget = -1;

        for (auto &entry : classes) {
            int target;
            if (identifiable(entry.second, target)) {
                someClassIdentifiable = true;
                onlyClassTarget = target;
            }
        }

        if (!someClassIdentifiable) {
            cout << "no" << endl;
            return 0;
        }

        if (possibleStates.size() < previousSize) {
            plan.clear();
            stagnantRounds = 0;
        } else {
            ++stagnantRounds;
        }

        previousSize = possibleStates.size();

        int action = -1;

        if (!plan.empty()) {
            action = plan.front();
            plan.pop_front();
        } else if (classes.size() == 1) {
            plan = navigationPlan(possibleStates[0], onlyClassTarget);

            if (!plan.empty()) {
                action = plan.front();
                plan.pop_front();
            } else {
                action = 1;
            }
        } else if (stagnantRounds >= 8) {
            plan = separatingPlan(possibleStates);
            stagnantRounds = 0;

            if (!plan.empty()) {
                action = plan.front();
                plan.pop_front();
            } else {
                action = 1;
            }
        } else {
            action = chooseAction(possibleStates, observation);
        }

        if (action < 0 || action > 2)
            action = 1;

        if (action == 2 && observation == 0) {
            action = 1;
            plan.clear();
        }

        if (action == 0)
            cout << "left" << endl;
        else if (action == 1)
            cout << "right" << endl;
        else
            cout << "step" << endl;

        for (int &state : possibleStates)
            state = applyAction(state, action);
    }
}

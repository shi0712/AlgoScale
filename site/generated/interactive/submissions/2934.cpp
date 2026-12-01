#include <bits/stdc++.h>
using namespace std;

static const int MAXC = 1000;
static const long long SCALE = 4000000LL;
static const long long INF = (long long)4e18;

static bool blackCell[MAXC + 2][MAXC + 2];
static int seen[MAXC + 2][MAXC + 2];
static short parentHeight[MAXC + 2][MAXC + 2];
static long long dpA[MAXC + 2], dpB[MAXC + 2], prefixCost[MAXC + 2];

static int stampValue = 0;
static int maxBlackX = 1, maxBlackY = 1;
static int robotX, robotY;
static bool enclosed = false;
static clock_t startClock;

static const int DX[8] = {-1, -1, -1, 0, 0, 1, 1, 1};
static const int DY[8] = {-1, 0, 1, -1, 1, -1, 0, 1};

static inline bool isWhite(int x, int y) {
    if (x < 1 || y < 1) return false;
    if (x > MAXC || y > MAXC) return true;
    return !blackCell[x][y];
}

static int getMoves(int x, int y, int outX[8], int outY[8]) {
    int count = 0;
    for (int d = 0; d < 8; ++d) {
        int nx = x + DX[d];
        int ny = y + DY[d];
        if (isWhite(nx, ny)) {
            outX[count] = nx;
            outY[count] = ny;
            ++count;
        }
    }
    return count;
}

static pair<int, int> fallbackMark() {
    int bestX = -1, bestY = -1;
    int bestSum = -1;

    for (int dx = -2; dx <= 2; ++dx) {
        for (int dy = -2; dy <= 2; ++dy) {
            int x = robotX + dx;
            int y = robotY + dy;
            if (x < 1 || x > MAXC || y < 1 || y > MAXC) continue;
            if (blackCell[x][y]) continue;

            int sum = x + y;
            if (sum > bestSum) {
                bestSum = sum;
                bestX = x;
                bestY = y;
            }
        }
    }

    if (bestX != -1) return {bestX, bestY};

    static int scanX = 1, scanY = 1;
    while (scanX <= MAXC) {
        if (!blackCell[scanX][scanY]) return {scanX, scanY};
        ++scanY;
        if (scanY > MAXC) {
            scanY = 1;
            ++scanX;
        }
    }

    return {1, 1};
}

static bool computeEnclosingPath(
    long long &whiteCost,
    vector<pair<int, int>> &path
) {
    if (robotX + 1 > MAXC || robotY + 1 > MAXC) return false;

    int limitX = max(robotX + 1, maxBlackX + 2);
    int limitY = max(robotY + 1, maxBlackY + 2);
    limitX = min(limitX, MAXC);
    limitY = min(limitY, MAXC);

    if ((long long)limitX * limitY > 300000) {
        limitX = max(robotX + 1, min(limitX, robotX + 30));
        limitY = max(robotY + 1, min(limitY, robotY + 30));
        limitX = min(limitX, MAXC);
        limitY = min(limitY, MAXC);
    }

    long long *previous = dpA;
    long long *current = dpB;

    for (int x = limitX; x >= 1; --x) {
        prefixCost[0] = 0;
        for (int y = 1; y <= limitY; ++y) {
            prefixCost[y] =
                prefixCost[y - 1] + (blackCell[x][y] ? 0 : 1);
        }

        if (x == limitX) {
            for (int height = 1; height <= limitY; ++height) {
                current[height] = SCALE * prefixCost[height];
                parentHeight[x][height] = 0;
            }
        } else {
            long long bestTransition = INF;
            int bestPreviousHeight = -1;
            bool mayAnchor = (x >= robotX + 1);

            for (int height = 1; height <= limitY; ++height) {
                if (previous[height] < INF &&
                    !(x == robotX && height < robotY + 1)) {
                    long long transition =
                        previous[height]
                        - SCALE * prefixCost[height - 1]
                        + height - 1;

                    if (transition < bestTransition) {
                        bestTransition = transition;
                        bestPreviousHeight = height;
                    }
                }

                long long value = INF;
                int parent = -1;

                if (bestTransition < INF) {
                    value = SCALE * prefixCost[height] + bestTransition;
                    parent = bestPreviousHeight;
                }

                if (mayAnchor) {
                    long long anchorValue = SCALE * prefixCost[height];
                    if (anchorValue < value) {
                        value = anchorValue;
                        parent = 0;
                    }
                }

                current[height] = value;
                parentHeight[x][height] = (short)parent;
            }
        }

        swap(previous, current);
    }

    long long bestValue = INF;
    int bestHeight = -1;

    for (int height = 1; height <= limitY; ++height) {
        if (previous[height] < bestValue) {
            bestValue = previous[height];
            bestHeight = height;
        }
    }

    if (bestHeight < 0 || bestValue >= INF) return false;

    whiteCost = bestValue / SCALE;
    path.clear();

    int x = 1;
    int height = bestHeight;

    while (x <= limitX) {
        int previousHeight = parentHeight[x][height];
        if (previousHeight < 0) return false;

        if (previousHeight == 0) {
            for (int y = 1; y <= height; ++y) {
                path.push_back({x, y});
            }
            break;
        }

        for (int y = previousHeight; y <= height; ++y) {
            path.push_back({x, y});
        }

        height = previousHeight;
        ++x;
    }

    return true;
}

static vector<pair<int, int>> component;
static int componentStamp;

static int computeComponent(int limit) {
    if (robotX > MAXC || robotY > MAXC) return 0;

    component.clear();
    componentStamp = ++stampValue;

    static vector<pair<int, int>> stack;
    stack.clear();
    stack.push_back({robotX, robotY});
    seen[robotX][robotY] = componentStamp;

    bool escaped = false;

    while (!stack.empty()) {
        auto [x, y] = stack.back();
        stack.pop_back();

        component.push_back({x, y});
        if ((int)component.size() > limit) return -1;

        for (int d = 0; d < 8; ++d) {
            int nx = x + DX[d];
            int ny = y + DY[d];

            if (nx < 1 || ny < 1) continue;

            if (nx > MAXC || ny > MAXC) {
                escaped = true;
                continue;
            }

            if (blackCell[nx][ny] || seen[nx][ny] == componentStamp) {
                continue;
            }

            seen[nx][ny] = componentStamp;
            stack.push_back({nx, ny});
        }
    }

    return escaped ? 0 : 1;
}

static bool lexicographicallyBetter(
    const array<long long, 5> &a,
    const array<long long, 5> &b
) {
    return a < b;
}

static pair<int, int> chooseEnclosedMove() {
    int componentSize = (int)component.size();
    int radius = componentSize <= 400 ? 3 : 2;

    vector<pair<int, int>> candidates;

    for (int dx = -radius; dx <= radius; ++dx) {
        for (int dy = -radius; dy <= radius; ++dy) {
            int x = robotX + dx;
            int y = robotY + dy;

            if (x < 1 || x > MAXC || y < 1 || y > MAXC) continue;
            if (blackCell[x][y]) continue;
            if (seen[x][y] != componentStamp) continue;

            candidates.push_back({x, y});
        }
    }

    if (candidates.empty()) {
        if (robotX >= 1 && robotX <= MAXC &&
            robotY >= 1 && robotY <= MAXC &&
            !blackCell[robotX][robotY]) {
            return {robotX, robotY};
        }
        return fallbackMark();
    }

    array<long long, 5> bestKey = {INF, INF, INF, INF, INF};
    pair<int, int> answer = candidates.front();

    static vector<pair<int, int>> stack;

    for (auto [cx, cy] : candidates) {
        blackCell[cx][cy] = true;

        int replyX[8], replyY[8];
        int replyCount = getMoves(robotX, robotY, replyX, replyY);

        if (replyCount == 0) {
            blackCell[cx][cy] = false;
            return {cx, cy};
        }

        int area[8];
        fill(area, area + 8, -1);

        int evaluationStamp = ++stampValue;

        for (int i = 0; i < replyCount; ++i) {
            if (area[i] >= 0) continue;

            if (replyX[i] > MAXC || replyY[i] > MAXC) {
                area[i] = 1000000000;
                continue;
            }

            int size = 0;
            stack.clear();
            stack.push_back({replyX[i], replyY[i]});
            seen[replyX[i]][replyY[i]] = evaluationStamp;

            while (!stack.empty()) {
                auto [x, y] = stack.back();
                stack.pop_back();
                ++size;

                for (int d = 0; d < 8; ++d) {
                    int nx = x + DX[d];
                    int ny = y + DY[d];

                    if (nx < 1 || ny < 1 ||
                        nx > MAXC || ny > MAXC ||
                        blackCell[nx][ny] ||
                        seen[nx][ny] == evaluationStamp) {
                        continue;
                    }

                    seen[nx][ny] = evaluationStamp;
                    stack.push_back({nx, ny});
                }
            }

            for (int j = 0; j < replyCount; ++j) {
                if (area[j] < 0 &&
                    replyX[j] <= MAXC && replyY[j] <= MAXC &&
                    seen[replyX[j]][replyY[j]] == evaluationStamp) {
                    area[j] = size;
                }
            }
        }

        int maximumArea = 0;
        for (int i = 0; i < replyCount; ++i) {
            maximumArea = max(maximumArea, area[i]);
        }

        int wallNeighbours = 0;
        static const int OX[4] = {1, -1, 0, 0};
        static const int OY[4] = {0, 0, 1, -1};

        for (int d = 0; d < 4; ++d) {
            int nx = cx + OX[d];
            int ny = cy + OY[d];

            if (nx < 1 || ny < 1) {
                ++wallNeighbours;
            } else if (nx <= MAXC && ny <= MAXC && blackCell[nx][ny]) {
                ++wallNeighbours;
            }
        }

        blackCell[cx][cy] = false;

        array<long long, 5> key = {
            maximumArea,
            replyCount,
            -wallNeighbours,
            -(cx + cy),
            max(abs(cx - robotX), abs(cy - robotY))
        };

        if (lexicographicallyBetter(key, bestKey)) {
            bestKey = key;
            answer = {cx, cy};
        }
    }

    return answer;
}

static pair<int, int> decideMove() {
    int moveX[8], moveY[8];
    int moveCount = getMoves(robotX, robotY, moveX, moveY);

    if (moveCount == 0) return fallbackMark();

    if (moveCount == 1 &&
        moveX[0] <= MAXC && moveY[0] <= MAXC) {
        return {moveX[0], moveY[0]};
    }

    for (int i = 0; i < moveCount; ++i) {
        int cx = moveX[i];
        int cy = moveY[i];

        if (cx > MAXC || cy > MAXC) continue;

        blackCell[cx][cy] = true;

        int replyX[8], replyY[8];
        int replyCount = getMoves(robotX, robotY, replyX, replyY);
        bool forced = true;

        for (int j = 0; j < replyCount && forced; ++j) {
            int nextCount = 0;
            int onlyX = -1, onlyY = -1;

            for (int d = 0; d < 8; ++d) {
                int nx = replyX[j] + DX[d];
                int ny = replyY[j] + DY[d];

                if (isWhite(nx, ny)) {
                    ++nextCount;
                    onlyX = nx;
                    onlyY = ny;
                }
            }

            if (nextCount > 1) {
                forced = false;
            } else if (nextCount == 1 &&
                       (onlyX > MAXC || onlyY > MAXC)) {
                forced = false;
            }
        }

        blackCell[cx][cy] = false;

        if (forced) return {cx, cy};
    }

    double elapsed =
        (double)(clock() - startClock) / CLOCKS_PER_SEC;

    if (elapsed > 7.0 || robotX >= MAXC || robotY >= MAXC) {
        return fallbackMark();
    }

    static int turn = 0;
    ++turn;

    int componentResult = -2;

    if (enclosed) {
        componentResult = computeComponent(250000);
    } else if (turn % 16 == 0) {
        componentResult = computeComponent(40000);
    }

    if (componentResult == 1) {
        enclosed = true;
        return chooseEnclosedMove();
    }

    if (componentResult == 0) enclosed = false;

    long long pathCost = 0;
    vector<pair<int, int>> path;

    if (!computeEnclosingPath(pathCost, path)) {
        return fallbackMark();
    }

    if (pathCost == 0) {
        int result = computeComponent(250000);
        if (result == 1) {
            enclosed = true;
            return chooseEnclosedMove();
        }
        return fallbackMark();
    }

    int bestX = -1, bestY = -1;
    int bestDistance = INT_MAX;
    int bestSum = -1;

    for (auto [x, y] : path) {
        if (x < 1 || x > MAXC || y < 1 || y > MAXC) continue;
        if (blackCell[x][y]) continue;

        int distance =
            max(abs(x - robotX), abs(y - robotY));
        int sum = x + y;

        if (distance < bestDistance ||
            (distance == bestDistance && sum > bestSum)) {
            bestDistance = distance;
            bestSum = sum;
            bestX = x;
            bestY = y;
        }
    }

    if (bestX == -1) return fallbackMark();
    return {bestX, bestY};
}

int main() {
    startClock = clock();

    if (scanf("%d %d", &robotX, &robotY) != 2) return 0;
    if (robotX == -1 || robotY == -1) return 0;
    if (robotX == 0 && robotY == 0) return 0;

    while (true) {
        auto [markX, markY] = decideMove();

        markX = max(1, min(MAXC, markX));
        markY = max(1, min(MAXC, markY));

        printf("%d %d\n", markX, markY);
        fflush(stdout);

        blackCell[markX][markY] = true;
        maxBlackX = max(maxBlackX, markX);
        maxBlackY = max(maxBlackY, markY);

        int nextX, nextY;
        if (scanf("%d %d", &nextX, &nextY) != 2) return 0;

        if (nextX == -1 || nextY == -1) return 0;
        if (nextX == 0 && nextY == 0) return 0;

        robotX = nextX;
        robotY = nextY;
    }
}

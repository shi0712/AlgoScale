#include <bits/stdc++.h>
using namespace std;

struct VecHash {
    size_t operator()(const vector<int>& v) const noexcept {
        uint64_t h = 1469598103934665603ULL;
        for (int x : v) {
            h ^= static_cast<uint64_t>(x + 1);
            h *= 1099511628211ULL;
        }
        return static_cast<size_t>(h);
    }
};

vector<int> clsObs, clsPos, clsL, clsR, clsF;
vector<char> clsBad;

bool knownPosition(const vector<int>& b) {
    if (b.empty()) return false;
    int p = clsPos[b[0]];
    for (int x : b) {
        if (clsPos[x] != p) return false;
    }
    return true;
}

bool hasBadClass(const vector<int>& b) {
    for (int x : b) {
        if (clsBad[x]) return true;
    }
    return false;
}

struct Outcome {
    int action = -1;
    vector<vector<int>> groups;
    int maxSize = 0;
    long long sumSquares = 0;
    bool bad = false;
};

struct Solver {
    struct Info {
        int action = -1;
        int cost = INT_MAX;
        int failDepth = -1;
        bool anyFail = false;
    };

    unordered_map<vector<int>, Info, VecHash> memo;
    unordered_set<vector<int>, VecHash> path;
    unordered_set<vector<int>, VecHash> optimized;
    unordered_set<vector<int>, VecHash> seen;

    long long nodes = 0;
    long long budget = 0;
    bool aborted = false;
    chrono::steady_clock::time_point deadline;

    static int actionPriority(int a) {
        if (a == 2) return 0;
        if (a == 0) return 1;
        return 2;
    }

    bool tick() {
        if (aborted) return false;
        ++nodes;
        if (nodes > budget) {
            aborted = true;
            return false;
        }
        if ((nodes & 255LL) == 0 &&
            chrono::steady_clock::now() > deadline) {
            aborted = true;
            return false;
        }
        return true;
    }

    vector<Outcome> makeOutcomes(const vector<int>& b) {
        vector<Outcome> result;
        if (b.empty()) return result;

        for (int a = 0; a < 3; ++a) {
            if (a == 2) {
                bool canStep = true;
                for (int x : b) {
                    if (clsF[x] < 0) {
                        canStep = false;
                        break;
                    }
                }
                if (!canStep) continue;
            }

            vector<int> next;
            next.reserve(b.size());
            for (int x : b) {
                if (a == 0) next.push_back(clsL[x]);
                else if (a == 1) next.push_back(clsR[x]);
                else next.push_back(clsF[x]);
            }
            sort(next.begin(), next.end());
            next.erase(unique(next.begin(), next.end()), next.end());

            Outcome o;
            o.action = a;
            for (size_t i = 0; i < next.size();) {
                size_t j = i + 1;
                while (j < next.size() && clsObs[next[j]] == clsObs[next[i]]) {
                    ++j;
                }
                vector<int> group(next.begin() + static_cast<long>(i),
                                  next.begin() + static_cast<long>(j));
                o.maxSize = max(o.maxSize, static_cast<int>(group.size()));
                o.sumSquares += 1LL * static_cast<long long>(group.size()) *
                                static_cast<long long>(group.size());
                for (int x : group) {
                    if (clsBad[x]) {
                        o.bad = true;
                        break;
                    }
                }
                o.groups.push_back(std::move(group));
                i = j;
            }
            result.push_back(std::move(o));
        }

        sort(result.begin(), result.end(), [](const Outcome& x, const Outcome& y) {
            if (x.bad != y.bad) return !x.bad;
            if (x.maxSize != y.maxSize) return x.maxSize < y.maxSize;
            if (x.sumSquares != y.sumSquares) return x.sumSquares < y.sumSquares;
            return actionPriority(x.action) < actionPriority(y.action);
        });
        return result;
    }

    bool anyStrategy(const vector<int>& b, bool& hitPath) {
        if (knownPosition(b)) return true;
        if (hasBadClass(b)) return false;

        auto it = memo.find(b);
        if (it != memo.end()) {
            if (it->second.anyFail) return false;
            if (it->second.cost != INT_MAX) return true;
        }

        if (path.find(b) != path.end()) {
            hitPath = true;
            return false;
        }

        if (!tick()) return false;
        path.insert(b);

        vector<Outcome> outcomes = makeOutcomes(b);
        for (const Outcome& o : outcomes) {
            if (o.bad) continue;
            bool ok = true;
            int worst = 0;
            for (const vector<int>& group : o.groups) {
                if (knownPosition(group)) continue;
                bool childHit = false;
                if (!anyStrategy(group, childHit)) {
                    if (childHit) hitPath = true;
                    ok = false;
                    break;
                }
                if (aborted) {
                    ok = false;
                    break;
                }
                auto child = memo.find(group);
                if (child == memo.end() || child->second.cost == INT_MAX) {
                    ok = false;
                    break;
                }
                worst = max(worst, child->second.cost);
            }
            if (ok) {
                Info& info = memo[b];
                info.action = o.action;
                info.cost = 1 + worst;
                path.erase(b);
                return true;
            }
        }

        path.erase(b);
        if (!aborted && !hitPath) {
            memo[b].anyFail = true;
        }
        return false;
    }

    bool boundedStrategy(const vector<int>& b, int limit) {
        if (knownPosition(b)) return true;
        if (hasBadClass(b)) return false;

        auto it = memo.find(b);
        if (it != memo.end()) {
            if (it->second.anyFail) return false;
            if (it->second.cost <= limit) return true;
            if (it->second.failDepth >= limit) return false;
        }

        if (limit <= 0) return false;
        if (!tick()) return false;

        vector<Outcome> outcomes = makeOutcomes(b);
        for (const Outcome& o : outcomes) {
            if (o.bad) continue;
            bool ok = true;
            int worst = 0;
            for (const vector<int>& group : o.groups) {
                if (knownPosition(group)) continue;
                if (!boundedStrategy(group, limit - 1)) {
                    ok = false;
                    break;
                }
                if (aborted) {
                    ok = false;
                    break;
                }
                auto child = memo.find(group);
                if (child == memo.end() || child->second.cost == INT_MAX) {
                    ok = false;
                    break;
                }
                worst = max(worst, child->second.cost);
            }
            if (ok) {
                Info& info = memo[b];
                info.action = o.action;
                info.cost = 1 + worst;
                return true;
            }
        }

        if (!aborted) {
            Info& info = memo[b];
            info.failDepth = max(info.failDepth, limit);
        }
        return false;
    }

    void optimize(const vector<int>& b) {
        auto it = memo.find(b);
        if (it == memo.end() || it->second.cost == INT_MAX) return;

        int upper = it->second.cost;
        nodes = 0;
        budget = 700000;
        aborted = false;

        const int maxDepth = 40;
        for (int limit = 0; limit < upper && limit <= maxDepth; ++limit) {
            if (aborted) break;
            if (boundedStrategy(b, limit)) break;
        }
        aborted = false;
    }

    int greedyAction(const vector<int>& b) {
        vector<Outcome> outcomes = makeOutcomes(b);
        int best = -1;
        array<long long, 5> bestScore = {
            LLONG_MAX, LLONG_MAX, LLONG_MAX, LLONG_MAX, LLONG_MAX
        };

        for (const Outcome& o : outcomes) {
            if (o.bad) continue;
            long long seenCount = 0;
            long long knownCount = 0;
            for (const vector<int>& group : o.groups) {
                if (seen.find(group) != seen.end()) ++seenCount;
                if (knownPosition(group)) ++knownCount;
            }
            array<long long, 5> score = {
                seenCount,
                o.maxSize,
                o.sumSquares,
                -knownCount,
                actionPriority(o.action)
            };
            if (score < bestScore) {
                bestScore = score;
                best = o.action;
            }
        }

        if (best >= 0) return best;
        if (!outcomes.empty()) return outcomes[0].action;
        return 0;
    }

    int choose(const vector<int>& b) {
        auto it = memo.find(b);
        bool hadPolicy = it != memo.end() && it->second.cost != INT_MAX;

        if (hadPolicy) {
            if (optimized.find(b) == optimized.end()) {
                optimize(b);
                optimized.insert(b);
            }
            auto now = memo.find(b);
            if (now != memo.end() && now->second.action >= 0) {
                return now->second.action;
            }
        }

        nodes = 0;
        budget = 500000;
        aborted = false;
        bool hitPath = false;
        bool found = anyStrategy(b, hitPath);

        if (!found && !aborted) return -1;

        if (found) {
            optimize(b);
            optimized.insert(b);
            auto now = memo.find(b);
            if (now != memo.end() && now->second.action >= 0) {
                return now->second.action;
            }
        }

        return greedyAction(b);
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int r, c;
    if (!(cin >> r >> c)) return 0;

    vector<string> grid(r);
    for (int i = 0; i < r; ++i) cin >> grid[i];

    int initialDistance;
    if (!(cin >> initialDistance)) return 0;
    if (initialDistance < 0) return 0;

    auto startTime = chrono::steady_clock::now();

    vector<int> cellId(r * c, -1);
    vector<int> cellRow, cellCol;
    for (int i = 0; i < r; ++i) {
        for (int j = 0; j < c; ++j) {
            if (grid[i][j] == '.') {
                cellId[i * c + j] = static_cast<int>(cellRow.size());
                cellRow.push_back(i);
                cellCol.push_back(j);
            }
        }
    }

    int openCount = static_cast<int>(cellRow.size());
    int stateCount = openCount * 4;

    vector<int> statePos(stateCount), stateDist(stateCount);
    vector<int> stateL(stateCount), stateR(stateCount), stateF(stateCount, -1);

    const int dr[4] = {-1, 0, 1, 0};
    const int dc[4] = {0, 1, 0, -1};

    for (int p = 0; p < openCount; ++p) {
        int row = cellRow[p];
        int col = cellCol[p];
        for (int dir = 0; dir < 4; ++dir) {
            int s = p * 4 + dir;
            statePos[s] = p;
            stateL[s] = p * 4 + (dir + 3) % 4;
            stateR[s] = p * 4 + (dir + 1) % 4;

            int distance = 0;
            int nr = row + dr[dir];
            int nc = col + dc[dir];
            while (nr >= 0 && nr < r && nc >= 0 && nc < c &&
                   grid[nr][nc] == '.') {
                ++distance;
                nr += dr[dir];
                nc += dc[dir];
            }
            stateDist[s] = distance;
            if (distance > 0) {
                stateF[s] = cellId[nr * c + nc] * 4 + dir;
            }
        }
    }

    vector<int> cls(stateCount, 0);
    vector<int> order(stateCount);
    iota(order.begin(), order.end(), 0);
    sort(order.begin(), order.end(), [&](int a, int b) {
        return stateDist[a] < stateDist[b];
    });

    int classCount = 0;
    for (int i = 0; i < stateCount; ++i) {
        if (i == 0 || stateDist[order[i]] != stateDist[order[i - 1]]) {
            ++classCount;
        }
        cls[order[i]] = classCount - 1;
    }

    while (true) {
        vector<pair<array<int, 4>, int>> signatures(stateCount);
        for (int s = 0; s < stateCount; ++s) {
            signatures[s].first[0] = cls[s];
            signatures[s].first[1] = cls[stateL[s]];
            signatures[s].first[2] = cls[stateR[s]];
            signatures[s].first[3] = stateF[s] < 0 ? -1 : cls[stateF[s]];
            signatures[s].second = s;
        }
        sort(signatures.begin(), signatures.end());

        vector<int> nextCls(stateCount, 0);
        int nextCount = 0;
        for (int i = 0; i < stateCount; ++i) {
            if (i == 0 || signatures[i].first != signatures[i - 1].first) {
                ++nextCount;
            }
            nextCls[signatures[i].second] = nextCount - 1;
        }

        if (nextCount == classCount) break;
        cls.swap(nextCls);
        classCount = nextCount;
    }

    vector<int> representative(classCount, -1);
    for (int s = 0; s < stateCount; ++s) {
        if (representative[cls[s]] < 0) representative[cls[s]] = s;
    }

    clsObs.assign(classCount, 0);
    clsPos.assign(classCount, -1);
    clsL.assign(classCount, -1);
    clsR.assign(classCount, -1);
    clsF.assign(classCount, -1);
    clsBad.assign(classCount, 0);

    for (int s = 0; s < stateCount; ++s) {
        int cl = cls[s];
        if (clsPos[cl] < 0) clsPos[cl] = statePos[s];
        else if (clsPos[cl] != statePos[s]) clsBad[cl] = 1;
    }

    vector<vector<int>> byDistance(r * c + 1);
    for (int cl = 0; cl < classCount; ++cl) {
        int s = representative[cl];
        clsObs[cl] = stateDist[s];
        clsL[cl] = cls[stateL[s]];
        clsR[cl] = cls[stateR[s]];
        clsF[cl] = stateF[s] < 0 ? -1 : cls[stateF[s]];
        byDistance[clsObs[cl]].push_back(cl);
    }

    Solver solver;
    solver.deadline = startTime + chrono::milliseconds(8000);

    vector<int> belief;
    if (initialDistance >= 0 &&
        initialDistance < static_cast<int>(byDistance.size())) {
        belief = byDistance[initialDistance];
    }

    const string command[3] = {"left", "right", "step"};

    while (true) {
        if (belief.empty()) return 0;

        if (knownPosition(belief)) {
            int p = clsPos[belief[0]];
            cout << "yes " << cellRow[p] + 1 << ' ' << cellCol[p] + 1
                 << '\n' << flush;
            return 0;
        }

        if (hasBadClass(belief)) {
            cout << "no\n" << flush;
            return 0;
        }

        solver.seen.insert(belief);
        int action = solver.choose(belief);
        if (action < 0) {
            cout << "no\n" << flush;
            return 0;
        }

        cout << command[action] << '\n' << flush;

        int nextDistance;
        if (!(cin >> nextDistance)) return 0;
        if (nextDistance < 0) return 0;

        vector<int> next;
        next.reserve(belief.size());
        for (int x : belief) {
            if (action == 0) next.push_back(clsL[x]);
            else if (action == 1) next.push_back(clsR[x]);
            else next.push_back(clsF[x]);
        }
        sort(next.begin(), next.end());
        next.erase(unique(next.begin(), next.end()), next.end());

        belief.clear();
        for (int x : next) {
            if (clsObs[x] == nextDistance) belief.push_back(x);
        }
    }
}

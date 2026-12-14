#include <bits/stdc++.h>
using namespace std;

using Belief = vector<uint16_t>;

static constexpr int INF = 1'000'000'000;

enum Action : uint8_t {
    ACT_LEFT = 0,
    ACT_RIGHT = 1,
    ACT_STEP = 2,
    ACT_YES = 3,
    ACT_NO = 4
};

struct MemoValue {
    int cost;
    uint8_t action;
};

struct BeliefHash {
    size_t operator()(const Belief& v) const noexcept {
        uint64_t h = 0xcbf29ce484222325ULL;
        for (uint16_t x : v) {
            h ^= static_cast<uint64_t>(x) + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
            h *= 0x100000001b3ULL;
        }
        return static_cast<size_t>(h);
    }
};

class Solver {
public:
    int rows, cols;
    int cellCount;
    int stateCount;

    vector<string> grid;
    vector<vector<int>> cellId;
    vector<int> cellRow, cellCol;
    vector<uint8_t> distState;
    vector<int> nextState;

    unordered_map<Belief, MemoValue, BeliefHash> memo;

    Solver(int r, int c, vector<string> g)
        : rows(r), cols(c), grid(std::move(g)) {
        build();
        memo.reserve(200000);
        memo.max_load_factor(0.7f);
    }

    static void sortBelief(Belief& b) {
        sort(b.begin(), b.end());
    }

    bool isGoal(const Belief& b) const {
        if (b.empty()) return false;
        int firstCell = static_cast<int>(b[0]) >> 2;
        for (uint16_t s : b) {
            if ((static_cast<int>(s) >> 2) != firstCell) return false;
        }
        return true;
    }

    MemoValue solve(const Belief& start) {
        auto memoIt = memo.find(start);
        if (memoIt != memo.end()) return memoIt->second;

        struct LocalNode {
            Belief belief;
            int termCost = INF;
            uint8_t termAction = ACT_NO;
            bool fromMemo = false;
        };

        vector<LocalNode> nodes;
        vector<vector<pair<int, uint8_t>>> incoming;
        unordered_map<Belief, int, BeliefHash> index;

        index.reserve(64);

        auto addNode = [&](const Belief& b) -> int {
            auto it = index.find(b);
            if (it != index.end()) return it->second;

            int id = static_cast<int>(nodes.size());
            nodes.push_back(LocalNode{b, INF, ACT_NO, false});
            incoming.emplace_back();
            index.emplace(b, id);
            return id;
        };

        addNode(start);

        for (size_t idxNode = 0; idxNode < nodes.size(); ++idxNode) {
            if (nodes[idxNode].fromMemo) continue;

            // A node may already have been solved by a recursive call on another belief.
            auto globalIt = memo.find(nodes[idxNode].belief);
            if (globalIt != memo.end()) {
                nodes[idxNode].fromMemo = true;
                if (globalIt->second.cost < INF) {
                    nodes[idxNode].termCost = globalIt->second.cost;
                    nodes[idxNode].termAction = globalIt->second.action;
                }
                continue;
            }

            if (isGoal(nodes[idxNode].belief)) {
                nodes[idxNode].termCost = 1;
                nodes[idxNode].termAction = ACT_YES;
                continue;
            }

            for (int act = 0; act < 3; ++act) {
                const Belief& b = nodes[idxNode].belief;
                vector<uint32_t> transformed;
                transformed.reserve(b.size());

                bool ok = true;

                for (uint16_t s16 : b) {
                    int s = static_cast<int>(s16);
                    int ns = -1;

                    if (act == ACT_LEFT) {
                        int cellPart = s & ~3;
                        int dir = s & 3;
                        int ndir = (dir + 3) & 3;
                        ns = cellPart | ndir;
                    } else if (act == ACT_RIGHT) {
                        int cellPart = s & ~3;
                        int dir = s & 3;
                        int ndir = (dir + 1) & 3;
                        ns = cellPart | ndir;
                    } else {
                        ns = nextState[s];
                        if (ns < 0) {
                            ok = false;
                            break;
                        }
                    }

                    uint32_t observation = distState[ns];
                    transformed.push_back((observation << 16) | static_cast<uint32_t>(ns));
                }

                if (!ok || transformed.empty()) continue;

                sort(transformed.begin(), transformed.end());

                int groupCount = 1;
                uint32_t prevObs = transformed[0] >> 16;
                for (size_t i = 1; i < transformed.size(); ++i) {
                    uint32_t obs = transformed[i] >> 16;
                    if (obs != prevObs) {
                        ++groupCount;
                        prevObs = obs;
                    }
                }

                if (groupCount == 1) {
                    Belief target;
                    target.reserve(transformed.size());
                    for (uint32_t packed : transformed) {
                        target.push_back(static_cast<uint16_t>(packed & 0xFFFFu));
                    }

                    int targetId = addNode(target);
                    incoming[targetId].push_back({static_cast<int>(idxNode), static_cast<uint8_t>(act)});
                } else {
                    int worst = 0;
                    bool valid = true;

                    size_t pos = 0;
                    while (pos < transformed.size()) {
                        size_t end = pos + 1;
                        uint32_t obs = transformed[pos] >> 16;
                        while (end < transformed.size() &&
                               (transformed[end] >> 16) == obs) {
                            ++end;
                        }

                        Belief branch;
                        branch.reserve(end - pos);
                        for (size_t k = pos; k < end; ++k) {
                            branch.push_back(static_cast<uint16_t>(transformed[k] & 0xFFFFu));
                        }

                        MemoValue sub = solve(branch);
                        if (sub.cost >= INF) {
                            valid = false;
                            break;
                        }
                        worst = max(worst, sub.cost);

                        pos = end;
                    }

                    if (valid) {
                        int candidate = 1 + worst;
                        if (candidate < nodes[idxNode].termCost) {
                            nodes[idxNode].termCost = candidate;
                            nodes[idxNode].termAction = static_cast<uint8_t>(act);
                        }
                    }
                }
            }
        }

        const int m = static_cast<int>(nodes.size());
        vector<int> dist(m, INF);
        vector<uint8_t> action(m, ACT_NO);

        using QueueItem = pair<int, int>;
        priority_queue<QueueItem, vector<QueueItem>, greater<QueueItem>> pq;

        for (int i = 0; i < m; ++i) {
            if (nodes[i].termCost < INF) {
                dist[i] = nodes[i].termCost;
                action[i] = nodes[i].termAction;
                pq.push({dist[i], i});
            }
        }

        while (!pq.empty()) {
            auto [curDist, v] = pq.top();
            pq.pop();

            if (curDist != dist[v]) continue;

            for (auto [pred, edgeAction] : incoming[v]) {
                int nd = curDist + 1;
                if (nd < dist[pred]) {
                    dist[pred] = nd;
                    action[pred] = edgeAction;
                    pq.push({nd, pred});
                }
            }
        }

        for (int i = 0; i < m; ++i) {
            if (!nodes[i].fromMemo) {
                MemoValue value;
                if (dist[i] < INF) {
                    value = {dist[i], action[i]};
                } else {
                    value = {INF, ACT_NO};
                }
                memo.emplace(nodes[i].belief, value);
            }
        }

        auto resultIt = memo.find(start);
        if (resultIt != memo.end()) return resultIt->second;

        if (dist[0] < INF) return {dist[0], action[0]};
        return {INF, ACT_NO};
    }

    Belief applyAction(const Belief& b, uint8_t act) const {
        Belief result;
        result.reserve(b.size());

        for (uint16_t s16 : b) {
            int s = static_cast<int>(s16);
            int ns = -1;

            if (act == ACT_LEFT) {
                int cellPart = s & ~3;
                int dir = s & 3;
                ns = cellPart | ((dir + 3) & 3);
            } else if (act == ACT_RIGHT) {
                int cellPart = s & ~3;
                int dir = s & 3;
                ns = cellPart | ((dir + 1) & 3);
            } else if (act == ACT_STEP) {
                ns = nextState[s];
            }

            if (ns >= 0) {
                result.push_back(static_cast<uint16_t>(ns));
            }
        }

        return result;
    }

private:
    void build() {
        static const int dr[4] = {-1, 0, 1, 0};
        static const int dc[4] = {0, 1, 0, -1};

        cellId.assign(rows, vector<int>(cols, -1));

        cellCount = 0;
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                if (grid[r][c] == '.') {
                    cellId[r][c] = cellCount++;
                    cellRow.push_back(r);
                    cellCol.push_back(c);
                }
            }
        }

        stateCount = cellCount * 4;
        distState.assign(stateCount, 0);
        nextState.assign(stateCount, -1);

        for (int cell = 0; cell < cellCount; ++cell) {
            int r = cellRow[cell];
            int c = cellCol[cell];

            for (int dir = 0; dir < 4; ++dir) {
                int state = cell * 4 + dir;

                int nr = r + dr[dir];
                int nc = c + dc[dir];

                if (nr >= 0 && nr < rows && nc >= 0 && nc < cols &&
                    grid[nr][nc] == '.') {
                    nextState[state] = cellId[nr][nc] * 4 + dir;
                } else {
                    nextState[state] = -1;
                }

                int count = 0;
                int rr = nr;
                int cc = nc;

                while (rr >= 0 && rr < rows && cc >= 0 && cc < cols &&
                       grid[rr][cc] == '.') {
                    ++count;
                    rr += dr[dir];
                    cc += dc[dir];
                }

                distState[state] = static_cast<uint8_t>(count);
            }
        }
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int r, c;
    if (!(cin >> r >> c)) return 0;

    vector<string> grid(r);
    for (int i = 0; i < r; ++i) {
        cin >> grid[i];
    }

    Solver solver(r, c, grid);

    Belief current;
    current.reserve(solver.stateCount);
    for (int s = 0; s < solver.stateCount; ++s) {
        current.push_back(static_cast<uint16_t>(s));
    }

    while (true) {
        int observed;
        if (!(cin >> observed)) return 0;
        if (observed < 0) return 0;

        Belief filtered;
        filtered.reserve(current.size());

        for (uint16_t s : current) {
            if (solver.distState[s] == observed) {
                filtered.push_back(s);
            }
        }

        Solver::sortBelief(filtered);
        current.swap(filtered);

        MemoValue result = solver.solve(current);

        if (result.action == ACT_NO || result.cost >= INF) {
            cout << "no\n" << flush;
            return 0;
        }

        if (result.action == ACT_YES) {
            int state = current[0];
            int cell = state >> 2;
            int answerRow = solver.cellRow[cell] + 1;
            int answerCol = solver.cellCol[cell] + 1;

            cout << "yes " << answerRow << ' ' << answerCol << '\n' << flush;
            return 0;
        }

        if (result.action == ACT_LEFT) {
            cout << "left\n" << flush;
        } else if (result.action == ACT_RIGHT) {
            cout << "right\n" << flush;
        } else {
            cout << "step\n" << flush;
        }

        current = solver.applyAction(current, result.action);
    }
}

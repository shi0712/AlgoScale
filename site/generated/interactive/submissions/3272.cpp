#include <bits/stdc++.h>
using namespace std;

enum { NOT_GOAL = 0, GOAL_YES = 1, GOAL_NO = 2 };

struct VecHash {
    size_t operator()(const vector<int>& v) const {
        uint64_t h = 0x9e3779b97f4a7c15ULL;
        for (int x : v) {
            uint64_t z = (uint64_t)(x + 0x9e3777b9U);
            z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
            z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
            z ^= z >> 31;
            h ^= z + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
        }
        return (size_t)h;
    }
};

struct ActionEval {
    bool progress;
    int cost;
    long long maxClasses;
    long long maxStates;
    int goalGroups;
};

static int R, C;
static vector<string> grid;
static vector<vector<int>> cellId;
static vector<int> cellRow, cellCol;
static vector<int> obs;
static vector<array<int, 3>> nxt;

static vector<array<int, 3>> head, predLink;
static int blockCount = 0;
static vector<vector<int>> blocks;
static vector<int> stateBlock, loc;
static vector<int> parentBlock, splitAction, depthBlock, tinBlock;
static vector<array<int, 3>> classNext;
static vector<int> classObs, classRep;
static vector<vector<int>> upBlock;

static vector<int> clsMark, clsFirst;
static vector<unsigned char> clsAmb;
static int clsStamp = 0;

static int lcaBlock(int u, int v) {
    if (depthBlock[u] < depthBlock[v]) swap(u, v);
    int diff = depthBlock[u] - depthBlock[v];
    for (int k = 0; k < (int)upBlock.size(); ++k) {
        if (diff & (1 << k)) u = upBlock[k][u];
    }
    if (u == v) return u;
    for (int k = (int)upBlock.size() - 1; k >= 0; --k) {
        if (upBlock[k][u] != upBlock[k][v]) {
            u = upBlock[k][u];
            v = upBlock[k][v];
        }
    }
    return upBlock[0][u];
}

static vector<int> distinguishingWord(int s, int t) {
    vector<int> word;
    int guard = 0;
    while (obs[s] == obs[t]) {
        int bs = stateBlock[s];
        int bt = stateBlock[t];
        if (bs == bt) return {};
        int b = lcaBlock(bs, bt);
        int a = splitAction[b];
        if (a < 0) return {};
        word.push_back(a);
        s = nxt[a][s];
        t = nxt[a][t];
        if (++guard > (int)obs.size() + 5) return {};
    }
    return word;
}

static vector<int> bestPairWord(const vector<int>& classes) {
    if (classes.size() <= 1) return {};
    if (classes.size() == 2) {
        return distinguishingWord(classRep[classes[0]], classRep[classes[1]]);
    }

    vector<pair<int, int>> order;
    order.reserve(classes.size());
    for (int c : classes) order.push_back({tinBlock[c], c});
    sort(order.begin(), order.end());

    struct Cand {
        int dep, a, b;
    };
    vector<Cand> cand;
    cand.reserve(order.size() - 1);
    for (size_t i = 1; i < order.size(); ++i) {
        int a = order[i - 1].second;
        int b = order[i].second;
        int p = lcaBlock(a, b);
        cand.push_back({depthBlock[p], a, b});
    }
    sort(cand.begin(), cand.end(), [](const Cand& x, const Cand& y) {
        if (x.dep != y.dep) return x.dep < y.dep;
        if (x.a != y.a) return x.a < y.a;
        return x.b < y.b;
    });

    static const int rankAction[3] = {1, 2, 0};
    vector<int> best;
    int lim = min(12, (int)cand.size());
    for (int i = 0; i < lim; ++i) {
        vector<int> w = distinguishingWord(classRep[cand[i].a], classRep[cand[i].b]);
        if (w.empty()) continue;
        bool better = best.empty();
        if (!best.empty()) {
            if (w.size() != best.size()) {
                better = w.size() < best.size();
            } else {
                for (size_t k = 0; k < w.size(); ++k) {
                    if (w[k] != best[k]) {
                        better = rankAction[w[k]] < rankAction[best[k]];
                        break;
                    }
                }
            }
        }
        if (better) best = std::move(w);
    }
    if (best.empty() && !cand.empty()) {
        best = distinguishingWord(classRep[cand[0].a], classRep[cand[0].b]);
    }
    return best;
}

static vector<int> shortenSetup(const vector<int>& classes, const vector<int>& upper) {
    if (upper.size() <= 2 || classes.size() > 300) return upper;

    vector<int> start = classes;
    sort(start.begin(), start.end());
    start.erase(unique(start.begin(), start.end()), start.end());

    struct Node {
        vector<int> cls;
        int parent, action, depth;
    };

    vector<Node> nodes;
    nodes.push_back({start, -1, -1, 0});
    unordered_map<vector<int>, int, VecHash> vis;
    vis.reserve(4096);
    vis.emplace(start, 0);

    const int maxNodes = 2500;
    const int maxDepth = (int)upper.size() - 1;
    const long long maxWork = 700000;
    long long work = 0;
    const int actionOrder[3] = {2, 0, 1};

    auto reconstruct = [&](int idx, int lastAction) {
        vector<int> w;
        w.push_back(lastAction);
        while (nodes[idx].parent != -1) {
            w.push_back(nodes[idx].action);
            idx = nodes[idx].parent;
        }
        reverse(w.begin(), w.end());
        return w;
    };

    for (size_t qi = 0; qi < nodes.size() && (int)nodes.size() < maxNodes; ++qi) {
        vector<int> cur = nodes[qi].cls;
        if (nodes[qi].depth >= maxDepth) continue;
        int currentObs = classObs[cur[0]];

        for (int a : actionOrder) {
            if (a == 2 && currentObs == 0) continue;

            work += (long long)cur.size();
            if (work > maxWork) return upper;

            vector<int> mapped;
            mapped.reserve(cur.size());
            int firstOut = -1;
            bool different = false;

            for (int c : cur) {
                int nc = classNext[c][a];
                int out = classObs[nc];
                if (firstOut == -1) firstOut = out;
                else if (out != firstOut) different = true;
                mapped.push_back(nc);
            }

            if (different) return reconstruct((int)qi, a);

            sort(mapped.begin(), mapped.end());
            mapped.erase(unique(mapped.begin(), mapped.end()), mapped.end());
            if (mapped.size() < cur.size()) return reconstruct((int)qi, a);

            if (vis.find(mapped) != vis.end()) continue;
            int ni = (int)nodes.size();
            vis.emplace(mapped, ni);
            int dep = nodes[qi].depth + 1;
            nodes.push_back({std::move(mapped), (int)qi, a, dep});
        }
    }
    return upper;
}

static int analyzeBelief(const vector<int>& B, vector<int>& classes) {
    classes.clear();
    if (B.empty()) return NOT_GOAL;

    if (++clsStamp == INT_MAX) {
        fill(clsMark.begin(), clsMark.end(), 0);
        clsStamp = 1;
    }

    int firstCell = B[0] / 4;
    bool samePosition = true;

    for (int s : B) {
        int p = s / 4;
        if (p != firstCell) samePosition = false;

        int c = stateBlock[s];
        if (clsMark[c] != clsStamp) {
            clsMark[c] = clsStamp;
            clsFirst[c] = p;
            clsAmb[c] = 0;
            classes.push_back(c);
        } else if (clsFirst[c] != p) {
            clsAmb[c] = 1;
        }
    }

    if (samePosition) return GOAL_YES;

    bool allAmbiguous = true;
    for (int c : classes) {
        if (!clsAmb[c]) {
            allAmbiguous = false;
            break;
        }
    }
    return allAmbiguous ? GOAL_NO : NOT_GOAL;
}

static vector<vector<int>> partitionBelief(const vector<int>& B, int action) {
    array<vector<int>, 100> groups;
    for (int s : B) {
        int t = nxt[action][s];
        groups[obs[t]].push_back(t);
    }
    vector<vector<int>> result;
    for (auto& v : groups) {
        if (!v.empty()) result.push_back(std::move(v));
    }
    return result;
}

static ActionEval evaluateAction(const vector<int>& B, int action, int currentClassCount) {
    auto groups = partitionBelief(B, action);
    int ng = (int)groups.size();

    vector<vector<int>> groupClasses(ng);
    vector<unsigned char> isGoal(ng, 0);

    bool progress = (ng > 1);
    for (int i = 0; i < ng; ++i) {
        isGoal[i] = (analyzeBelief(groups[i], groupClasses[i]) != NOT_GOAL);
    }

    if (ng == 1) {
        if (isGoal[0] || (int)groupClasses[0].size() < currentClassCount) {
            progress = true;
        }
    }

    if (!progress) return {false, INT_MAX, 0, 0, 0};

    int maxUpper = 0;
    long long maxClasses = 0;
    long long maxStates = 0;
    int goalGroups = 0;

    for (int i = 0; i < ng; ++i) {
        if (isGoal[i]) {
            ++goalGroups;
            continue;
        }
        vector<int> w = bestPairWord(groupClasses[i]);
        maxUpper = max(maxUpper, (int)w.size());
        maxClasses = max(maxClasses, (long long)groupClasses[i].size());
        maxStates = max(maxStates, (long long)groups[i].size());
    }

    return {true, 1 + maxUpper, maxClasses, maxStates, goalGroups};
}

static void buildAutomaton() {
    int openCount = 0;
    cellId.assign(R, vector<int>(C, -1));
    cellRow.clear();
    cellCol.clear();
    for (int i = 0; i < R; ++i) {
        for (int j = 0; j < C; ++j) {
            if (grid[i][j] == '.') {
                cellId[i][j] = openCount++;
                cellRow.push_back(i);
                cellCol.push_back(j);
            }
        }
    }

    int N = 4 * openCount;
    obs.assign(N, 0);
    nxt.resize(N);

    const int dr[4] = {-1, 0, 1, 0};
    const int dc[4] = {0, 1, 0, -1};

    for (int i = 0; i < R; ++i) {
        for (int j = 0; j < C; ++j) {
            int id = cellId[i][j];
            if (id < 0) continue;
            for (int d = 0; d < 4; ++d) {
                int s = id * 4 + d;
                int ii = i + dr[d];
                int jj = j + dc[d];
                int dist = 0;
                while (ii >= 0 && ii < R && jj >= 0 && jj < C && grid[ii][jj] == '.') {
                    ++dist;
                    ii += dr[d];
                    jj += dc[d];
                }
                obs[s] = dist;
                nxt[s][0] = id * 4 + ((d + 3) & 3);
                nxt[s][1] = id * 4 + ((d + 1) & 3);
                if (dist > 0) {
                    nxt[s][2] = cellId[i + dr[d]][j + dc[d]] * 4 + d;
                } else {
                    nxt[s][2] = s;
                }
            }
        }
    }

    head.assign(N, array<int, 3>{-1, -1, -1});
    predLink.assign(N, array<int, 3>{-1, -1, -1});
    for (int s = 0; s < N; ++s) {
        for (int a = 0; a < 3; ++a) {
            int q = nxt[s][a];
            predLink[s][a] = head[q][a];
            head[q][a] = s;
        }
    }

    const int MAXB = 2 * N + 5;
    blocks.resize(MAXB);
    stateBlock.assign(N, -1);
    loc.assign(N, -1);
    parentBlock.assign(MAXB, -1);
    splitAction.assign(MAXB, -1);
    depthBlock.assign(MAXB, 0);
    blockCount = 0;

    auto newBlock = [&]() -> int {
        return blockCount++;
    };

    vector<unsigned char> inW(MAXB, 0);
    deque<int> W;
    auto enqueue = [&](int b) {
        if (!inW[b]) {
            inW[b] = 1;
            W.push_back(b);
        }
    };

    vector<vector<int>> byObs(100);
    for (int s = 0; s < N; ++s) byObs[obs[s]].push_back(s);

    for (int o = 0; o < 100; ++o) {
        if (byObs[o].empty()) continue;
        int b = newBlock();
        blocks[b] = std::move(byObs[o]);
        parentBlock[b] = -1;
        splitAction[b] = -1;
        depthBlock[b] = 0;
        for (int k = 0; k < (int)blocks[b].size(); ++k) {
            int s = blocks[b][k];
            stateBlock[s] = b;
            loc[s] = k;
        }
        enqueue(b);
    }

    vector<int> mark(N, 0), markBlock(MAXB, 0);
    vector<vector<int>> markedByBlock(MAXB);
    vector<int> affected;
    int stamp = 0;

    while (!W.empty()) {
        int a = W.front();
        W.pop_front();
        inW[a] = 0;
        if (blocks[a].empty()) continue;

        vector<int> splitter = blocks[a];

        for (int act = 0; act < 3; ++act) {
            if (++stamp == INT_MAX) {
                fill(mark.begin(), mark.end(), 0);
                fill(markBlock.begin(), markBlock.end(), 0);
                stamp = 1;
            }
            affected.clear();

            for (int q : splitter) {
                for (int p = head[act][q]; p != -1; p = predLink[act][p]) {
                    if (mark[p] == stamp) continue;
                    mark[p] = stamp;
                    int b = stateBlock[p];
                    if (markBlock[b] != stamp) {
                        markBlock[b] = stamp;
                        markedByBlock[b].clear();
                        affected.push_back(b);
                    }
                    markedByBlock[b].push_back(p);
                }
            }

            for (int b : affected) {
                vector<int> marked;
                marked.swap(markedByBlock[b]);
                if (marked.empty() || marked.size() == blocks[b].size()) continue;

                for (int p : marked) {
                    int idx = loc[p];
                    int last = blocks[b].back();
                    blocks[b][idx] = last;
                    loc[last] = idx;
                    blocks[b].pop_back();
                }

                int z1 = newBlock();
                int z2 = newBlock();
                blocks[z1] = std::move(marked);
                blocks[z2] = std::move(blocks[b]);
                blocks[b].clear();

                parentBlock[z1] = parentBlock[z2] = b;
                depthBlock[z1] = depthBlock[z2] = depthBlock[b] + 1;
                splitAction[b] = act;

                for (int k = 0; k < (int)blocks[z1].size(); ++k) {
                    int p = blocks[z1][k];
                    stateBlock[p] = z1;
                    loc[p] = k;
                }
                for (int k = 0; k < (int)blocks[z2].size(); ++k) {
                    int p = blocks[z2][k];
                    stateBlock[p] = z2;
                    loc[p] = k;
                }

                bool wasInW = inW[b];
                inW[b] = 0;
                if (wasInW) {
                    enqueue(z1);
                    enqueue(z2);
                } else if (blocks[z1].size() <= blocks[z2].size()) {
                    enqueue(z1);
                } else {
                    enqueue(z2);
                }
            }
        }
    }

    classObs.assign(blockCount, -1);
    classRep.assign(blockCount, -1);
    classNext.assign(blockCount, array<int, 3>{-1, -1, -1});

    for (int b = 0; b < blockCount; ++b) {
        if (blocks[b].empty()) continue;
        int rep = blocks[b][0];
        classRep[b] = rep;
        classObs[b] = obs[rep];
        for (int a = 0; a < 3; ++a) {
            classNext[b][a] = stateBlock[nxt[a][rep]];
        }
    }

    vector<vector<int>> children(blockCount);
    vector<int> roots;
    for (int b = 0; b < blockCount; ++b) {
        if (parentBlock[b] >= 0) {
            children[parentBlock[b]].push_back(b);
        } else {
            roots.push_back(b);
        }
    }

    int LOG = 1;
    while ((1 << LOG) <= blockCount) ++LOG;
    upBlock.assign(LOG, vector<int>(blockCount));
    for (int b = 0; b < blockCount; ++b) {
        upBlock[0][b] = (parentBlock[b] >= 0 ? parentBlock[b] : b);
    }
    for (int k = 1; k < LOG; ++k) {
        for (int b = 0; b < blockCount; ++b) {
            upBlock[k][b] = upBlock[k - 1][upBlock[k - 1][b]];
        }
    }

    tinBlock.assign(blockCount, -1);
    vector<int> st;
    for (int i = (int)roots.size() - 1; i >= 0; --i) st.push_back(roots[i]);
    int timer = 0;
    while (!st.empty()) {
        int b = st.back();
        st.pop_back();
        tinBlock[b] = timer++;
        for (int i = (int)children[b].size() - 1; i >= 0; --i) {
            st.push_back(children[b][i]);
        }
    }

    clsMark.assign(blockCount, 0);
    clsFirst.assign(blockCount, -1);
    clsAmb.assign(blockCount, 0);
    clsStamp = 0;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> R >> C)) return 0;
    grid.resize(R);
    for (int i = 0; i < R; ++i) cin >> grid[i];

    int d;
    if (!(cin >> d) || d < 0) return 0;

    buildAutomaton();

    vector<int> belief;
    for (int s = 0; s < (int)obs.size(); ++s) {
        if (obs[s] == d) belief.push_back(s);
    }
    if (belief.empty()) return 0;

    vector<int> pending;
    int pendingIndex = 0;
    int pendingBaseClasses = 0;

    auto clearPending = [&]() {
        pending.clear();
        pendingIndex = 0;
        pendingBaseClasses = 0;
    };

    static const int rankAction[3] = {1, 2, 0};

    while (true) {
        vector<int> classes;
        int goal = analyzeBelief(belief, classes);

        if (goal == GOAL_YES) {
            int cell = belief[0] / 4;
            cout << "yes " << cellRow[cell] + 1 << ' ' << cellCol[cell] + 1 << '\n' << flush;
            return 0;
        }
        if (goal == GOAL_NO) {
            cout << "no\n" << flush;
            return 0;
        }

        int currentClassCount = (int)classes.size();
        int currentObs = obs[belief[0]];

        if (!pending.empty()) {
            if (pendingIndex >= (int)pending.size() ||
                currentClassCount != pendingBaseClasses) {
                clearPending();
            }
        }

        vector<int> setup = bestPairWord(classes);
        setup = shortenSetup(classes, setup);
        int setupCost = (int)setup.size();

        bool haveBest = false;
        int bestAction = -1;
        ActionEval best{false, INT_MAX, 0, 0, 0};

        for (int a = 0; a < 3; ++a) {
            if (a == 2 && currentObs == 0) continue;
            ActionEval cur = evaluateAction(belief, a, currentClassCount);
            if (!cur.progress) continue;

            bool better = !haveBest;
            if (haveBest) {
                if (cur.cost != best.cost) better = cur.cost < best.cost;
                else if (cur.maxClasses != best.maxClasses)
                    better = cur.maxClasses < best.maxClasses;
                else if (cur.maxStates != best.maxStates)
                    better = cur.maxStates < best.maxStates;
                else if (cur.goalGroups != best.goalGroups)
                    better = cur.goalGroups > best.goalGroups;
                else better = rankAction[a] < rankAction[bestAction];
            }

            if (better) {
                haveBest = true;
                bestAction = a;
                best = cur;
            }
        }

        int action = -1;

        if (!pending.empty()) {
            int remaining = (int)pending.size() - pendingIndex;

            if (haveBest && best.cost < remaining) {
                clearPending();
                action = bestAction;
            } else if (!setup.empty() && setupCost < remaining) {
                pending = std::move(setup);
                pendingIndex = 0;
                pendingBaseClasses = currentClassCount;
                action = pending[pendingIndex++];
            } else {
                action = pending[pendingIndex++];
            }
        } else {
            if (haveBest && (setup.empty() || best.cost <= setupCost)) {
                action = bestAction;
            } else {
                if (setup.empty()) setup.push_back(0);
                pending = std::move(setup);
                pendingIndex = 0;
                pendingBaseClasses = currentClassCount;
                action = pending[pendingIndex++];
            }
        }

        if (action == 2 && currentObs == 0) {
            action = 0;
            clearPending();
        }

        if (action == 0) {
            cout << "left\n" << flush;
        } else if (action == 1) {
            cout << "right\n" << flush;
        } else {
            cout << "step\n" << flush;
        }

        if (!(cin >> d) || d < 0) return 0;

        vector<int> nextBelief;
        nextBelief.reserve(belief.size());
        for (int s : belief) {
            int t = nxt[action][s];
            if (obs[t] == d) nextBelief.push_back(t);
        }
        if (nextBelief.empty()) return 0;
        belief.swap(nextBelief);
    }
}

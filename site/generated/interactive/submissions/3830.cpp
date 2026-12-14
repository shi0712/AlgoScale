#include <bits/stdc++.h>
using namespace std;

struct Node {
    int parent = -1;
    int depth = 0;
    int block = 0;
    int leafLabel = -1;
    vector<int> children;
};

struct ParsedTree {
    vector<int> parent;
    vector<int> depth;
    vector<int> color;
    vector<int> lastOfColor;
    int root = -1;
};

static int M;

static void terminate_now() {
    exit(0);
}

static int insertBall(int u, int x) {
    cout << "? 1 " << u << ' ' << x << '\n' << flush;
    int response;
    if (!(cin >> response)) terminate_now();
    if (response == -1) terminate_now();
    return response;
}

static void fillLeafUntilBlocked(int u, int x) {
    while (true) {
        int r = insertBall(u, x);
        if (r == 0) break;
    }
}

static vector<int> collectBalls() {
    cout << "? 2\n" << flush;
    int s;
    if (!(cin >> s)) terminate_now();
    if (s == -1) terminate_now();
    vector<int> result(s);
    for (int i = 0; i < s; ++i) {
        if (!(cin >> result[i])) terminate_now();
        if (result[i] == -1) terminate_now();
    }
    return result;
}

static ParsedTree parseUniqueSequence(const vector<int>& seqColor, int colorCount) {
    ParsedTree pt;
    int n = (int)seqColor.size();
    pt.parent.assign(n, -1);
    pt.depth.assign(n, 0);
    pt.color.assign(n, 0);
    pt.lastOfColor.assign(colorCount, -1);

    vector<int> st;
    st.reserve(n);

    for (int i = 0; i < n; ++i) {
        int c = seqColor[i];
        pt.color[i] = c;
        if (i == 0) {
            pt.root = i;
            pt.parent[i] = -1;
            pt.depth[i] = 0;
            st.push_back(i);
            pt.lastOfColor[c] = i;
            continue;
        }

        while (!st.empty() && pt.color[st.back()] > c) {
            st.pop_back();
        }

        if (st.empty()) {
            // Should never happen for a valid unique monotone colouring.
            terminate_now();
        }

        int p = st.back();
        pt.parent[i] = p;
        pt.depth[i] = pt.depth[p] + 1;
        st.push_back(i);
        pt.lastOfColor[c] = i;
    }

    return pt;
}

static int lcaDepthInParsed(const ParsedTree& pt, int a, int b) {
    while (pt.depth[a] > pt.depth[b]) a = pt.parent[a];
    while (pt.depth[b] > pt.depth[a]) b = pt.parent[b];
    while (a != b) {
        a = pt.parent[a];
        b = pt.parent[b];
    }
    return pt.depth[a];
}

static ParsedTree runUniqueLeafExperiment(const vector<int>& leaves) {
    int L = (int)leaves.size();
    for (int i = 0; i < L; ++i) {
        int value = L - 1 - i;
        fillLeafUntilBlocked(leaves[i], value);
    }

    vector<int> raw = collectBalls();
    vector<int> colors(raw.size());
    for (int i = 0; i < (int)raw.size(); ++i) {
        colors[i] = L - 1 - raw[i];
    }

    return parseUniqueSequence(colors, L);
}

static void outputAnswer(const vector<Node>& nodes,
                         const vector<int>& leafNode,
                         int N,
                         int rootNode) {
    int nodeCount = (int)nodes.size();

    vector<int> assigned(nodeCount, -1);
    for (int u = 0; u < M; ++u) {
        assigned[leafNode[u]] = u;
    }

    assigned[rootNode] = N - 1;

    int nextLabel = M;
    for (int i = 0; i < nodeCount; ++i) {
        if (assigned[i] == -1) {
            assigned[i] = nextLabel++;
        }
    }

    vector<int> nodeOfLabel(N, -1);
    for (int i = 0; i < nodeCount; ++i) {
        nodeOfLabel[assigned[i]] = i;
    }

    vector<int> answerParent(max(0, N - 1), -1);
    for (int label = 0; label <= N - 2; ++label) {
        int node = nodeOfLabel[label];
        int p = nodes[node].parent;
        answerParent[label] = assigned[p];
    }

    cout << "! " << N;
    for (int i = 0; i < N - 1; ++i) {
        cout << ' ' << answerParent[i];
    }
    cout << '\n' << flush;
}

static void solveBaseline() {
    vector<int> leaves(M);
    iota(leaves.begin(), leaves.end(), 0);

    ParsedTree pt = runUniqueLeafExperiment(leaves);
    int N = (int)pt.color.size();

    vector<Node> nodes(N);
    for (int i = 0; i < N; ++i) {
        nodes[i].parent = pt.parent[i];
        nodes[i].depth = pt.depth[i];
        nodes[i].block = 0;
        if (pt.parent[i] != -1) {
            nodes[pt.parent[i]].children.push_back(i);
        }
    }

    vector<int> leafNode(M, -1);
    for (int u = 0; u < M; ++u) {
        int node = pt.lastOfColor[u];
        leafNode[u] = node;
        nodes[node].leafLabel = u;
    }

    outputAnswer(nodes, leafNode, N, pt.root);
}

struct BlockTreeInfo {
    ParsedTree parsed;
    vector<int> marked;
    vector<int> owner;
    vector<vector<int>> localChildren;
    vector<int> subtreeWeight;
    vector<int> localLeafLabel;
};

struct GroupInfo {
    int depth = -1;
    int weight = 0;
    vector<int> roots;     // local nodes in dedicated block tree
    int repLeaf = -1;      // a global leaf label belonging to this group
    int parentGlobal = -1; // assigned global parent
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cin >> M;

    // For small M, the single-colour-per-leaf construction is cheaper and simpler.
    if (M <= 8) {
        solveBaseline();
        return 0;
    }

    int s = max(1, (int)llround(sqrt((double)M)));
    while ((s - 1) * (s - 1) >= M) --s;
    while (s * s < M) ++s;
    s = max(1, s);

    int Q = (M + s - 1) / s;

    // Coarse experiment: one colour per contiguous block of leaves.
    vector<int> globalC(M, 0);
    for (int u = 0; u < M; ++u) {
        int b = u / s;
        int value = Q - 1 - b;
        int cnt = 0;
        while (true) {
            int r = insertBall(u, value);
            if (r == 0) break;
            ++cnt;
        }
        globalC[u] = cnt;
    }

    vector<int> coarseRaw = collectBalls();
    int N = (int)coarseRaw.size();

    vector<int> coarseSeq(N);
    for (int i = 0; i < N; ++i) {
        coarseSeq[i] = Q - 1 - coarseRaw[i];
    }

    vector<Node> nodes;
    nodes.reserve(N);
    vector<int> leafNode(M, -1);

    auto buildBlockTreeInfo = [&](const vector<int>& blockLeaves) -> BlockTreeInfo {
        int L = (int)blockLeaves.size();
        for (int i = 0; i < L; ++i) {
            int value = L - 1 - i;
            fillLeafUntilBlocked(blockLeaves[i], value);
        }

        vector<int> raw = collectBalls();
        vector<int> colors(raw.size());
        for (int i = 0; i < (int)raw.size(); ++i) {
            colors[i] = L - 1 - raw[i];
        }

        BlockTreeInfo info;
        info.parsed = parseUniqueSequence(colors, L);
        int sz = (int)info.parsed.color.size();

        info.marked.assign(sz, 0);
        info.owner.assign(sz, -1);
        info.localChildren.assign(sz, {});
        info.subtreeWeight.assign(sz, 0);
        info.localLeafLabel.assign(sz, -1);

        for (int i = 0; i < sz; ++i) {
            int p = info.parsed.parent[i];
            if (p != -1) info.localChildren[p].push_back(i);
        }

        for (int idx = 0; idx < L; ++idx) {
            int localLeaf = info.parsed.lastOfColor[idx];
            info.localLeafLabel[localLeaf] = blockLeaves[idx];
        }

        for (int idx = 0; idx < L; ++idx) {
            int u = blockLeaves[idx];
            int c = globalC[u];
            int v = info.parsed.lastOfColor[idx];

            for (int k = 0; k < c; ++k) {
                if (v == -1) terminate_now();
                info.marked[v] = 1;
                info.owner[v] = idx;
                v = info.parsed.parent[v];
            }
        }

        function<int(int)> calcWeight = [&](int v) -> int {
            int w = info.marked[v] ? 1 : 0;
            for (int ch : info.localChildren[v]) {
                if (info.marked[ch]) {
                    w += calcWeight(ch);
                }
            }
            info.subtreeWeight[v] = w;
            return w;
        };

        calcWeight(info.parsed.root);
        return info;
    };

    // Reconstruct block 0 directly. Its induced tree is already the whole
    // union claimed by block 0 in the global tree.
    vector<int> block0Leaves;
    for (int u = 0; u < min(M, s); ++u) block0Leaves.push_back(u);

    BlockTreeInfo firstInfo = buildBlockTreeInfo(block0Leaves);
    int firstSize = (int)firstInfo.parsed.color.size();

    nodes.resize(firstSize);
    for (int i = 0; i < firstSize; ++i) {
        nodes[i].parent = firstInfo.parsed.parent[i];
        nodes[i].depth = firstInfo.parsed.depth[i];
        nodes[i].block = 0;
        nodes[i].leafLabel = firstInfo.localLeafLabel[i];
        if (nodes[i].parent != -1) {
            nodes[nodes[i].parent].children.push_back(i);
        }
    }

    for (int i = 0; i < firstSize; ++i) {
        if (nodes[i].leafLabel != -1) {
            leafNode[nodes[i].leafLabel] = i;
        }
    }

    int rootGlobal = 0;

    // Process remaining blocks incrementally.
    for (int b = 1; b < Q; ++b) {
        vector<int> blockLeaves;
        int start = b * s;
        int finish = min(M, start + s);
        for (int u = start; u < finish; ++u) blockLeaves.push_back(u);

        BlockTreeInfo info = buildBlockTreeInfo(blockLeaves);
        int localN = (int)info.parsed.color.size();

        // Build the forest roots (marked vertices whose parent is unmarked).
        vector<int> roots;
        for (int v = 0; v < localN; ++v) {
            if (!info.marked[v]) continue;
            int p = info.parsed.parent[v];
            if (p == -1 || !info.marked[p]) {
                roots.push_back(v);
            }
        }

        // Group roots sharing the same unmarked induced-tree parent.
        map<int, vector<int>> groupedRoots;
        for (int r : roots) {
            int p = info.parsed.parent[r];
            groupedRoots[p].push_back(r);
        }

        vector<GroupInfo> groups;
        groups.reserve(groupedRoots.size());

        for (auto& entry : groupedRoots) {
            int localParent = entry.first;
            if (localParent == -1) terminate_now();

            GroupInfo g;
            g.depth = info.parsed.depth[localParent];
            g.roots = entry.second;

            for (int r : g.roots) {
                g.weight += info.subtreeWeight[r];
            }

            int ownerIdx = info.owner[g.roots[0]];
            g.repLeaf = blockLeaves[ownerIdx];
            groups.push_back(std::move(g));
        }

        int prevNodeCount = (int)nodes.size();

        // Compute subtree sizes and a descendant processed leaf for T_{b-1}.
        vector<int> subtreeSize(prevNodeCount, 0);
        vector<int> descLeaf(prevNodeCount, -1);

        function<void(int)> calcGlobal = [&](int v) {
            int total = 1;
            int leaf = nodes[v].leafLabel;
            for (int ch : nodes[v].children) {
                if (ch >= prevNodeCount) continue;
                calcGlobal(ch);
                total += subtreeSize[ch];
                if (leaf == -1) leaf = descLeaf[ch];
            }
            subtreeSize[v] = total;
            descLeaf[v] = leaf;
        };
        calcGlobal(rootGlobal);

        // Prepare the filtered observed sequence for blocks <= b.
        vector<int> E;
        vector<int> W;
        E.reserve(prevNodeCount);
        W.reserve(prevNodeCount);

        for (int token : coarseSeq) {
            if (token > b) continue;
            if (token < b) {
                E.push_back(token);
                W.push_back(0);
            } else {
                if (W.empty()) terminate_now();
                ++W.back();
            }
        }

        bool alignmentOK = ((int)E.size() == prevNodeCount);

        vector<int> observedPos(prevNodeCount, -1);
        vector<int> posToNode(prevNodeCount, -1);

        unordered_set<long long> allowedKeys;
        allowedKeys.reserve(groups.size() * 2 + 1);
        auto makeKey = [](int depth, int weight) -> long long {
            return (long long)depth * 100000LL + weight;
        };
        for (const auto& g : groups) {
            allowedKeys.insert(makeKey(g.depth, g.weight));
        }

        long long attempts = 0;
        const long long ATTEMPT_LIMIT = 2000000;

        function<bool(int, int)> matchPerm;
        function<bool(int, int)> matchSubtree;

        matchSubtree = [&](int v, int pos) -> bool {
            if (!alignmentOK) return false;
            if (++attempts > ATTEMPT_LIMIT) {
                alignmentOK = false;
                return false;
            }
            if (pos < 0 || pos >= prevNodeCount) return false;
            if (E[pos] != nodes[v].block) return false;

            if (W[pos] > 0) {
                long long key = makeKey(nodes[v].depth, W[pos]);
                if (!allowedKeys.count(key)) return false;
            }

            observedPos[v] = pos;
            posToNode[pos] = v;

            vector<int> children;
            children.reserve(nodes[v].children.size());
            for (int ch : nodes[v].children) {
                if (ch < prevNodeCount) children.push_back(ch);
            }

            sort(children.begin(), children.end(), [&](int a, int c) {
                return nodes[a].block > nodes[c].block;
            });

            int cur = pos + 1;
            int idx = 0;
            while (idx < (int)children.size()) {
                int j = idx;
                int blk = nodes[children[idx]].block;
                while (j < (int)children.size() && nodes[children[j]].block == blk) ++j;

                vector<int> group(children.begin() + idx, children.begin() + j);

                if (group.size() == 1) {
                    int ch = group[0];
                    if (!matchSubtree(ch, cur)) return false;
                    cur += subtreeSize[ch];
                } else {
                    int gsz = (int)group.size();
                    uint64_t fullMask = (1ULL << gsz) - 1;

                    matchPerm = [&](int mask, int position) -> bool {
                        if ((uint64_t)mask == fullMask) return true;
                        if (++attempts > ATTEMPT_LIMIT) {
                            alignmentOK = false;
                            return false;
                        }

                        for (int i = 0; i < gsz; ++i) {
                            if (mask & (1 << i)) continue;
                            int ch = group[i];
                            if (position + subtreeSize[ch] > prevNodeCount) continue;
                            if (E[position] != nodes[ch].block) continue;
                            if (W[position] > 0 &&
                                !allowedKeys.count(makeKey(nodes[ch].depth, W[position]))) {
                                continue;
                            }

                            if (matchSubtree(ch, position)) {
                                if (matchPerm(mask | (1 << i),
                                              position + subtreeSize[ch])) {
                                    return true;
                                }
                            }
                        }
                        return false;
                    };

                    if (!matchPerm(0, cur)) return false;
                    int sumSizes = 0;
                    for (int ch : group) sumSizes += subtreeSize[ch];
                    cur += sumSizes;
                }

                idx = j;
            }

            return cur == pos + subtreeSize[v];
        };

        if (alignmentOK) {
            alignmentOK = matchSubtree(rootGlobal, 0);
        }

        // Check that the observed runs and groups have matching multisets.
        if (alignmentOK) {
            map<long long, int> needCount;
            map<long long, int> gotCount;

            for (const auto& g : groups) {
                ++needCount[makeKey(g.depth, g.weight)];
            }

            for (int p = 0; p < prevNodeCount; ++p) {
                if (W[p] == 0) continue;
                int v = posToNode[p];
                if (v == -1) {
                    alignmentOK = false;
                    break;
                }
                ++gotCount[makeKey(nodes[v].depth, W[p])];
            }

            if (needCount != gotCount) alignmentOK = false;
        }

        bool needVerification = false;

        if (alignmentOK) {
            map<long long, vector<int>> groupsByKey;
            for (int i = 0; i < (int)groups.size(); ++i) {
                groupsByKey[makeKey(groups[i].depth, groups[i].weight)].push_back(i);
            }

            for (int p = 0; p < prevNodeCount; ++p) {
                if (W[p] == 0) continue;
                int v = posToNode[p];
                long long key = makeKey(nodes[v].depth, W[p]);
                auto it = groupsByKey.find(key);
                if (it == groupsByKey.end() || it->second.empty()) {
                    alignmentOK = false;
                    break;
                }
                int gi = it->second.back();
                it->second.pop_back();
                groups[gi].parentGlobal = v;
            }

            if (alignmentOK) {
                for (auto& kv : groupsByKey) {
                    if (!kv.second.empty()) {
                        alignmentOK = false;
                        break;
                    }
                }
            }

            // Duplicate (depth, weight) groups can be assigned in either order,
            // so their labels may need verification.
            if (alignmentOK) {
                map<long long, int> cnt;
                for (const auto& g : groups) {
                    if (++cnt[makeKey(g.depth, g.weight)] > 1) {
                        needVerification = true;
                    }
                }
            }

            // Detect ambiguous permutations of equal-colour sibling subtrees
            // that contain non-zero attachment runs.
            if (alignmentOK && !needVerification) {
                vector<int> prefixPositive(prevNodeCount + 1, 0);
                for (int i = 0; i < prevNodeCount; ++i) {
                    prefixPositive[i + 1] = prefixPositive[i] + (W[i] > 0 ? 1 : 0);
                }

                for (int v = 0; v < prevNodeCount && !needVerification; ++v) {
                    vector<int> children;
                    for (int ch : nodes[v].children) {
                        if (ch < prevNodeCount) children.push_back(ch);
                    }
                    sort(children.begin(), children.end(), [&](int a, int c) {
                        if (nodes[a].block != nodes[c].block)
                            return nodes[a].block < nodes[c].block;
                        return observedPos[a] < observedPos[c];
                    });

                    int i = 0;
                    while (i < (int)children.size() && !needVerification) {
                        int j = i;
                        int blk = nodes[children[i]].block;
                        while (j < (int)children.size() &&
                               nodes[children[j]].block == blk) {
                            ++j;
                        }

                        for (int a = i; a < j && !needVerification; ++a) {
                            for (int c = a + 1; c < j; ++c) {
                                int ca = children[a];
                                int cc = children[c];
                                if (subtreeSize[ca] != subtreeSize[cc]) continue;
                                int pa = observedPos[ca];
                                int pc = observedPos[cc];
                                if (pa < 0 || pc < 0) continue;
                                int len = subtreeSize[ca];
                                if (pa + len > prevNodeCount ||
                                    pc + len > prevNodeCount) continue;
                                if (prefixPositive[pa + len] == prefixPositive[pa]) {
                                    continue;
                                }

                                bool equal = true;
                                for (int k = 0; k < len; ++k) {
                                    if (E[pa + k] != E[pc + k] ||
                                        W[pa + k] != W[pc + k]) {
                                        equal = false;
                                        break;
                                    }
                                }
                                if (equal) {
                                    needVerification = true;
                                    break;
                                }
                            }
                        }

                        i = j;
                    }
                }
            }
        }

        auto verifyCurrentAssignments = [&]() -> bool {
            if (!alignmentOK) return false;

            vector<int> experimentLeaves;
            unordered_map<int, int> parentLeafPos;
            unordered_map<int, int> leafToTemporaryPos;

            auto addLeaf = [&](int leaf) -> int {
                auto it = leafToTemporaryPos.find(leaf);
                if (it != leafToTemporaryPos.end()) return it->second;
                int pos = (int)experimentLeaves.size();
                experimentLeaves.push_back(leaf);
                leafToTemporaryPos[leaf] = pos;
                return pos;
            };

            for (const auto& g : groups) {
                if (g.parentGlobal < 0) return false;
                int leaf = descLeaf[g.parentGlobal];
                if (leaf < 0) return false;
                int pos = addLeaf(leaf);
                parentLeafPos[g.parentGlobal] = pos;
            }

            unordered_map<int, int> groupTemporaryPos;
            for (int i = 0; i < (int)groups.size(); ++i) {
                int pos = addLeaf(groups[i].repLeaf);
                groupTemporaryPos[i] = pos;
            }

            if (experimentLeaves.empty()) return true;

            ParsedTree pt = runUniqueLeafExperiment(experimentLeaves);

            for (int i = 0; i < (int)groups.size(); ++i) {
                int repPos = parentLeafPos[groups[i].parentGlobal];
                int targetPos = groupTemporaryPos[i];
                int nodeA = pt.lastOfColor[repPos];
                int nodeB = pt.lastOfColor[targetPos];
                int d = lcaDepthInParsed(pt, nodeA, nodeB);
                if (d != groups[i].depth) return false;
            }
            return true;
        };

        if (alignmentOK && needVerification) {
            if (!verifyCurrentAssignments()) {
                alignmentOK = false;
            }
        }

        // Exact fallback: scan all candidate vertices at each required depth.
        if (!alignmentOK) {
            for (auto& g : groups) g.parentGlobal = -1;

            map<int, vector<int>> pendingByDepth;
            for (int i = 0; i < (int)groups.size(); ++i) {
                pendingByDepth[groups[i].depth].push_back(i);
            }

            for (auto& depthEntry : pendingByDepth) {
                int D = depthEntry.first;
                vector<int> pending = depthEntry.second;

                vector<int> candidates;
                for (int v = 0; v < prevNodeCount; ++v) {
                    if (nodes[v].depth == D) candidates.push_back(v);
                }

                int batchSize = max(1, s);
                for (int base = 0; base < (int)candidates.size() && !pending.empty();
                     base += batchSize) {
                    int end = min((int)candidates.size(), base + batchSize);

                    vector<int> experimentLeaves;
                    unordered_map<int, int> leafPos;
                    vector<pair<int, int>> batchCandidatePos;
                    batchCandidatePos.reserve(end - base);

                    auto addLeaf = [&](int leaf) -> int {
                        auto it = leafPos.find(leaf);
                        if (it != leafPos.end()) return it->second;
                        int pos = (int)experimentLeaves.size();
                        experimentLeaves.push_back(leaf);
                        leafPos[leaf] = pos;
                        return pos;
                    };

                    for (int k = base; k < end; ++k) {
                        int v = candidates[k];
                        int leaf = descLeaf[v];
                        if (leaf < 0) continue;
                        int pos = addLeaf(leaf);
                        batchCandidatePos.push_back({v, pos});
                    }

                    unordered_map<int, int> groupTargetPos;
                    for (int gi : pending) {
                        int pos = addLeaf(groups[gi].repLeaf);
                        groupTargetPos[gi] = pos;
                    }

                    if (experimentLeaves.empty()) continue;
                    ParsedTree pt = runUniqueLeafExperiment(experimentLeaves);

                    vector<int> stillPending;
                    for (int gi : pending) {
                        int targetPos = groupTargetPos[gi];
                        int targetNode = pt.lastOfColor[targetPos];
                        int foundCandidate = -1;

                        for (auto [v, repPos] : batchCandidatePos) {
                            int repNode = pt.lastOfColor[repPos];
                            if (lcaDepthInParsed(pt, targetNode, repNode) == D) {
                                foundCandidate = v;
                                break;
                            }
                        }

                        if (foundCandidate != -1) {
                            groups[gi].parentGlobal = foundCandidate;
                        } else {
                            stillPending.push_back(gi);
                        }
                    }
                    pending.swap(stillPending);
                }

                if (!pending.empty()) {
                    // Valid instances always resolve; this is only a safeguard.
                    terminate_now();
                }
            }
        }

        // Attach all marked vertices of this block to T_{b-1}.
        function<int(int, int)> addMarkedSubtree = [&](int localNode, int parentGlobal) -> int {
            int gid = (int)nodes.size();
            nodes.push_back(Node{});

            nodes[gid].parent = parentGlobal;
            nodes[gid].depth = info.parsed.depth[localNode];
            nodes[gid].block = b;
            nodes[gid].leafLabel = info.localLeafLabel[localNode];

            nodes[parentGlobal].children.push_back(gid);

            if (nodes[gid].leafLabel != -1) {
                leafNode[nodes[gid].leafLabel] = gid;
            }

            for (int ch : info.localChildren[localNode]) {
                if (info.marked[ch]) {
                    addMarkedSubtree(ch, gid);
                }
            }

            return gid;
        };

        for (const auto& g : groups) {
            if (g.parentGlobal < 0) terminate_now();
            for (int r : g.roots) {
                addMarkedSubtree(r, g.parentGlobal);
            }
        }
    }

    if ((int)nodes.size() != N) {
        terminate_now();
    }

    outputAnswer(nodes, leafNode, N, rootGlobal);
    return 0;
}

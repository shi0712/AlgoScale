#include <bits/stdc++.h>
using namespace std;

struct TreeNode {
    int queryA = -1, queryB = -1; // labels in [0,k+1], -1 for leaf
    int left = -1, right = -1;    // left: a[queryA] < a[queryB], right: >
    int state = -1;               // leaf: base-3 encoded e[0..k-1]
};

struct BlockSolver {
    int k;
    int statesCount;
    vector<int> ecode;                // state index -> same index
    vector<pair<int,int>> queries;    // label pairs
    vector<vector<int>> outcomes;     // outcomes[state][q] = 1 if a[u]<a[v]
    vector<TreeNode> nodes;
    int root = -1;
    unordered_map<unsigned long long, pair<int,int>> memo; // (mask,rem)->(cost,node/choice)

    explicit BlockSolver(int k_) : k(k_) {
        statesCount = 1;
        for (int i = 0; i < k; ++i) statesCount *= 3;
        int L = k + 2;
        for (int i = 0; i < L; ++i)
            for (int j = i + 1; j < L; ++j) {
                if (i == k && j == k + 1) continue; // B1 < B2 is known
                queries.push_back({i, j});
            }
        int Q = (int)queries.size();
        outcomes.assign(statesCount, vector<int>(Q, 0));
        for (int idx = 0; idx < statesCount; ++idx) {
            int tmp = idx;
            vector<int> e(k);
            for (int i = 0; i < k; ++i) { e[i] = tmp % 3; tmp /= 3; }
            vector<int> lst;
            lst.push_back(k);     // B1
            lst.push_back(k + 1); // B2
            for (int i = k - 1; i >= 0; --i)
                lst.insert(lst.begin() + e[i], i);
            vector<int> pos(L);
            for (int t = 0; t < L; ++t) pos[lst[t]] = t;
            for (int qi = 0; qi < Q; ++qi) {
                auto [u, v] = queries[qi];
                outcomes[idx][qi] = (pos[u] < pos[v]);
            }
        }
        int maxDepth = (5 * k + 2) / 3; // ceil(5k/3)
        auto res = buildDP((uint64_t(1) << statesCount) - 1, maxDepth);
        root = res.second;
    }

    unsigned long long key(uint64_t mask, int rem) const {
        return (mask << 4) ^ (unsigned long long)rem;
    }

    // returns {total query count summed over states, node index}
    pair<int,int> buildDP(uint64_t mask, int rem) {
        int cnt = __builtin_popcountll(mask);
        if (cnt <= 1) {
            int idx = __builtin_ctzll(mask);
            nodes.push_back(TreeNode());
            int id = (int)nodes.size() - 1;
            nodes[id].state = idx;
            return {0, id};
        }
        if (rem <= 0) return {1000000000, -1};
        auto kk = key(mask, rem);
        auto it = memo.find(kk);
        if (it != memo.end()) return it->second;

        int bestCost = 1000000000;
        int bestNode = -1;
        // Temporarily store best query, then build child nodes only for the best query
        // to avoid creating lots of dead nodes in the vector.
        int bestQi = -1;
        int bestLeftCnt = 0, bestRightCnt = 0;
        uint64_t bestLeftMask = 0, bestRightMask = 0;

        for (int qi = 0; qi < (int)queries.size(); ++qi) {
            uint64_t lm = 0, rm = 0;
            // build masks for this query on the fly
            // outcomes can be scanned over set bits
            uint64_t mm = mask;
            while (mm) {
                int s = __builtin_ctzll(mm);
                mm &= mm - 1;
                if (outcomes[s][qi]) lm |= (uint64_t(1) << s);
                else rm |= (uint64_t(1) << s);
            }
            if (!lm || !rm) continue;
            auto a = buildDP(lm, rem - 1);
            auto b = buildDP(rm, rem - 1);
            if (a.first >= 1000000000 || b.first >= 1000000000) continue;
            int cost = a.first + b.first + cnt;
            if (cost < bestCost) {
                bestCost = cost;
                bestQi = qi;
                bestLeftMask = lm;
                bestRightMask = rm;
                bestLeftCnt = __builtin_popcountll(lm);
                bestRightCnt = __builtin_popcountll(rm);
            }
        }
        if (bestQi < 0) {
            auto z = make_pair(1000000000, -1);
            memo[kk] = z;
            return z;
        }
        auto Lres = buildDP(bestLeftMask, rem - 1);
        auto Rres = buildDP(bestRightMask, rem - 1);
        nodes.push_back(TreeNode());
        int id = (int)nodes.size() - 1;
        nodes[id].queryA = queries[bestQi].first;
        nodes[id].queryB = queries[bestQi].second;
        nodes[id].left = Lres.second;
        nodes[id].right = Rres.second;
        auto ans = make_pair(bestCost, id);
        memo[kk] = ans;
        return ans;
    }

    int solveBlock(int L, int kGlobal, const function<int(int)>& labelToPos,
                   const function<pair<char,char>(int,int)>& ask) {
        // L is zero-based global position of label 0; kGlobal == this->k
        (void)kGlobal;
        int node = root;
        while (nodes[node].queryA != -1) {
            int u = nodes[node].queryA, v = nodes[node].queryB;
            int pu = labelToPos(u), pv = labelToPos(v);
            auto ans = ask(pu, pv);
            if (ans.first == '<') node = nodes[node].left;
            else if (ans.first == '>') node = nodes[node].right;
            else return -1;
        }
        return nodes[node].state;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;
    if (n == 1) {
        cout << "! 1\n" << flush;
        return 0;
    }

    auto ask = [&](int p, int q) -> char {
        cout << "? " << p + 1 << ' ' << q + 1 << '\n' << flush;
        string s;
        if (!(cin >> s) || s.empty()) return '\0';
        char c = s[0];
        if (c == '<' || c == '>') return c;
        return '\0';
    };

    vector<BlockSolver*> solvers(4, nullptr);
    for (int k = 1; k <= 3; ++k) solvers[k] = new BlockSolver(k);

    vector<int> e(n, 0);
    int B1, B2;
    {
        int p = n - 2, q = n - 1;
        char c = ask(p, q);
        if (c == '\0') return 0;
        if (c == '<') {
            e[p] = 0;
            B1 = p; B2 = q;
        } else {
            e[p] = 1;
            B1 = q; B2 = p;
        }
        e[q] = 0;
    }

    int R = n - 3;
    while (R >= 0) {
        int k = min(3, R + 1);
        int L = R - k + 1;
        auto labelToPos = [&](int label) -> int {
            if (label < k) return L + label;
            if (label == k) return B1;
            return B2;
        };
        BlockSolver* bs = solvers[k];
        int node = bs->root;
        while (bs->nodes[node].queryA != -1) {
            int u = bs->nodes[node].queryA;
            int v = bs->nodes[node].queryB;
            int pu = labelToPos(u);
            int pv = labelToPos(v);
            char c = ask(pu, pv);
            if (c == '\0') return 0;
            if (c == '<') node = bs->nodes[node].left;
            else node = bs->nodes[node].right;
        }
        int code = bs->nodes[node].state;
        int tmp = code;
        vector<int> ev(k);
        for (int i = 0; i < k; ++i) {
            ev[i] = tmp % 3;
            tmp /= 3;
            e[L + i] = ev[i];
        }
        // Update the two smallest positions of the combined suffix.
        vector<int> lst;
        lst.push_back(k);
        lst.push_back(k + 1);
        for (int i = k - 1; i >= 0; --i) {
            lst.insert(lst.begin() + ev[i], i);
        }
        int oldB1 = B1, oldB2 = B2;
        auto labelToPos2 = [&](int label) -> int {
            if (label < k) return L + label;
            if (label == k) return oldB1;
            return oldB2;
        };
        int newB1 = labelToPos2(lst[0]);
        int newB2 = labelToPos2(lst[1]);
        B1 = newB1;
        B2 = newB2;
        R = L - 1;
    }

    // Reconstruct the actual permutation from the inversion vector e.
    // e[i] = number of smaller values to the right of i.
    vector<int> a(n);
    vector<int> buf;
    buf.reserve(4);
    int nxt = 1;
    for (int i = 0; i < n; ++i) {
        while ((int)buf.size() < min(3, n - i) && nxt <= n) {
            buf.push_back(nxt++);
        }
        int idx = e[i];
        if (idx < 0 || idx >= (int)buf.size()) return 0;
        a[i] = buf[idx];
        buf.erase(buf.begin() + idx);
    }

    cout << '!';
    for (int i = 0; i < n; ++i) cout << ' ' << a[i];
    cout << '\n' << flush;
    return 0;
}

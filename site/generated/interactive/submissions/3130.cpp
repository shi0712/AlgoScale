#include <bits/stdc++.h>
using namespace std;

using Mask = vector<uint64_t>;

struct MaskHash {
    size_t operator()(const Mask& m) const noexcept {
        uint64_t h = 0x9e3779b97f4a7c15ULL;
        for (uint64_t x : m) {
            x += 0x9e3779b97f4a7c15ULL;
            h ^= x + (h << 6) + (h >> 2);
        }
        return static_cast<size_t>(h);
    }
};

struct Node {
    int q = -1;
    int child[2] = {-1, -1};
    int leaf = -1;
};

struct BlockTree {
    int b = 0;
    int root = -1;
    vector<pair<int, int>> pairs;
    vector<array<int, 3>> top;
    vector<Node> nodes;
    vector<int> cost;
};

static int ceil_log2(int x) {
    int r = 0;
    long long p = 1;
    while (p < x) {
        p <<= 1;
        ++r;
    }
    return r;
}

static int count_mask(const Mask& m) {
    int r = 0;
    for (uint64_t x : m) r += __builtin_popcountll(x);
    return r;
}

static int first_state(const Mask& m) {
    for (int i = 0; i < (int)m.size(); ++i) {
        if (m[i]) return i * 64 + __builtin_ctzll(m[i]);
    }
    return -1;
}

struct Builder {
    int words;
    int Q;
    const vector<unsigned char>& cmp;
    vector<Node>& nodes;
    vector<int>& cost;
    vector<long double>& expected;
    bool exact;
    unordered_map<Mask, int, MaskHash> memo;

    struct Cand {
        int q;
        int c0, c1;
        Mask m0, m1;
    };

    Builder(int words_, int q_, const vector<unsigned char>& cmp_,
            vector<Node>& nodes_, vector<int>& cost_,
            vector<long double>& expected_, bool exact_)
        : words(words_), Q(q_), cmp(cmp_), nodes(nodes_), cost(cost_),
          expected(expected_), exact(exact_) {}

    int build(const Mask& mask) {
        auto it = memo.find(mask);
        if (it != memo.end()) return it->second;

        if (count_mask(mask) == 1) {
            Node nd;
            nd.leaf = first_state(mask);
            nodes.push_back(nd);
            cost.push_back(0);
            expected.push_back(0);
            int idx = (int)nodes.size() - 1;
            memo.emplace(mask, idx);
            return idx;
        }

        vector<Cand> cands;
        for (int q = 0; q < Q; ++q) {
            Mask m0(words, 0), m1(words, 0);
            for (int wi = 0; wi < words; ++wi) {
                uint64_t z = mask[wi];
                while (z) {
                    int bit = __builtin_ctzll(z);
                    int s = wi * 64 + bit;
                    if (cmp[(size_t)s * Q + q]) {
                        m1[wi] |= (uint64_t(1) << bit);
                    } else {
                        m0[wi] |= (uint64_t(1) << bit);
                    }
                    z &= z - 1;
                }
            }
            int c0 = count_mask(m0);
            int c1 = count_mask(m1);
            if (c0 == 0 || c1 == 0) continue;
            cands.push_back({q, c0, c1, std::move(m0), std::move(m1)});
        }

        sort(cands.begin(), cands.end(), [](const Cand& a, const Cand& b) {
            int ma = max(a.c0, a.c1);
            int mb = max(b.c0, b.c1);
            if (ma != mb) return ma < mb;
            int da = abs(a.c0 - a.c1);
            int db = abs(b.c0 - b.c1);
            if (da != db) return da < db;
            return a.q < b.q;
        });

        int bestQ = -1, bestA = -1, bestB = -1;
        int bestW = INT_MAX;
        long double bestE = 1e100L;
        int total = count_mask(mask);

        if (!exact) {
            if (!cands.empty()) {
                const Cand& c = cands[0];
                bestQ = c.q;
                bestA = build(c.m0);
                bestB = build(c.m1);
                bestW = 1 + max(cost[bestA], cost[bestB]);
                bestE = 1.0L +
                        ((long double)c.c0 * expected[bestA] +
                         (long double)c.c1 * expected[bestB]) / total;
            }
        } else {
            for (const Cand& c : cands) {
                int lb = 1 + max(ceil_log2(c.c0), ceil_log2(c.c1));
                if (lb > bestW) continue;
                int a = build(c.m0);
                int b = build(c.m1);
                int w = 1 + max(cost[a], cost[b]);
                long double e = 1.0L +
                                ((long double)c.c0 * expected[a] +
                                 (long double)c.c1 * expected[b]) / total;
                if (w < bestW || (w == bestW && e < bestE)) {
                    bestW = w;
                    bestE = e;
                    bestQ = c.q;
                    bestA = a;
                    bestB = b;
                }
            }
        }

        Node nd;
        int idx;
        if (bestQ < 0) {
            nd.leaf = first_state(mask);
            nodes.push_back(nd);
            cost.push_back(0);
            expected.push_back(0);
            idx = (int)nodes.size() - 1;
        } else {
            nd.q = bestQ;
            nd.child[0] = bestA;
            nd.child[1] = bestB;
            nodes.push_back(nd);
            cost.push_back(bestW);
            expected.push_back(bestE);
            idx = (int)nodes.size() - 1;
        }
        memo.emplace(mask, idx);
        return idx;
    }
};

static BlockTree make_tree(int B) {
    int states = 1;
    for (int i = 0; i < B; ++i) states *= 3;

    int K = B + 3;
    vector<pair<int, int>> pairs;
    for (int u = 0; u < K; ++u) {
        for (int v = u + 1; v < K; ++v) {
            pairs.push_back({u, v});
        }
    }
    int Q = (int)pairs.size();

    vector<unsigned char> cmp((size_t)states * Q);
    vector<array<int, 3>> top(states);

    for (int s = 0; s < states; ++s) {
        vector<int> ord = {0, 1, 2};
        int x = s;
        for (int k = 0; k < B; ++k) {
            int r = x % 3;
            x /= 3;
            ord.insert(ord.begin() + r, 3 + k);
        }
        top[s] = {ord[0], ord[1], ord[2]};

        vector<int> pos(K);
        for (int i = 0; i < K; ++i) pos[ord[i]] = i;
        for (int q = 0; q < Q; ++q) {
            int u = pairs[q].first;
            int v = pairs[q].second;
            cmp[(size_t)s * Q + q] = (pos[u] < pos[v] ? 0 : 1);
        }
    }

    int words = (states + 63) / 64;
    Mask full(words, 0);
    for (int s = 0; s < states; ++s) {
        full[s >> 6] |= (uint64_t(1) << (s & 63));
    }

    vector<Node> nodes;
    vector<int> cost;
    vector<long double> expected;
    nodes.reserve((size_t)states * 2 + 10);
    cost.reserve((size_t)states * 2 + 10);
    expected.reserve((size_t)states * 2 + 10);

    Builder builder(words, Q, cmp, nodes, cost, expected, B <= 6);
    builder.memo.reserve((size_t)states * 4 + 10);
    int root = builder.build(full);

    BlockTree t;
    t.b = B;
    t.root = root;
    t.pairs = std::move(pairs);
    t.top = std::move(top);
    t.nodes = std::move(nodes);
    t.cost = std::move(cost);
    return t;
}

static bool ask(int i, int j) {
    cout << "? " << i << ' ' << j << '\n' << flush;
    string s;
    if (!(cin >> s)) exit(0);
    if (s == "<") return true;
    if (s == ">") return false;
    exit(0);
    return false;
}

static vector<int> sort3(int x, int y, int z) {
    bool xy = ask(x, y);
    bool yz = ask(y, z);
    if (xy && yz) return {x, y, z};
    if (!xy && !yz) return {z, y, x};
    bool xz = ask(x, z);
    if (xy) {
        if (xz) return {x, z, y};
        return {z, x, y};
    }
    if (xz) return {y, x, z};
    return {y, z, x};
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    if (n == 1) {
        cout << "! 1\n" << flush;
        return 0;
    }

    if (n == 2) {
        vector<int> ord = ask(1, 2) ? vector<int>{1, 2} : vector<int>{2, 1};
        cout << "! " << ord[0] << ' ' << ord[1] << '\n' << flush;
        return 0;
    }

    const int MAXB = 8;
    int m = n - 3;
    int maxB = min(MAXB, m);

    vector<BlockTree> trees(maxB + 1);
    for (int b = 1; b <= maxB; ++b) {
        trees[b] = make_tree(b);
    }

    vector<int> dp(m + 1, 1000000000);
    vector<int> choice(m + 1, -1);
    dp[0] = 0;
    for (int len = 1; len <= m; ++len) {
        for (int b = 1; b <= min(maxB, len); ++b) {
            int c = trees[b].cost[trees[b].root];
            if (dp[len - b] + c < dp[len]) {
                dp[len] = dp[len - b] + c;
                choice[len] = b;
            }
        }
    }

    vector<pair<int, int>> blocks;
    for (int len = m; len > 0;) {
        int b = choice[len];
        blocks.push_back({len - b + 1, len});
        len -= b;
    }

    vector<int> last = sort3(n - 2, n - 1, n);
    vector<int> top = last;
    vector<int> rank(n + 1, -1);

    for (auto [L, R] : blocks) {
        int b = R - L + 1;
        const BlockTree& tr = trees[b];

        vector<int> actual(b + 3);
        for (int j = 0; j < 3; ++j) actual[j] = top[j];
        for (int k = 0; k < b; ++k) actual[3 + k] = R - k;

        int node = tr.root;
        while (tr.nodes[node].leaf < 0) {
            auto [u, v] = tr.pairs[tr.nodes[node].q];
            bool less = ask(actual[u], actual[v]);
            node = tr.nodes[node].child[less ? 0 : 1];
        }

        int state = tr.nodes[node].leaf;
        int tmp = state;
        for (int k = 0; k < b; ++k) {
            rank[R - k] = tmp % 3;
            tmp /= 3;
        }

        for (int j = 0; j < 3; ++j) {
            top[j] = actual[tr.top[state][j]];
        }
    }

    set<int> remaining;
    for (int v = 1; v <= n; ++v) remaining.insert(v);

    vector<int> answer(n + 1);
    for (int i = 1; i <= n - 3; ++i) {
        auto it = remaining.begin();
        vector<int> cand(3);
        for (int k = 0; k < 3; ++k, ++it) cand[k] = *it;
        answer[i] = cand[rank[i]];
        remaining.erase(answer[i]);
    }

    vector<int> vals(remaining.begin(), remaining.end());
    for (int j = 0; j < 3; ++j) {
        answer[last[j]] = vals[j];
    }

    cout << "!";
    for (int i = 1; i <= n; ++i) cout << ' ' << answer[i];
    cout << '\n' << flush;
    return 0;
}

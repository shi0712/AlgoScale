#include <bits/stdc++.h>
using namespace std;

static constexpr uint32_t LEAF = 1u << 26;
static constexpr uint32_t CODE_MASK = (1u << 27) - 1;
static constexpr int MAX_BLOCK = 23;
static constexpr long long DYNAMIC_LIMIT = 2000000;

struct Node {
    uint32_t mask;
    uint32_t start;
    uint32_t cnt;
};

struct Tree {
    vector<Node> nodes;
    vector<uint32_t> edges;
    uint32_t root = 0;
};

struct Builder {
    vector<uint32_t>& a;
    vector<uint32_t>& tmp;
    int m;
    Tree tree;
    uint64_t state;

    Builder(vector<uint32_t>& values, vector<uint32_t>& scratch, int bits)
        : a(values), tmp(scratch), m(bits), state(0x9E3779B97F4A7C15ULL) {
        tree.nodes.reserve(a.size() / 3 + 1);
        tree.edges.reserve(a.size() * 3 / 2 + 1);
    }

    uint32_t rnd() {
        state ^= state << 7;
        state ^= state >> 9;
        state ^= state << 8;
        return static_cast<uint32_t>(state);
    }

    uint32_t chooseMask(int l, int r) {
        int n = r - l;
        int sampleN = n > 5000 ? 4096 : n;
        uint32_t sample[4096];

        if (n > 5000) {
            for (int i = 0; i < sampleN; ++i) {
                sample[i] = a[l + static_cast<int>(rnd() % static_cast<uint32_t>(n))];
            }
        }

        uint32_t full = (1u << m) - 1;
        uint32_t diff = a[l] ^ a[r - 1];
        uint32_t low = diff & -diff;

        int trials = n > 20000 ? 12 : (n > 2000 ? 20 : 40);
        double bestScore = 1e100;
        int bestBuckets = 0;
        uint32_t bestMask = 0;

        for (int t = 0; t < trials; ++t) {
            uint32_t mask;
            if (t == 0) mask = diff;
            else if (t == 1) mask = low;
            else mask = rnd() & full;

            int hist[32] = {};
            if (n > 5000) {
                for (int i = 0; i < sampleN; ++i) {
                    ++hist[__builtin_popcount(sample[i] & mask)];
                }
            } else {
                for (int i = l; i < r; ++i) {
                    ++hist[__builtin_popcount(a[i] & mask)];
                }
            }

            double score = 0;
            int buckets = 0;
            for (int c = 0; c <= m; ++c) {
                if (hist[c]) {
                    ++buckets;
                    score += hist[c] * log(static_cast<double>(hist[c]));
                }
            }

            if (buckets > bestBuckets ||
                (buckets == bestBuckets && score < bestScore)) {
                bestBuckets = buckets;
                bestScore = score;
                bestMask = mask;
            }
        }

        if (bestBuckets <= 1) return low;
        return bestMask;
    }

    uint32_t build(int l, int r) {
        if (r - l == 1) return LEAF | a[l];

        uint32_t mask = chooseMask(l, r);

        int cnt[32] = {};
        for (int i = l; i < r; ++i) {
            ++cnt[__builtin_popcount(a[i] & mask)];
        }

        int start[32];
        int pos[32];
        int p = l;
        for (int c = 0; c <= m; ++c) {
            start[c] = p;
            pos[c] = p;
            p += cnt[c];
        }

        for (int i = l; i < r; ++i) {
            int c = __builtin_popcount(a[i] & mask);
            tmp[pos[c]++] = a[i];
        }
        copy(tmp.begin() + l, tmp.begin() + r, a.begin() + l);

        uint32_t id = static_cast<uint32_t>(tree.nodes.size());
        tree.nodes.push_back({mask, 0, 0});

        uint32_t edgeStart = static_cast<uint32_t>(tree.edges.size());
        int edgeCount = 0;
        for (int c = 0; c <= m; ++c) {
            if (cnt[c]) {
                tree.edges.push_back(0);
                ++edgeCount;
            }
        }
        tree.nodes[id].start = edgeStart;
        tree.nodes[id].cnt = static_cast<uint32_t>(edgeCount);

        int j = 0;
        for (int c = 0; c <= m; ++c) {
            if (!cnt[c]) continue;
            int L = start[c];
            int R = start[c] + cnt[c];
            uint32_t child = build(L, R);
            tree.edges[edgeStart + j] =
                (static_cast<uint32_t>(c) << 27) | child;
            ++j;
        }

        return id;
    }
};

static Tree makeTree(vector<uint32_t> values, int m) {
    vector<uint32_t> scratch(values.size());
    Builder builder(values, scratch, m);
    builder.tree.root = builder.build(0, static_cast<int>(values.size()));
    return builder.tree;
}

static long long C[25][25];

static void initBinomial() {
    for (int i = 0; i <= 24; ++i) {
        C[i][0] = C[i][i] = 1;
        for (int j = 1; j < i; ++j) {
            C[i][j] = C[i - 1][j - 1] + C[i - 1][j];
        }
    }
}

static vector<uint32_t> generateMasks(int m, int lo, int hi) {
    vector<uint32_t> result;
    uint64_t limit = 1ULL << m;

    for (int k = lo; k <= hi; ++k) {
        if (k == 0) {
            result.push_back(0);
            continue;
        }

        uint64_t comb = (1ULL << k) - 1;
        while (comb < limit) {
            result.push_back(static_cast<uint32_t>(comb));
            uint64_t c = comb & -comb;
            uint64_t r = comb + c;
            comb = (((r ^ comb) >> 2) / c) | r;
        }
    }
    return result;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    initBinomial();

    string baseline(n, 'F');
    cout << baseline << endl;

    int base;
    if (!(cin >> base)) return 0;
    if (base == -1 || base == n) return 0;

    int totalOnes = n - base;

    if (totalOnes == n) {
        string answer(n, 'T');
        cout << answer << endl;
        int response;
        if (!(cin >> response)) return 0;
        return 0;
    }

    int blockCount = (n + MAX_BLOCK - 1) / MAX_BLOCK;
    int baseSize = n / blockCount;
    int extra = n % blockCount;

    vector<int> sizes;
    for (int i = 0; i < blockCount; ++i) {
        sizes.push_back(baseSize + (i < extra ? 1 : 0));
    }
    sort(sizes.rbegin(), sizes.rend());

    map<tuple<int, int, int>, Tree> cache;

    auto getTree = [&](int m, int lo, int hi) -> const Tree& {
        auto key = make_tuple(m, lo, hi);
        auto it = cache.find(key);
        if (it != cache.end()) return it->second;

        bool full = (lo == 0 && hi == m);
        vector<uint32_t> values;

        if (!full) {
            long long count = 0;
            for (int k = lo; k <= hi; ++k) count += C[m][k];
            if (count > DYNAMIC_LIMIT) full = true;
        }

        if (full) {
            values.resize(1u << m);
            iota(values.begin(), values.end(), 0u);
        } else {
            values = generateMasks(m, lo, hi);
        }

        Tree tree = makeTree(std::move(values), m);
        return cache.emplace(key, std::move(tree)).first->second;
    };

    string answer(n, 'F');
    int pos = 0;
    int remainingOnes = totalOnes;
    int previousSize = -1;

    for (int m : sizes) {
        if (m != previousSize) {
            cache.clear();
            previousSize = m;
        }

        int remainingAfter = n - pos - m;
        int lo = max(0, remainingOnes - remainingAfter);
        int hi = min(m, remainingOnes);

        const Tree& tree = getTree(m, lo, hi);
        uint32_t code = tree.root;

        while ((code & LEAF) == 0) {
            const Node& node = tree.nodes[code];
            uint32_t mask = node.mask;

            string query(n, 'F');
            for (int i = 0; i < m; ++i) {
                if (mask & (1u << i)) query[pos + i] = 'T';
            }

            cout << query << endl;

            int response;
            if (!(cin >> response)) return 0;
            if (response == -1 || response == n) return 0;

            int ones = (response - base + __builtin_popcount(mask)) / 2;

            bool found = false;
            for (uint32_t i = 0; i < node.cnt; ++i) {
                uint32_t edge = tree.edges[node.start + i];
                if (static_cast<int>(edge >> 27) == ones) {
                    code = edge & CODE_MASK;
                    found = true;
                    break;
                }
            }
            if (!found) return 0;
        }

        uint32_t blockMask = code & (LEAF - 1);
        for (int i = 0; i < m; ++i) {
            if (blockMask & (1u << i)) answer[pos + i] = 'T';
        }

        remainingOnes -= __builtin_popcount(blockMask);
        pos += m;
    }

    cout << answer << endl;
    int response;
    if (!(cin >> response)) return 0;
    return 0;
}

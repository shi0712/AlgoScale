#include <bits/stdc++.h>
using namespace std;

static constexpr int QMIN = 8;
static constexpr int QMAX = 14;
static constexpr int BLOCK_SIZE = 32;
static constexpr long long SPARSE_LIMIT = 6000;

long long ask(const vector<int>& s) {
    cout << "? " << s.size() << '\n';
    for (size_t i = 0; i < s.size(); ++i) {
        if (i) cout << ' ';
        cout << s[i];
    }
    cout << '\n' << flush;
    long long x;
    if (!(cin >> x) || x < 0) exit(0);
    return x;
}

void printYes(const vector<int>& side) {
    cout << "Y " << side.size() << '\n';
    for (size_t i = 0; i < side.size(); ++i) {
        if (i) cout << ' ';
        cout << side[i];
    }
    cout << '\n' << flush;
    exit(0);
}

class Decoder {
    int m = 0, L = 0, S = 0;
    vector<uint64_t> largeSig, smallSig;
    struct Node {
        uint32_t mask;
        int next;
    };
    vector<Node> nodes;
    vector<int> head;

    static uint64_t mix64(uint64_t x) {
        x += 0x9e3779b97f4a7c15ULL;
        x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
        x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
        return x ^ (x >> 31);
    }

public:
    void build(int m_, const vector<uint64_t>& cols) {
        m = m_;
        L = min(20, m);
        S = m - L;

        largeSig.assign(1u << L, 0);
        for (uint32_t mask = 1; mask < largeSig.size(); ++mask) {
            int b = __builtin_ctz(mask);
            largeSig[mask] = largeSig[mask & (mask - 1)] + cols[b];
        }

        smallSig.assign(1u << S, 0);
        for (uint32_t mask = 1; mask < smallSig.size(); ++mask) {
            int b = __builtin_ctz(mask);
            smallSig[mask] = smallSig[mask & (mask - 1)] + cols[L + b];
        }

        int tableSize = 1;
        while (tableSize < static_cast<int>(largeSig.size()) * 2)
            tableSize <<= 1;

        head.assign(tableSize, -1);
        nodes.clear();
        nodes.reserve(largeSig.size());

        for (uint32_t mask = 0; mask < largeSig.size(); ++mask) {
            int h = static_cast<int>(mix64(largeSig[mask]) & (tableSize - 1));
            nodes.push_back({mask, head[h]});
            head[h] = static_cast<int>(nodes.size()) - 1;
        }
    }

    vector<uint32_t> decode(const array<int, QMIN>& target, uint32_t allowed) {
        vector<uint32_t> candidates;
        candidates.reserve(256);

        for (uint32_t sm = 0; sm < smallSig.size(); ++sm) {
            uint64_t need = 0;
            bool ok = true;
            for (int b = 0; b < QMIN; ++b) {
                int sc = static_cast<int>((smallSig[sm] >> (5 * b)) & 31ULL);
                int v = target[b] - sc;
                if (v < 0 || v > L) {
                    ok = false;
                    break;
                }
                need |= static_cast<uint64_t>(v) << (5 * b);
            }
            if (!ok) continue;

            int h = static_cast<int>(mix64(need) & (head.size() - 1));
            while (head[h] != -1) {
                for (int id = head[h]; id != -1; id = nodes[id].next) {
                    uint32_t lm = nodes[id].mask;
                    if (largeSig[lm] != need) continue;
                    uint32_t full = lm | (sm << L);
                    if (full & ~allowed) continue;
                    candidates.push_back(full);
                }
                ++h;
                if (h == static_cast<int>(head.size())) h = 0;
            }
        }
        return candidates;
    }
};

struct Code {
    int m = 0;
    vector<uint32_t> tests;
    vector<uint64_t> cols;
    unique_ptr<Decoder> decoder;
};

struct Block {
    vector<int> verts;
    int codeIdx = -1;
    vector<char> baseReady;
    vector<long long> baseValue;

    int size() const { return static_cast<int>(verts.size()); }
};

vector<Block> blocks;
vector<Code> codes;
mt19937 rng(123456789u);

uint32_t allMask(int m) {
    if (m == 32) return 0xffffffffu;
    return (1u << m) - 1u;
}

Code makeCode(int m) {
    Code c;
    c.m = m;
    c.tests.assign(QMAX, 0);
    c.cols.assign(m, 0);

    c.tests[0] = allMask(m);
    for (int j = 0; j < m; ++j) c.cols[j] |= 1ULL;

    for (int b = 1; b < QMAX; ++b) {
        uint32_t mask = 0;
        for (int j = 0; j < m; ++j) {
            if (rng() & 1u) mask |= 1u << j;
        }
        if (mask == 0) mask = 1u;
        c.tests[b] = mask;

        if (b < QMIN) {
            for (int j = 0; j < m; ++j) {
                if ((mask >> j) & 1u)
                    c.cols[j] |= 1ULL << (5 * b);
            }
        }
    }
    return c;
}

void ensureBase(Block& b, int test) {
    if (b.baseReady[test]) return;
    vector<int> s;
    uint32_t mask = codes[b.codeIdx].tests[test];
    while (mask) {
        int j = __builtin_ctz(mask);
        mask &= mask - 1;
        s.push_back(b.verts[j]);
    }
    b.baseValue[test] = ask(s);
    b.baseReady[test] = 1;
}

long long crossCount(Block& target, int u, int test) {
    ensureBase(target, test);
    vector<int> s;
    s.reserve(target.size() + 1);
    s.push_back(u);
    uint32_t mask = codes[target.codeIdx].tests[test];
    while (mask) {
        int j = __builtin_ctz(mask);
        mask &= mask - 1;
        s.push_back(target.verts[j]);
    }
    return ask(s) - target.baseValue[test];
}

long long internalCount(Block& b, int u, int localU, int test) {
    ensureBase(b, test);
    uint32_t mask = codes[b.codeIdx].tests[test];
    bool inside = (mask >> localU) & 1u;

    vector<int> s;
    while (mask) {
        int j = __builtin_ctz(mask);
        mask &= mask - 1;
        if (inside && j == localU) continue;
        s.push_back(b.verts[j]);
    }
    if (!inside) s.push_back(u);
    if (s.empty()) return 0;

    long long x = ask(s);
    if (inside) return b.baseValue[test] - x;
    return x - b.baseValue[test];
}

bool edgeQuery(int u, int v) {
    return ask(vector<int>{u, v}) == 1;
}

struct ParityDSU {
    vector<int> p, sz, xr;
    vector<vector<int>> forest;
    int components = 0;

    ParityDSU(int n) {
        p.resize(n + 1);
        sz.assign(n + 1, 1);
        xr.assign(n + 1, 0);
        forest.resize(n + 1);
        for (int i = 1; i <= n; ++i) p[i] = i;
        components = n;
    }

    int find(int x) {
        if (p[x] == x) return x;
        int y = p[x];
        p[x] = find(y);
        xr[x] ^= xr[y];
        return p[x];
    }
} *dsu = nullptr;

int N;

void printOddCycle(int u, int v) {
    vector<int> par(N + 1, -1);
    queue<int> q;
    par[u] = -2;
    q.push(u);

    while (!q.empty() && par[v] == -1) {
        int x = q.front();
        q.pop();
        for (int y : dsu->forest[x]) {
            if (par[y] == -1) {
                par[y] = x;
                q.push(y);
            }
        }
    }

    vector<int> path;
    int x = v;
    while (true) {
        path.push_back(x);
        if (x == u) break;
        x = par[x];
    }
    reverse(path.begin(), path.end());

    cout << "N " << path.size() << '\n';
    for (size_t i = 0; i < path.size(); ++i) {
        if (i) cout << ' ';
        cout << path[i];
    }
    cout << '\n' << flush;
    exit(0);
}

pair<int,int> findEdgeInside(vector<int> s, long long count) {
    while (s.size() > 2) {
        size_t mid = s.size() / 2;
        vector<int> a(s.begin(), s.begin() + mid);
        long long x = ask(a);
        if (x > 0) {
            s.swap(a);
            count = x;
        } else {
            vector<int> b(s.begin() + mid, s.end());
            s.swap(b);
            count -= x;
        }
    }
    return {s[0], s[1]};
}

void maybeFinish() {
    if (dsu->components != 1) return;

    vector<int> color(N + 1, -1);
    queue<int> q;
    color[1] = 0;
    q.push(1);
    while (!q.empty()) {
        int x = q.front();
        q.pop();
        for (int y : dsu->forest[x]) {
            if (color[y] == -1) {
                color[y] = color[x] ^ 1;
                q.push(y);
            }
        }
    }

    vector<int> side[2];
    for (int i = 1; i <= N; ++i) side[color[i]].push_back(i);
    if (side[0].size() > side[1].size()) swap(side[0], side[1]);

    if (!side[0].empty()) {
        long long x = ask(side[0]);
        if (x > 0) {
            auto [u, v] = findEdgeInside(side[0], x);
            printOddCycle(u, v);
        }
    }
    if (!side[1].empty()) {
        long long x = ask(side[1]);
        if (x > 0) {
            auto [u, v] = findEdgeInside(side[1], x);
            printOddCycle(u, v);
        }
    }
    printYes(side[0]);
}

void addEdge(int u, int v) {
    int ru = dsu->find(u);
    int rv = dsu->find(v);
    int du = dsu->xr[u];
    int dv = dsu->xr[v];

    if (ru == rv) {
        if (du == dv) printOddCycle(u, v);
        return;
    }

    if (dsu->sz[ru] < dsu->sz[rv]) swap(ru, rv);
    dsu->p[ru] = rv;
    dsu->xr[ru] = du ^ dv ^ 1;
    dsu->sz[rv] += dsu->sz[ru];
    --dsu->components;

    dsu->forest[u].push_back(v);
    dsu->forest[v].push_back(u);

    if (dsu->components == 1) maybeFinish();
}

long long binomialLimited(int n, int r) {
    if (r < 0 || r > n) return 0;
    r = min(r, n - r);
    long long value = 1;
    for (int i = 1; i <= r; ++i) {
        value = value * (n - r + i) / i;
        if (value > SPARSE_LIMIT) return SPARSE_LIMIT + 1;
    }
    return value;
}

vector<uint32_t> generateCombinations(const vector<int>& positions, int r) {
    vector<uint32_t> result;
    uint32_t cur = 0;

    function<void(int,int)> rec = [&](int at, int left) {
        if (left == 0) {
            result.push_back(cur);
            return;
        }
        int total = static_cast<int>(positions.size());
        if (total - at < left) return;
        for (int i = at; i + left <= total; ++i) {
            int bit = positions[i];
            cur |= 1u << bit;
            rec(i + 1, left - 1);
            cur ^= 1u << bit;
        }
    };

    rec(0, r);
    return result;
}

void filterCandidates(vector<uint32_t>& c, uint32_t test, int target) {
    size_t w = 0;
    for (uint32_t mask : c) {
        if (__builtin_popcount(mask & test) == target)
            c[w++] = mask;
    }
    c.resize(w);
}

uint32_t fallbackRow(Block& b, int u, bool internal, int localU) {
    uint32_t mask = 0;
    if (internal) {
        for (int j = localU + 1; j < b.size(); ++j) {
            if (edgeQuery(u, b.verts[j])) mask |= 1u << j;
        }
    } else {
        for (int j = 0; j < b.size(); ++j) {
            if (edgeQuery(u, b.verts[j])) mask |= 1u << j;
        }
    }
    return mask;
}

uint32_t resolveWithPairs(Block& b, int u, uint32_t allowed,
                          vector<uint32_t> candidates,
                          bool internal, int localU) {
    if (candidates.empty()) return fallbackRow(b, u, internal, localU);

    sort(candidates.begin(), candidates.end());
    candidates.erase(unique(candidates.begin(), candidates.end()), candidates.end());
    if (candidates.size() == 1) return candidates[0];

    while (candidates.size() > 1) {
        uint32_t first = candidates[0];
        uint32_t diff = 0;
        for (uint32_t mask : candidates) diff |= mask ^ first;
        diff &= allowed;

        int bestBit = -1;
        int bestScore = -1;
        uint32_t iter = diff;
        while (iter) {
            int j = __builtin_ctz(iter);
            iter &= iter - 1;
            int ones = 0;
            for (uint32_t mask : candidates)
                if ((mask >> j) & 1u) ++ones;
            int score = min(ones, static_cast<int>(candidates.size()) - ones);
            if (score > bestScore) {
                bestScore = score;
                bestBit = j;
            }
        }

        if (bestBit == -1) return fallbackRow(b, u, internal, localU);

        int value = edgeQuery(u, b.verts[bestBit]) ? 1 : 0;
        vector<uint32_t> next;
        next.reserve(candidates.size());
        for (uint32_t mask : candidates) {
            if (static_cast<int>((mask >> bestBit) & 1u) == value)
                next.push_back(mask);
        }
        candidates.swap(next);
        if (candidates.empty()) return fallbackRow(b, u, internal, localU);
    }
    return candidates[0];
}

uint32_t processRow(Block& b, int u, bool internal, int localU, uint32_t previous) {
    Code& code = codes[b.codeIdx];
    uint32_t allowed = 0;
    if (internal) {
        for (int j = localU + 1; j < b.size(); ++j) allowed |= 1u << j;
    } else {
        allowed = allMask(b.size());
    }

    auto adjustedCount = [&](int test) -> int {
        long long full = internal
            ? internalCount(b, u, localU, test)
            : crossCount(b, u, test);
        return static_cast<int>(full - __builtin_popcount(previous & code.tests[test]));
    };

    int degree = adjustedCount(0);
    int allowedCount = __builtin_popcount(allowed);
    if (degree == 0) return 0;
    if (degree == allowedCount) return allowed;

    int r = degree;
    bool complement = false;
    long long best = binomialLimited(allowedCount, degree);
    long long other = binomialLimited(allowedCount, allowedCount - degree);
    if (other < best) {
        best = other;
        r = allowedCount - degree;
        complement = true;
    }

    if (best <= SPARSE_LIMIT) {
        vector<int> positions;
        uint32_t iter = allowed;
        while (iter) {
            int j = __builtin_ctz(iter);
            iter &= iter - 1;
            positions.push_back(j);
        }

        vector<uint32_t> candidates = generateCombinations(positions, r);
        for (int test = 1; test < QMAX && candidates.size() > 3; ++test) {
            int cnt = adjustedCount(test);
            int target = cnt;
            if (complement)
                target = __builtin_popcount(allowed & code.tests[test]) - cnt;
            filterCandidates(candidates, code.tests[test], target);
            if (candidates.empty()) return fallbackRow(b, u, internal, localU);
        }

        if (complement) {
            for (uint32_t& mask : candidates) mask = allowed ^ mask;
        }
        if (candidates.size() == 1) return candidates[0];
        return resolveWithPairs(b, u, allowed, move(candidates), internal, localU);
    }

    if (!code.decoder) {
        code.decoder = make_unique<Decoder>();
        code.decoder->build(code.m, code.cols);
    }

    array<int, QMIN> target{};
    target[0] = degree;
    for (int test = 1; test < QMIN; ++test)
        target[test] = adjustedCount(test);

    vector<uint32_t> candidates = code.decoder->decode(target, allowed);
    if (candidates.empty()) return fallbackRow(b, u, internal, localU);

    for (int test = QMIN; test < QMAX && candidates.size() > 3; ++test) {
        int cnt = adjustedCount(test);
        filterCandidates(candidates, code.tests[test], cnt);
        if (candidates.empty()) return fallbackRow(b, u, internal, localU);
    }

    if (candidates.size() == 1) return candidates[0];
    return resolveWithPairs(b, u, allowed, move(candidates), internal, localU);
}

void processInternal(int index) {
    Block& b = blocks[index];
    int m = b.size();
    if (m <= 1) return;

    long long directCost = 1LL * m * (m - 1) / 2;
    long long codeCost = 1LL * (m - 1) * QMAX;

    if (directCost <= codeCost) {
        for (int i = 0; i < m; ++i) {
            for (int j = i + 1; j < m; ++j) {
                if (edgeQuery(b.verts[i], b.verts[j]))
                    addEdge(b.verts[i], b.verts[j]);
            }
        }
        return;
    }

    vector<uint32_t> rows(m, 0);
    for (int i = 0; i + 1 < m; ++i) {
        uint32_t previous = 0;
        for (int j = 0; j < i; ++j) {
            if ((rows[j] >> i) & 1u) previous |= 1u << j;
        }

        uint32_t mask = processRow(b, b.verts[i], true, i, previous);
        rows[i] = mask;

        for (int j = i + 1; j < m; ++j) {
            if ((mask >> j) & 1u)
                addEdge(b.verts[i], b.verts[j]);
        }
    }
}

void processCross(int aIndex, int bIndex) {
    int sourceIndex = aIndex;
    int targetIndex = bIndex;
    if (blocks[aIndex].size() > blocks[bIndex].size()) {
        sourceIndex = bIndex;
        targetIndex = aIndex;
    }

    Block& source = blocks[sourceIndex];
    Block& target = blocks[targetIndex];

    long long directCost = 1LL * source.size() * target.size();
    long long codeCost = 1LL * source.size() * QMAX;

    if (directCost <= codeCost) {
        for (int u : source.verts) {
            for (int v : target.verts) {
                if (edgeQuery(u, v)) addEdge(u, v);
            }
        }
    } else {
        for (int u : source.verts) {
            uint32_t mask = processRow(target, u, false, -1, 0);
            uint32_t iter = mask;
            while (iter) {
                int j = __builtin_ctz(iter);
                iter &= iter - 1;
                addEdge(u, target.verts[j]);
            }
        }
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> N)) return 0;

    if (N == 1) {
        cout << "Y 1\n1\n" << flush;
        return 0;
    }

    blocks.clear();
    for (int l = 0; l < N; l += BLOCK_SIZE) {
        Block b;
        int r = min(N, l + BLOCK_SIZE);
        for (int v = l + 1; v <= r; ++v) b.verts.push_back(v);
        b.baseReady.assign(QMAX, 0);
        b.baseValue.assign(QMAX, 0);
        blocks.push_back(move(b));
    }

    codes.clear();
    map<int,int> codeBySize;
    for (Block& b : blocks) {
        int m = b.size();
        auto it = codeBySize.find(m);
        if (it == codeBySize.end()) {
            int idx = static_cast<int>(codes.size());
            codes.push_back(makeCode(m));
            codeBySize[m] = idx;
            b.codeIdx = idx;
        } else {
            b.codeIdx = it->second;
        }
    }

    dsu = new ParityDSU(N);

    int k = static_cast<int>(blocks.size());
    for (int i = 0; i < k; ++i) {
        processInternal(i);
        for (int j = i + 1; j < k; ++j)
            processCross(i, j);
    }

    maybeFinish();
    return 0;
}

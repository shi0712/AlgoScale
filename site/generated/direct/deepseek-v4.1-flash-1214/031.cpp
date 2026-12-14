#include <bits/stdc++.h>
using namespace std;

static constexpr int MOD = 998244353;

struct Mat {
    int a00, a01, a10, a11;
};

struct Agg {
    int f, s;
};

static inline Mat mulMat(const Mat& A, const Mat& B) {
    Mat C;
    C.a00 = ( (long long)A.a00 * B.a00 + (long long)A.a01 * B.a10 ) % MOD;
    C.a01 = ( (long long)A.a00 * B.a01 + (long long)A.a01 * B.a11 ) % MOD;
    C.a10 = ( (long long)A.a10 * B.a00 + (long long)A.a11 * B.a10 ) % MOD;
    C.a11 = ( (long long)A.a10 * B.a01 + (long long)A.a11 * B.a11 ) % MOD;
    return C;
}

static inline Agg combineAgg(const Agg& A, const Agg& B) {
    // Product of f's, and sum g_i * product_{j!=i} f_j
    Agg C;
    C.f = (long long)A.f * B.f % MOD;
    C.s = ( (long long)A.s * B.f + (long long)A.f * B.s ) % MOD;
    return C;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    cin >> n;

    if (n == 1) {
        return 0;
    }

    vector<vector<int>> adj(n + 1);
    for (int i = 0; i < n - 1; ++i) {
        int u, v;
        cin >> u >> v;
        adj[u].push_back(v);
        adj[v].push_back(u);
    }

    vector<int> sequence(n - 1);
    vector<char> appeared(n + 1, false);
    for (int i = 0; i < n - 1; ++i) {
        cin >> sequence[i];
        appeared[sequence[i]] = true;
    }

    int root = 1;
    for (int i = 1; i <= n; ++i) {
        if (!appeared[i]) {
            root = i;
            break;
        }
    }

    vector<int> degree(n + 1);
    for (int i = 1; i <= n; ++i) degree[i] = (int)adj[i].size();

    // Root the tree at the unique vertex that is never processed.
    vector<int> parent(n + 1, 0);
    vector<int> order;
    order.reserve(n);
    order.push_back(root);

    for (size_t i = 0; i < order.size(); ++i) {
        int v = order[i];
        for (int to : adj[v]) {
            if (to == parent[v]) continue;
            parent[to] = v;
            order.push_back(to);
        }
    }

    // Heavy-light decomposition.
    vector<int> sz(n + 1, 1), heavy(n + 1, 0);
    sz[0] = 0;

    for (int i = n - 1; i >= 0; --i) {
        int v = order[i];
        int p = parent[v];
        if (p != 0) {
            if (heavy[p] == 0 || sz[v] > sz[heavy[p]]) {
                heavy[p] = v;
            }
            sz[p] += sz[v];
        }
    }

    vector<int> cid(n + 1, -1), pos(n + 1, 0);
    vector<int> chainHead;
    vector<int> chainLen;

    int chains = 0;
    for (int v = 1; v <= n; ++v) {
        if (parent[v] == 0 || heavy[parent[v]] != v) {
            chainHead.push_back(v);
            int cur = v;
            int p = 0;
            while (cur != 0) {
                cid[cur] = chains;
                pos[cur] = p++;
                cur = heavy[cur];
            }
            chainLen.push_back(p);
            ++chains;
        }
    }

    // Light children indices.
    vector<int> lightCnt(n + 1, 0), lightIdx(n + 1, -1);
    for (int v = 1; v <= n; ++v) {
        if (v == root) continue;
        int p = parent[v];
        if (heavy[p] != v) {
            lightIdx[v] = lightCnt[p]++;
        }
    }

    // Segment trees for each heavy chain.
    vector<int> chainBase(chains), chainOff(chains);
    int totalChainNodes = 0;
    for (int c = 0; c < chains; ++c) {
        int base = 1;
        while (base < chainLen[c]) base <<= 1;
        chainBase[c] = base;
        chainOff[c] = totalChainNodes;
        totalChainNodes += 2 * base;
    }

    Mat ID{1, 0, 0, 1};
    Mat INACTIVE{1, 0, 0, 0};

    vector<Mat> segChain(totalChainNodes);

    for (int c = 0; c < chains; ++c) {
        int off = chainOff[c];
        int base = chainBase[c];
        for (int i = 0; i < base; ++i) {
            segChain[off + base + i] = ID;
        }
    }

    for (int v = 1; v <= n; ++v) {
        int c = cid[v];
        segChain[chainOff[c] + chainBase[c] + pos[v]] = INACTIVE;
    }

    for (int c = 0; c < chains; ++c) {
        int off = chainOff[c];
        int base = chainBase[c];
        for (int i = base - 1; i >= 1; --i) {
            segChain[off + i] = mulMat(segChain[off + 2 * i],
                                       segChain[off + 2 * i + 1]);
        }
    }

    // Segment trees for light-child aggregates of every vertex.
    vector<int> lightBase(n + 1, 0), lightOff(n + 1, 0);
    int totalLightNodes = 0;
    for (int v = 1; v <= n; ++v) {
        if (lightCnt[v] == 0) continue;
        int base = 1;
        while (base < lightCnt[v]) base <<= 1;
        lightBase[v] = base;
        lightOff[v] = totalLightNodes;
        totalLightNodes += 2 * base;
    }

    Agg ID_AGG{1, 0};
    vector<Agg> segLight(totalLightNodes, ID_AGG);

    vector<int> headF(chains, 1), headG(chains, 0);
    vector<char> active(n + 1, false);

    auto getLightAggregate = [&](int v) -> Agg {
        if (lightCnt[v] == 0) return ID_AGG;
        return segLight[lightOff[v] + 1];
    };

    auto updateChainVertex = [&](int v) {
        Agg ag = getLightAggregate(v);

        Mat m;
        if (!active[v]) {
            m = Mat{ag.f, 0, 0, 0};
        } else {
            int alpha = (int)((long long)degree[v] * ag.f % MOD);
            alpha -= ag.s;
            if (alpha < 0) alpha += MOD;

            int beta = (ag.f == 0 ? 0 : MOD - ag.f);
            m = Mat{alpha, beta, ag.f, 0};
        }

        int c = cid[v];
        int off = chainOff[c];
        int base = chainBase[c];
        int loc = base + pos[v];

        segChain[off + loc] = m;
        while (loc > 1) {
            loc >>= 1;
            segChain[off + loc] =
                mulMat(segChain[off + 2 * loc], segChain[off + 2 * loc + 1]);
        }
    };

    auto updateLightChild = [&](int p, int child, int f, int g) {
        int off = lightOff[p];
        int base = lightBase[p];
        int loc = base + lightIdx[child];

        segLight[off + loc] = Agg{f, g};
        while (loc > 1) {
            loc >>= 1;
            segLight[off + loc] =
                combineAgg(segLight[off + 2 * loc], segLight[off + 2 * loc + 1]);
        }
    };

    vector<int> pow2(n + 1);
    pow2[0] = 1;
    for (int i = 1; i <= n; ++i) {
        pow2[i] = (2LL * pow2[i - 1]) % MOD;
    }

    // Number of connected components of the induced unprocessed vertices.
    int componentsU = 1;

    int rootChain = cid[root];

    string output;
    output.reserve((size_t)(n - 1) * 12);

    for (int x : sequence) {
        // x is currently unprocessed.
        int unprocessedNeighbours = 0;
        for (int to : adj[x]) {
            if (!active[to]) ++unprocessedNeighbours;
        }

        componentsU += unprocessedNeighbours - 1;

        active[x] = true;

        int v = x;
        while (true) {
            updateChainVertex(v);

            int c = cid[v];
            int h = chainHead[c];

            Mat prod = segChain[chainOff[c] + 1];
            int newF = prod.a00;
            int newG = prod.a10;

            int oldF = headF[c];
            int oldG = headG[c];

            if (newF == oldF && newG == oldG) {
                break;
            }

            headF[c] = newF;
            headG[c] = newG;

            if (h == root) {
                break;
            }

            int p = parent[h];
            updateLightChild(p, h, newF, newG);
            v = p;
        }

        int detMinor = headF[rootChain];
        int answer = (long long)pow2[componentsU - 1] * detMinor % MOD;

        output += to_string(answer);
        output.push_back('\n');
    }

    cout << output;
    return 0;
}

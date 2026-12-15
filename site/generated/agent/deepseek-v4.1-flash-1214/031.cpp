#include <bits/stdc++.h>
using namespace std;

static constexpr int MOD = 998244353;

struct Mat {
    int a00, a01, a10, a11;
};

static inline Mat mulMat(const Mat &A, const Mat &B) {
    Mat C;
    C.a00 = (int)(((long long)A.a00 * B.a00 + (long long)A.a01 * B.a10) % MOD);
    C.a01 = (int)(((long long)A.a00 * B.a01 + (long long)A.a01 * B.a11) % MOD);
    C.a10 = (int)(((long long)A.a10 * B.a00 + (long long)A.a11 * B.a10) % MOD);
    C.a11 = (int)(((long long)A.a10 * B.a01 + (long long)A.a11 * B.a11) % MOD);
    return C;
}

struct PairPQ {
    int p, q;
};

static inline PairPQ combinePQ(const PairPQ &A, const PairPQ &B) {
    // P = A.p*B.p, Q = A.q*B.p + B.q*A.p
    int p = (int)((long long)A.p * B.p % MOD);
    int q = (int)(((long long)A.q * B.p + (long long)B.q * A.p) % MOD);
    return {p, q};
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;
    if (n == 1) return 0;

    vector<vector<int>> adj(n + 1);
    for (int i = 0; i < n - 1; ++i) {
        int u, v;
        cin >> u >> v;
        adj[u].push_back(v);
        adj[v].push_back(u);
    }

    vector<int> b(n - 1);
    vector<char> seen(n + 1, 0);
    for (int i = 0; i < n - 1; ++i) {
        cin >> b[i];
        seen[b[i]] = 1;
    }
    int root = 1;
    while (seen[root]) ++root;

    // Root the tree at the unique vertex that is never processed.
    vector<int> parent(n + 1, 0), order;
    order.reserve(n);
    order.push_back(root);
    for (int i = 0; i < (int)order.size(); ++i) {
        int v = order[i];
        for (int u : adj[v]) {
            if (u == parent[v]) continue;
            parent[u] = v;
            order.push_back(u);
        }
    }

    // Subtree sizes and heavy children.
    vector<int> sz(n + 1, 1), heavy(n + 1, 0);
    for (int i = n - 1; i >= 0; --i) {
        int v = order[i];
        int best = 0;
        for (int u : adj[v]) {
            if (u == parent[v]) continue;
            sz[v] += sz[u];
            if (sz[u] > best) {
                best = sz[u];
                heavy[v] = u;
            }
        }
    }

    // Light children lists.
    vector<vector<int>> lightKids(n + 1);
    vector<int> lightIdx(n + 1, -1);
    for (int v : order) {
        for (int u : adj[v]) {
            if (u == parent[v]) continue;
            if (u != heavy[v]) {
                lightIdx[u] = (int)lightKids[v].size();
                lightKids[v].push_back(u);
            }
        }
    }

    // Build heavy paths / chains.
    vector<int> chainId(n + 1), chainPos(n + 1);
    vector<int> chainHead, chainLen;
    for (int v : order) {
        if (v == root || heavy[parent[v]] != v) {
            int cid = (int)chainHead.size();
            chainHead.push_back(v);
            int len = 0;
            for (int x = v; x != 0; x = heavy[x]) {
                chainId[x] = cid;
                chainPos[x] = len++;
            }
            chainLen.push_back(len);
        }
    }
    int numChains = (int)chainHead.size();

    // Per-chain segment trees (matrix products, power-of-two base).
    vector<int> chainBase(numChains), chainOff(numChains);
    long long totalChain = 0;
    for (int cid = 0; cid < numChains; ++cid) {
        int base = 1;
        while (base < chainLen[cid]) base <<= 1;
        chainBase[cid] = base;
        chainOff[cid] = (int)totalChain;
        totalChain += 2LL * base;
    }
    Mat identityMat{1, 0, 0, 1};
    Mat uMat{1, 0, 1, 0};
    vector<Mat> chainSeg((size_t)totalChain, identityMat);

    // Initial state: every vertex is unprocessed, so its matrix is [[1,0],[1,0]].
    for (int v = 1; v <= n; ++v) {
        int cid = chainId[v];
        int loc = chainBase[cid] + chainPos[v];
        chainSeg[chainOff[cid] + loc - 1] = uMat;
    }
    for (int cid = 0; cid < numChains; ++cid) {
        int base = chainBase[cid];
        int off = chainOff[cid];
        for (int loc = base - 1; loc >= 1; --loc) {
            chainSeg[off + loc - 1] =
                mulMat(chainSeg[off + (2 * loc) - 1], chainSeg[off + (2 * loc) + 1 - 1]);
        }
    }

    // Per-node segment trees over light children, storing (P,Q) aggregates.
    vector<int> lightOff(n + 1, -1);
    long long totalLight = 0;
    for (int v = 1; v <= n; ++v) {
        int m = (int)lightKids[v].size();
        if (m > 0) {
            lightOff[v] = (int)totalLight;
            totalLight += 2LL * m;
        }
    }
    vector<PairPQ> lightSeg((size_t)totalLight, PairPQ{1, 0});
    for (int v = 1; v <= n; ++v) {
        int m = (int)lightKids[v].size();
        if (m == 0) continue;
        int off = lightOff[v];
        // Initial child message is (S,B) = (1,1) for every light child.
        for (int p = 0; p < m; ++p) {
            lightSeg[off + (m + p) - 1] = {1, 1};
        }
        for (int loc = m - 1; loc >= 1; --loc) {
            lightSeg[off + loc - 1] =
                combinePQ(lightSeg[off + (2 * loc) - 1], lightSeg[off + (2 * loc) + 1 - 1]);
        }
    }

    vector<char> state(n + 1, 0); // 0 = U (unprocessed), 1 = S (processed)
    // Current message (S,B) at chain heads; initially (1,1).
    vector<int> curS(n + 1, 1), curB(n + 1, 1);

    auto getLightAggregate = [&](int v, int &lp, int &lq) {
        int m = (int)lightKids[v].size();
        if (m == 0) {
            lp = 1;
            lq = 0;
        } else {
            const PairPQ &rootPair = lightSeg[lightOff[v]];
            lp = rootPair.p;
            lq = rootPair.q;
        }
    };

    auto computeMatrix = [&](int v) -> Mat {
        int lp, lq;
        getLightAggregate(v, lp, lq);
        if (!state[v]) {
            // U: [[lp, 0], [lp, 0]]
            return Mat{lp, 0, lp, 0};
        } else {
            // S: [[lp+lq, lp], [lq, lp]]
            int s = lp + lq;
            if (s >= MOD) s -= MOD;
            return Mat{s, lp, lq, lp};
        }
    };

    auto updateLightChild = [&](int p, int idx, int S, int B) {
        int m = (int)lightKids[p].size();
        int off = lightOff[p];
        int loc = m + idx;
        lightSeg[off + loc - 1] = {S, B};
        while (loc > 1) {
            loc >>= 1;
            lightSeg[off + loc - 1] =
                combinePQ(lightSeg[off + (2 * loc) - 1], lightSeg[off + (2 * loc) + 1 - 1]);
        }
    };

    auto toggleVertex = [&](int x) {
        state[x] = 1;
        int v = x;
        while (true) {
            Mat M = computeMatrix(v);
            int cid = chainId[v];
            int base = chainBase[cid];
            int off = chainOff[cid];
            int loc = base + chainPos[v];
            chainSeg[off + loc - 1] = M;
            while (loc > 1) {
                loc >>= 1;
                chainSeg[off + loc - 1] =
                    mulMat(chainSeg[off + (2 * loc) - 1], chainSeg[off + (2 * loc) + 1 - 1]);
            }
            int h = chainHead[cid];
            const Mat &rootMat = chainSeg[off];
            int ns = rootMat.a00;
            int nb = rootMat.a10;
            if (ns == curS[h] && nb == curB[h]) break;
            curS[h] = ns;
            curB[h] = nb;
            if (h == root) break;
            int p = parent[h];
            updateLightChild(p, lightIdx[h], ns, nb);
            v = p;
        }
    };

    // Precompute powers of 2.
    vector<int> pow2(n + 1, 1);
    for (int i = 1; i <= n; ++i) {
        pow2[i] = (int)(2LL * pow2[i - 1] % MOD);
    }

    vector<char> processed(n + 1, 0);
    int c = 1; // number of components of T[U], initially U = all vertices
    string out;
    out.reserve((size_t)(n - 1) * 12);

    for (int i = 0; i < n - 1; ++i) {
        int x = b[i];
        int dU = 0;
        for (int y : adj[x]) {
            if (!processed[y]) ++dU;
        }
        c = c - 1 + dU;
        processed[x] = 1;
        toggleVertex(x);

        long long det = curS[root];
        long long ans = det * pow2[c - 1] % MOD;
        out += to_string(ans);
        out.push_back('\n');
    }
    cout << out;
    return 0;
}

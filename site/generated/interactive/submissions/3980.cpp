#include <bits/stdc++.h>
using namespace std;

static mt19937 rng(712367821);

int n, m;
vector<unsigned char> Wroot;
vector<int> depthArr;
int refRoot = 0;
static const int MAXW = 8;
vector<array<unsigned long long, MAXW>> pathBits;
vector<int> usedLabels;
array<unsigned long long, MAXW> usedMaskBits;


static inline int popcntAnd(const array<unsigned long long,MAXW>& a, const array<unsigned long long,MAXW>& b) {
    int s = 0;
    for (int i = 0; i < MAXW; ++i) s += __builtin_popcountll(a[i] & b[i]);
    return s;
}

int readAns() {
    int x;
    if (!(cin >> x)) exit(0);
    return x;
}

int askRaw(int v, const string& bits) {
    string out;
    out.reserve(8 + m);
    out += "? ";
    out += to_string(v + 1);
    out += ' ';
    out += bits;
    out += '\n';
    cout << out;
    cout.flush();
    return readAns();
}

// Query p_ref(v) intersect T. depthArr[v] must be known.
int queryPathCount(int v, const vector<int>& labelsT) {
    if (labelsT.empty()) return 0;
    string b(m, '0');
    for (int i = 0; i < m; ++i) b[i] = char('0' + Wroot[i]);
    for (int x : labelsT) b[x] = char('0' + (1 - (int)Wroot[x]));
    int ans = askRaw(v, b);
    int d = depthArr[v];
    int t = (int)labelsT.size();
    int num = ans - m + d + t;
    return num / 2;
}

uint32_t solveBlock(int B, const function<int(uint32_t)>& oracle, int knownWeight = -1) {
    if (B <= 0) return 0;
    int N = 1 << B;
    vector<uint32_t> cand;
    if (knownWeight >= 0) {
        cand.reserve(N);
        for (int i = 0; i < N; ++i)
            if (__builtin_popcount((uint32_t)i) == knownWeight) cand.push_back((uint32_t)i);
    } else {
        cand.resize(N);
        for (int i = 0; i < N; ++i) cand[i] = (uint32_t)i;
    }
    vector<uint32_t> nextCand;
    while (cand.size() > 1) {
        int Ncur = (int)cand.size();
        vector<uint32_t> samp;
        int S = min(Ncur, 512);
        if (Ncur <= 1024) {
            samp = cand;
        } else {
            samp.resize(S);
            for (int i = 0; i < S; ++i) samp[i] = cand[rng() % Ncur];
        }
        uint32_t bestMask = 0;
        long long bestScore = LLONG_MAX;
        int K = 14;
        int full = (1 << B) - 1;
        for (int t = 0; t < K; ++t) {
            uint32_t mask = (uint32_t)(rng() & full);
            if (mask == 0) { --t; continue; }
            int cnt[20] = {0};
            for (uint32_t x : samp) {
                ++cnt[__builtin_popcount(x & mask)];
            }
            long long score = 0;
            for (int j = 0; j <= B; ++j) score += 1LL * cnt[j] * cnt[j];
            if (score < bestScore) {
                bestScore = score;
                bestMask = mask;
            }
        }
        // Verify that chosen mask actually splits full candidate set.
        {
            uint32_t c0 = cand[0];
            int v0 = __builtin_popcount(c0 & bestMask);
            bool splits = false;
            for (uint32_t x : cand) {
                if (__builtin_popcount(x & bestMask) != v0) { splits = true; break; }
            }
            if (!splits) {
                uint32_t diff = cand[0] ^ cand[cand.size()-1];
                for (uint32_t x : cand) {
                    if (x != cand[0]) { diff = cand[0] ^ x; break; }
                }
                bestMask = diff & (~diff + 1U); // lowest set bit where they differ
                if (bestMask == 0) bestMask = 1;
            }
        }
        int y = oracle(bestMask);
        nextCand.clear();
        nextCand.reserve(cand.size());
        for (uint32_t x : cand) {
            if (__builtin_popcount(x & bestMask) == y) nextCand.push_back(x);
        }
        if (nextCand.empty()) exit(0);
        cand.swap(nextCand);
    }
    return cand[0];
}

void learnWroot() {
    string all(m, '1');
    int F = askRaw(refRoot, all);
    Wroot.assign(m, 0);
    int remainingWeight = F;
    for (int st = 0; st < m; st += 16) {
        int B = min(16, m - st);
        int knownW = -1;
        if (st + 16 >= m) knownW = remainingWeight;
        auto oracle = [&](uint32_t localMask) -> int {
            string b(m, '0');
            int sz = 0;
            for (int j = 0; j < B; ++j) if ((localMask >> j) & 1U) {
                b[st + j] = '1';
                ++sz;
            }
            int ans = askRaw(refRoot, b);
            int num = ans - m + F + sz;
            return num / 2;
        };
        uint32_t res = solveBlock(B, oracle, knownW);
        int got = 0;
        for (int j = 0; j < B; ++j) {
            Wroot[st + j] = (res >> j) & 1U;
            if (Wroot[st + j]) ++got;
        }
        remainingWeight -= got;
    }
}

int findSingleLabel(int v, vector<int>& avail) {
    vector<int> cand = avail;
    while (cand.size() > 1) {
        int half = (int)cand.size() / 2;
        vector<int> T(cand.begin(), cand.begin() + half);
        int got = queryPathCount(v, T);
        if (got == 1) cand.assign(cand.begin(), cand.begin() + half);
        else cand.assign(cand.begin() + half, cand.end());
    }
    int e = cand[0];
    auto it = find(avail.begin(), avail.end(), e);
    avail.erase(it);
    return e;
}

// P: candidate parents (vertices with known incoming edge labels incoming[u]).
// avail: unused edge labels.
pair<int,int> findPair(int v, const vector<int>& P, const vector<int>& incoming,
                       const vector<int>& avail) {
    int p = (int)P.size();
    int l = (int)avail.size();
    vector<uint32_t> cand;
    cand.reserve((size_t)p * l);
    for (int pi = 0; pi < p; ++pi)
        for (int ei = 0; ei < l; ++ei)
            cand.push_back(((uint32_t)pi << 10) | (uint32_t)ei);

    vector<int> vals(p), bestVals(p);
    vector<unsigned char> B(l), bestB(l);
    vector<uint32_t> nextCand;
    array<unsigned long long, MAXW> Tbits, bestTbits;
    while (cand.size() > 1) {
        int Ncur = (int)cand.size();
        vector<uint32_t> samp;
        int S = min(Ncur, 400);
        if (Ncur <= 400) {
            samp = cand;
        } else {
            samp.resize(S);
            for (int i = 0; i < S; ++i) samp[i] = cand[rng() % Ncur];
        }
        long long bestScore = LLONG_MAX;
        int K = 16;
        for (int t = 0; t < K; ++t) {
            for (int w = 0; w < MAXW; ++w)
                Tbits[w] = rng() | ((unsigned long long)rng() << 32);
            for (int w = 0; w < MAXW; ++w) Tbits[w] &= usedMaskBits[w];
            for (int i = 0; i < p; ++i)
                vals[i] = popcntAnd(pathBits[P[i]], Tbits);
            for (int i = 0; i < l; ++i) B[i] = (unsigned char)(rng() & 1);
            long long cnt[600] = {0};
            for (uint32_t code : samp) {
                int pi = code >> 10;
                int ei = code & 1023;
                ++cnt[vals[pi] + B[ei]];
            }
            long long score = 0;
            for (int j = 0; j <= m; ++j) score += cnt[j]*cnt[j];
            if (score < bestScore) {
                bestScore = score;
                bestVals = vals;
                bestB = B;
                bestTbits = Tbits;
            }
        }
        // Verify splits; fallback to differing coordinate if needed.
        {
            uint32_t c0 = cand[0];
            int pi0 = c0 >> 10, ei0 = c0 & 1023;
            int v0 = bestVals[pi0] + bestB[ei0];
            bool splits = false;
            for (uint32_t code : cand) {
                int pi = code >> 10, ei = code & 1023;
                if (bestVals[pi] + bestB[ei] != v0) { splits = true; break; }
            }
            if (!splits) {
                uint32_t other = c0;
                for (uint32_t code : cand) if (code != c0) { other = code; break; }
                int pi1 = c0 >> 10, ei1 = c0 & 1023;
                int pi2 = other >> 10, ei2 = other & 1023;
                fill(bestB.begin(), bestB.end(), 0);
                bestTbits.fill(0);
                fill(bestVals.begin(), bestVals.end(), 0);
                if (pi1 != pi2) {
                    bestVals[pi1] = 0;
                    bestVals[pi2] = 1;
                    // Need actual Tbits producing that: pick an ancestor label in pathBits difference
                    // Simpler: fall back to subset of P incoming labels via special marker not supported here.
                    // We instead construct T from incoming of P[pi2] only if its path... instead use direct
                    // coordinate test: choose one edge label on path of P[pi2] not in P[pi1] if exists,
                    // else use B on edge label? This fallback is extremely rare.
                    // Use a nonempty T consisting of all labels on path P[pi2] not on P[pi1], query count
                    // will differ by at least? We handle by setting bestVals via querying separately:
                    // For safety, force B split if edge differs.
                    if (pi1 != pi2) {
                        // We can set Tbits = symdiff pathBits[P[pi2]] \ pathBits[P[pi1]]
                        for (int w = 0; w < MAXW; ++w)
                            bestTbits[w] = pathBits[P[pi2]][w] & ~pathBits[P[pi1]][w];
                        // If symdiff empty (same path? impossible distinct vertices same depth paths differ)
                        for (int i = 0; i < p; ++i)
                            bestVals[i] = popcntAnd(pathBits[P[i]], bestTbits);
                    }
                } else {
                    bestB[ei1] = 0;
                    bestB[ei2] = 1;
                }
            }
        }
        vector<int> T;
        T.reserve(usedLabels.size() + l);
        for (int lab : usedLabels) {
            if ((bestTbits[lab >> 6] >> (lab & 63)) & 1ULL) T.push_back(lab);
        }
        for (int ei = 0; ei < l; ++ei)
            if (bestB[ei]) T.push_back(avail[ei]);
        int y = queryPathCount(v, T);
        nextCand.clear();
        nextCand.reserve(cand.size());
        for (uint32_t code : cand) {
            int pi = code >> 10;
            int ei = code & 1023;
            if (bestVals[pi] + (int)bestB[ei] == y) nextCand.push_back(code);
        }
        if (nextCand.empty()) exit(0);
        cand.swap(nextCand);
    }
    uint32_t code = cand[0];
    return {(int)(code >> 10), (int)(code & 1023)};
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    if (!(cin >> n)) return 0;
    m = n - 1;
    refRoot = 0;

    learnWroot();

    if (n == 2) {
        int s, f;
        if (Wroot[0]) { s = 1; f = 0; }
        else { s = 0; f = 1; }
        cout << "! " << (s + 1) << ' ' << (f + 1) << '\n';
        cout.flush();
        return 0;
    }

    depthArr.assign(n, 0);
    // Depth queries: b = complement Wroot; answer = depth.
    string comp(m, '0');
    for (int i = 0; i < m; ++i) comp[i] = char('0' + (1 - (int)Wroot[i]));
    for (int v = 0; v < n; ++v) {
        if (v == refRoot) continue;
        depthArr[v] = askRaw(v, comp);
    }

    int maxD = 0;
    for (int v = 0; v < n; ++v) maxD = max(maxD, depthArr[v]);
    vector<vector<int>> layers(maxD + 1);
    for (int v = 0; v < n; ++v) layers[depthArr[v]].push_back(v);

    bool pathEndpointNow = true;
    size_t maxLayerSize = 0;
    for (int d = 0; d <= maxD; ++d) {
        if (layers[d].size() != 1) pathEndpointNow = false;
        maxLayerSize = max(maxLayerSize, layers[d].size());
    }
    // If the tree looks very skinny (all layers at most 2) and is not already
    // rooted at a path endpoint, try re-rooting at a deepest vertex. If it is
    // really a path, this enables the much faster hierarchical path solver.
    if (!pathEndpointNow && maxLayerSize <= 2 && n >= 80) {
        int r2 = refRoot;
        int bestDep = -1;
        for (int v = 0; v < n; ++v) {
            if (depthArr[v] > bestDep) { bestDep = depthArr[v]; r2 = v; }
        }
        if (r2 != refRoot) {
            refRoot = r2;
            learnWroot();
            depthArr.assign(n, 0);
            string comp2(m, '0');
            for (int i = 0; i < m; ++i) comp2[i] = char('0' + (1 - (int)Wroot[i]));
            for (int v = 0; v < n; ++v) {
                if (v == refRoot) continue;
                depthArr[v] = askRaw(v, comp2);
            }
            maxD = 0;
            for (int v = 0; v < n; ++v) maxD = max(maxD, depthArr[v]);
            layers.assign(maxD + 1, {});
            for (int v = 0; v < n; ++v) layers[depthArr[v]].push_back(v);
        }
    }

    vector<int> parent(n, -1), incoming(n, -1);
    vector<int> avail(m);
    iota(avail.begin(), avail.end(), 0);
    pathBits.assign(n, {});
    usedLabels.clear();
    usedMaskBits.fill(0);

    bool isPathEndpoint = true;
    for (int d = 0; d <= maxD; ++d) {
        if (layers[d].size() != 1) { isPathEndpoint = false; break; }
    }

    if (isPathEndpoint) {
        // Tree is a path with refRoot as an endpoint; depth gives position.
        vector<int> posVertex(maxD + 1);
        for (int d = 0; d <= maxD; ++d) posVertex[d] = layers[d][0];
        vector<int> seq(maxD + 1, -1); // labels at positions 1..maxD (m=maxD)

        function<void(int,int,vector<int>&)> solveSeg = [&](int l, int r, vector<int>& U) {
            if (l == r) {
                seq[l] = U[0];
                return;
            }
            int mid = (l + r) / 2;
            int leftLen = mid - l + 1;
            int s = r - l + 1;
            vector<unsigned char> inLeft(s, 0);
            int vMid = posVertex[mid];
            int remainingOnes = leftLen;
            for (int st = 0; st < s; st += 16) {
                int Bsz = min(16, s - st);
                int remBits = s - st;
                if (remainingOnes == 0) {
                    // all remaining bits are zero
                    continue;
                }
                if (remainingOnes == remBits) {
                    for (int j = st; j < s; ++j) inLeft[j] = 1;
                    remainingOnes = 0;
                    break;
                }
                int knownW = -1;
                if (st + 16 >= s) knownW = remainingOnes;
                auto oracle = [&](uint32_t localMask) -> int {
                    vector<int> T;
                    T.reserve(Bsz);
                    for (int j = 0; j < Bsz; ++j)
                        if ((localMask >> j) & 1U) T.push_back(U[st + j]);
                    return queryPathCount(vMid, T);
                };
                uint32_t res = solveBlock(Bsz, oracle, knownW);
                int got = 0;
                for (int j = 0; j < Bsz; ++j)
                    if ((res >> j) & 1U) { inLeft[st + j] = 1; ++got; }
                remainingOnes -= got;
            }
            vector<int> LU, RU;
            LU.reserve(leftLen);
            RU.reserve(s - leftLen);
            for (int i = 0; i < s; ++i) {
                if (inLeft[i]) LU.push_back(U[i]);
                else RU.push_back(U[i]);
            }
            if ((int)LU.size() != leftLen || (int)RU.size() != s - leftLen) exit(0);
            solveSeg(l, mid, LU);
            solveSeg(mid + 1, r, RU);
        };

        vector<int> allU(m);
        iota(allU.begin(), allU.end(), 0);
        if (m > 0) solveSeg(1, m, allU);
        for (int d = 1; d <= maxD; ++d) {
            int v = posVertex[d];
            parent[v] = posVertex[d - 1];
            incoming[v] = seq[d];
        }
    } else {
        for (int d = 1; d <= maxD; ++d) {
            const vector<int>& P = layers[d - 1];
            for (int v : layers[d]) {
                if (d == 1) {
                    parent[v] = refRoot;
                    incoming[v] = findSingleLabel(v, avail);
                    int e = incoming[v];
                    pathBits[v] = pathBits[parent[v]];
                    pathBits[v][e >> 6] |= (1ULL << (e & 63));
                    usedLabels.push_back(e);
                    usedMaskBits[e >> 6] |= (1ULL << (e & 63));
                } else {
                    auto [pi, ei] = findPair(v, P, incoming, avail);
                    parent[v] = P[pi];
                    int e = avail[ei];
                    incoming[v] = e;
                    avail.erase(avail.begin() + ei);
                    // update path bits for v
                    pathBits[v] = pathBits[parent[v]];
                    pathBits[v][e >> 6] |= (1ULL << (e & 63));
                    usedLabels.push_back(e);
                    usedMaskBits[e >> 6] |= (1ULL << (e & 63));
                }
            }
        }
    }

    // Build final edge output.
    vector<int> childOf(m, -1);
    for (int v = 0; v < n; ++v) {
        if (v == refRoot) continue;
        childOf[incoming[v]] = v;
    }
    cout << '!';
    for (int i = 0; i < m; ++i) {
        int v = childOf[i];
        int u = parent[v];
        int s, f;
        if (Wroot[i]) { s = v; f = u; }
        else { s = u; f = v; }
        cout << ' ' << (s + 1) << ' ' << (f + 1);
    }
    cout << '\n';
    cout.flush();
    return 0;
}

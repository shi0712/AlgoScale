#include <bits/stdc++.h>
using namespace std;

struct GF {
    int p, n, poly;
    vector<int> ex, lg;
    static int mulRaw(int a, int b, int poly, int p) {
        int r = 0; int top = 1 << p;
        while (b) {
            if (b & 1) r ^= a;
            b >>= 1;
            a <<= 1;
            if (a & top) a ^= poly;
        }
        return r;
    }
    explicit GF(int p_) : p(p_), n(1 << p_) {
        poly = 0;
        for (int cand = (1 << p) | 1; cand < (1 << (p + 1)); cand += 2) {
            int val = 1; vector<char> seen(n, 0); bool ok = true;
            for (int i = 0; i < n - 1; i++) {
                val = mulRaw(val, 2, cand, p);
                if (val == 0 || seen[val]) { ok = false; break; }
                seen[val] = 1;
            }
            if (ok && val == 1) { poly = cand; break; }
        }
        ex.assign(2 * (n - 1) + 1, 1);
        lg.assign(n, 0);
        int v = 1;
        for (int i = 0; i < n - 1; i++) {
            ex[i] = v; lg[v] = i;
            v = mulRaw(v, 2, poly, p);
        }
        for (int i = n - 1; i < (int)ex.size(); i++) ex[i] = ex[i - (n - 1)];
    }
    int mul(int a, int b) const {
        if (!a || !b) return 0;
        return ex[(lg[a] + lg[b]) % (n - 1)];
    }
};

struct Plan {
    int s = 1, M = 0;
    long long cost = (1LL << 60);
    vector<vector<int>> segs; // each is an ordered list of chunk ids
};

static inline void clearSelfAndExcess(vector<vector<uint64_t>>& adj, int M) {
    int W = (M + 63) / 64;
    for (int i = 0; i < M; i++) {
        adj[i][i >> 6] &= ~(1ULL << (i & 63));
        for (int j = M; j < W * 64; j++) adj[i][j >> 6] &= ~(1ULL << (j & 63));
    }
}

// Hybrid greedy-pass / greedy-block cover on M chunks.
// A pass covers all chunk pairs at chunk distance <= K.
// A block has at most K+1 chunks, and querying all its positions from reset
// covers all pairs inside it.
Plan genHybrid(int M, int K, int s, double th, int tieMode, uint64_t seed) {
    int W = (M + 63) / 64;
    vector<vector<uint64_t>> adj(M, vector<uint64_t>(W, ~0ULL));
    clearSelfAndExcess(adj, M);
    long long remaining = 1LL * M * (M - 1) / 2;
    auto has = [&](int a, int b) -> bool { return (adj[a][b >> 6] >> (b & 63)) & 1ULL; };
    auto clearEdge = [&](int a, int b) {
        if (has(a, b)) {
            adj[a][b >> 6] &= ~(1ULL << (b & 63));
            adj[b][a >> 6] &= ~(1ULL << (a & 63));
            remaining--;
        }
    };
    vector<int> deg(M), cnt(M);
    mt19937_64 rng(seed);
    Plan plan; plan.s = s; plan.M = M; plan.cost = 0;
    int Bmax = min(M, K + 1);
    while (remaining > 0) {
        if (M <= Bmax) {
            vector<int> B(M); iota(B.begin(), B.end(), 0);
            for (int i = 0; i < M; i++)
                for (int j = i + 1; j < M; j++) clearEdge(i, j);
            plan.segs.push_back(move(B));
            plan.cost += 1LL * M * s;
            break;
        }
        if (remaining <= (long long)(th * M * max(1, K))) {
            fill(deg.begin(), deg.end(), 0);
            for (int i = 0; i < M; i++) {
                int d = 0;
                for (int w = 0; w < W; w++) d += __builtin_popcountll(adj[i][w]);
                deg[i] = d;
            }
            int start = -1, bestd = 0;
            for (int i = 0; i < M; i++) if (deg[i] > bestd) { bestd = deg[i]; start = i; }
            if (start == -1) break;
            vector<char> inB(M, 0); fill(cnt.begin(), cnt.end(), 0);
            vector<int> B; B.push_back(start); inB[start] = 1;
            for (int z = 0; z < M; z++) if (!inB[z] && has(z, start)) cnt[z]++;
            while ((int)B.size() < Bmax) {
                int bv = -1, bs = 0;
                if (tieMode == 1) {
                    for (int z = 0; z < M; z++) if (!inB[z]) bs = max(bs, cnt[z]);
                    if (bs > 0) {
                        vector<int> cand;
                        for (int z = 0; z < M; z++) if (!inB[z] && cnt[z] == bs) cand.push_back(z);
                        bv = cand[rng() % cand.size()];
                    }
                } else {
                    int bd = -1;
                    for (int z = 0; z < M; z++) if (!inB[z]) {
                        if (cnt[z] > bs || (cnt[z] == bs && cnt[z] > 0 && deg[z] > bd)) {
                            bs = cnt[z]; bd = deg[z]; bv = z;
                        }
                    }
                    if (bs == 0) bv = -1;
                }
                if (bv == -1) break;
                B.push_back(bv); inB[bv] = 1;
                for (int z = 0; z < M; z++) if (!inB[z] && has(z, bv)) cnt[z]++;
            }
            int sz = (int)B.size();
            for (int i = 0; i < sz; i++)
                for (int j = i + 1; j < sz; j++) clearEdge(B[i], B[j]);
            plan.cost += 1LL * sz * s;
            plan.segs.push_back(move(B));
            continue;
        }
        // greedy permutation pass
        fill(cnt.begin(), cnt.end(), 0);
        for (int x = 0; x < M; x++) {
            int d = 0;
            for (int w = 0; w < W; w++) d += __builtin_popcountll(adj[x][w]);
            deg[x] = d;
        }
        vector<char> used(M, 0);
        vector<int> ord; ord.reserve(M);
        deque<int> win;
        for (int step = 0; step < M; step++) {
            int best = -1, bestc = -1, bestd = -1;
            if (tieMode == 1) {
                for (int x = 0; x < M; x++) if (!used[x]) {
                    if (cnt[x] > bestc || (cnt[x] == bestc && (rng() & 1))) {
                        bestc = cnt[x]; best = x;
                    }
                }
            } else {
                for (int x = 0; x < M; x++) if (!used[x]) {
                    if (cnt[x] > bestc || (cnt[x] == bestc && (deg[x] > bestd || ((rng() % 100) < 10)))) {
                        bestc = cnt[x]; bestd = deg[x]; best = x;
                    }
                }
            }
            int x = best; used[x] = 1; ord.push_back(x);
            for (int z = 0; z < M; z++) if (!used[z] && has(z, x)) cnt[z]++;
            win.push_back(x);
            if ((int)win.size() > K) {
                int r = win.front(); win.pop_front();
                for (int z = 0; z < M; z++) if (!used[z] && has(z, r)) cnt[z]--;
            }
        }
        for (int t = 0; t < M; t++) {
            int a = ord[t];
            for (int q = max(0, t - K); q < t; q++) {
                int b = ord[q];
                clearEdge(a, b);
            }
        }
        plan.cost += 1LL * M * s;
        plan.segs.push_back(move(ord));
    }
    return plan;
}

// Local-search pass builder (small M only), followed by greedy blocks.
Plan genLocal(int M, int K, int s, int iters, int restarts, double th, uint64_t seed) {
    int W = (M + 63) / 64;
    vector<vector<uint64_t>> adj(M, vector<uint64_t>(W, ~0ULL));
    clearSelfAndExcess(adj, M);
    long long remaining = 1LL * M * (M - 1) / 2;
    auto has = [&](int a, int b) -> bool { return (adj[a][b >> 6] >> (b & 63)) & 1ULL; };
    auto clearEdge = [&](int a, int b) {
        if (has(a, b)) {
            adj[a][b >> 6] &= ~(1ULL << (b & 63));
            adj[b][a >> 6] &= ~(1ULL << (a & 63));
            remaining--;
        }
    };
    mt19937 rng((uint32_t)seed);
    Plan plan; plan.s = s; plan.M = M; plan.cost = 0;
    int Bmax = min(M, K + 1);
    vector<int> deg(M), cnt(M), perm(M);
    iota(perm.begin(), perm.end(), 0);
    auto localScoreAt = [&](vector<int>& p, int t) -> int {
        int a = p[t], c = 0;
        for (int q = max(0, t - K); q < t; q++) c += has(a, p[q]);
        return c;
    };
    while (remaining > 0) {
        if (M <= Bmax) {
            vector<int> B(M); iota(B.begin(), B.end(), 0);
            for (int i = 0; i < M; i++)
                for (int j = i + 1; j < M; j++) clearEdge(i, j);
            plan.segs.push_back(move(B));
            plan.cost += 1LL * M * s;
            break;
        }
        if (remaining <= (long long)(th * M * max(1, K))) {
            fill(deg.begin(), deg.end(), 0);
            for (int i = 0; i < M; i++) {
                int d = 0;
                for (int w = 0; w < W; w++) d += __builtin_popcountll(adj[i][w]);
                deg[i] = d;
            }
            int start = -1, bestd = 0;
            for (int i = 0; i < M; i++) if (deg[i] > bestd) { bestd = deg[i]; start = i; }
            if (start == -1) break;
            vector<char> inB(M, 0); fill(cnt.begin(), cnt.end(), 0);
            vector<int> B; B.push_back(start); inB[start] = 1;
            for (int z = 0; z < M; z++) if (!inB[z] && has(z, start)) cnt[z]++;
            while ((int)B.size() < Bmax) {
                int bv = -1, bs = 0;
                for (int z = 0; z < M; z++) if (!inB[z] && cnt[z] > bs) { bs = cnt[z]; bv = z; }
                if (bv == -1) break;
                B.push_back(bv); inB[bv] = 1;
                for (int z = 0; z < M; z++) if (!inB[z] && has(z, bv)) cnt[z]++;
            }
            int sz = (int)B.size();
            for (int i = 0; i < sz; i++)
                for (int j = i + 1; j < sz; j++) clearEdge(B[i], B[j]);
            plan.cost += 1LL * sz * s;
            plan.segs.push_back(move(B));
            continue;
        }
        long long bestSc = -1;
        vector<int> bestp;
        for (int r = 0; r < restarts; r++) {
            shuffle(perm.begin(), perm.end(), rng);
            long long cur = 0;
            for (int t = 0; t < M; t++) cur += localScoreAt(perm, t);
            long long best = cur;
            vector<int> bp = perm;
            double temp = 1.5;
            for (int it = 0; it < iters; it++) {
                int i = rng() % M, j = rng() % M;
                if (i == j) continue;
                static vector<int> aff;
                aff.clear();
                for (int t = max(0, i - K); t <= min(M - 1, i + K); t++) aff.push_back(t);
                for (int t = max(0, j - K); t <= min(M - 1, j + K); t++) aff.push_back(t);
                sort(aff.begin(), aff.end());
                aff.erase(unique(aff.begin(), aff.end()), aff.end());
                long long olds = 0;
                for (int t : aff) olds += localScoreAt(perm, t);
                swap(perm[i], perm[j]);
                long long news = 0;
                for (int t : aff) news += localScoreAt(perm, t);
                long long delta = news - olds;
                if (delta >= 0 || (temp > 0.05 && (rng() % 100000) < (int)(100000 * exp((double)delta / temp)))) {
                    cur += delta;
                    if (cur > best) { best = cur; bp = perm; }
                } else {
                    swap(perm[i], perm[j]);
                }
                if ((it % 500) == 499) temp *= 0.75;
            }
            if (best > bestSc) { bestSc = best; bestp = bp; }
        }
        perm = bestp;
        for (int t = 0; t < M; t++) {
            int a = perm[t];
            for (int q = max(0, t - K); q < t; q++) {
                int b = perm[q];
                clearEdge(a, b);
            }
        }
        plan.cost += 1LL * M * s;
        plan.segs.push_back(perm);
    }
    return plan;
}

// Walecki Hamiltonian path decomposition of K_M (M even) for K == 1.
Plan genWalecki(int M, int s) {
    Plan plan; plan.s = s; plan.M = M; plan.cost = 0;
    int half = M / 2;
    for (int i = 0; i < half; i++) {
        vector<int> seq;
        seq.push_back(i);
        for (int d = 1; d < half; d++) {
            int a = (i - d) % M; if (a < 0) a += M;
            int b = (i + d) % M;
            seq.push_back(a);
            seq.push_back(b);
        }
        seq.push_back((i + half) % M);
        plan.cost += 1LL * M * s;
        plan.segs.push_back(move(seq));
    }
    return plan;
}

// Affine-plane line-block cover using chunks as points of GF(m)^2.
Plan genAffine(int m, int s) {
    Plan plan; plan.s = s; plan.M = m * m; plan.cost = 0;
    if (m == 1) return plan;
    GF gf(__builtin_ctz((unsigned)m));
    // lines y = a*x + b
    for (int a = 0; a < m; a++) {
        for (int b = 0; b < m; b++) {
            vector<int> B;
            B.reserve(m);
            for (int x = 0; x < m; x++) {
                int y = gf.mul(a, x) ^ b;
                B.push_back(x * m + y);
            }
            plan.cost += 1LL * m * s;
            plan.segs.push_back(move(B));
        }
    }
    // vertical lines x = c
    for (int c = 0; c < m; c++) {
        vector<int> B;
        B.reserve(m);
        for (int y = 0; y < m; y++) B.push_back(c * m + y);
        plan.cost += 1LL * m * s;
        plan.segs.push_back(move(B));
    }
    return plan;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, k;
    if (!(cin >> n >> k)) return 0;

    if (n == 1) {
        cout << "! 1\n";
        cout.flush();
        return 0;
    }

    Plan best;
    best.cost = (1LL << 60);
    auto consider = [&](Plan&& p) {
        if (p.cost < best.cost || (p.cost == best.cost && p.segs.size() < best.segs.size())) {
            best = move(p);
        }
    };

    if (n == k) {
        Plan p; p.s = 1; p.M = n; p.cost = n;
        vector<int> B(n); iota(B.begin(), B.end(), 0);
        p.segs.push_back(move(B));
        best = move(p);
    } else {
        // Affine-plane candidate when m = n/k divides k (i.e. m <= k).
        int m = n / k;
        if (m >= 2 && m <= k) {
            int sAff = k / m;
            consider(genAffine(m, sAff));
        }

        // Try all power-of-two chunk sizes s <= k/2 (plus s=1 when k=1).
        for (int s = 1; s <= k; s <<= 1) {
            if (s > 1 && s > k / 2) break;
            int M = n / s;
            int K = (s == 1 ? k : k / s - 1);
            if (K < 1) continue;

            for (double th : {0.1, 0.25, 0.5, 1.0}) {
                for (int tm = 1; tm <= 2; tm++) {
                    for (int seed = 1; seed <= 3; seed++) {
                        consider(genHybrid(M, K, s, th, tm, (uint64_t)(seed * 7919 + tm * 31 + s)));
                    }
                }
            }

            // Local-search candidate for small chunk instances.
            if (M <= 32 && K <= 7) {
                int iters, restarts;
                if (K <= 3) {
                    iters = (M <= 16 ? 5000 : 12000);
                    restarts = (M <= 16 ? 3 : 5);
                } else {
                    iters = (M <= 16 ? 4000 : 6000);
                    restarts = 2;
                }
                consider(genLocal(M, K, s, iters, restarts, 0.1, (uint64_t)(1234567 + s * 97)));
            }

            if (K == 1 && M >= 2 && (M % 2 == 0)) {
                consider(genWalecki(M, s));
            }
        }
    }

    // Unknown pairs among individual positions.
    int W = (n + 63) / 64;
    vector<vector<uint64_t>> unk(n, vector<uint64_t>(W, ~0ULL));
    clearSelfAndExcess(unk, n);
    long long unknownEdges = 1LL * n * (n - 1) / 2;
    auto hasUnk = [&](int a, int b) -> bool { return (unk[a][b >> 6] >> (b & 63)) & 1ULL; };
    auto clearUnk = [&](int a, int b) {
        if ((unk[a][b >> 6] >> (b & 63)) & 1ULL) {
            unk[a][b >> 6] &= ~(1ULL << (b & 63));
            unk[b][a >> 6] &= ~(1ULL << (a & 63));
            unknownEdges--;
        }
    };

    vector<char> alive(n, 1);
    long long answer = 0;

    auto degreeOf = [&](int v) -> int {
        int d = 0;
        for (int w = 0; w < W; w++) d += __builtin_popcountll(unk[v][w]);
        return d;
    };

    // Execute one reset-segment. If checkNeeded, skip if it resolves no unknown pair.
    auto executeSeq = [&](const vector<int>& seq, bool checkNeeded) {
        int len = (int)seq.size();
        if (len < 2) return;
        if (checkNeeded) {
            bool needed = false;
            for (int t = 0; t < len && !needed; t++) {
                int v = seq[t];
                for (int q = max(0, t - k); q < t; q++) {
                    if (hasUnk(v, seq[q])) { needed = true; break; }
                }
            }
            if (!needed) return;
        }
        cout << "R\n";
        cout.flush();
        vector<int> removed;
        for (int t = 0; t < len; t++) {
            int v = seq[t];
            cout << "? " << (v + 1) << '\n';
            cout.flush();
            string resp;
            if (!(cin >> resp)) exit(0);
            if (!resp.empty() && (resp[0] == 'E' || resp[0] == 'e')) exit(0);
            bool y = (!resp.empty() && (resp[0] == 'Y' || resp[0] == 'y'));
            for (int q = max(0, t - k); q < t; q++) clearUnk(v, seq[q]);
            if (y) removed.push_back(v);
        }
        for (int v : removed) {
            if (!alive[v]) continue;
            alive[v] = 0;
            for (int w = 0; w < W; w++) {
                uint64_t mask = unk[v][w];
                while (mask) {
                    int b = __builtin_ctzll(mask);
                    int u = w * 64 + b;
                    if (u < n) clearUnk(v, u);
                    mask &= mask - 1;
                }
            }
        }
    };

    auto finalizeIsolated = [&]() {
        for (int v = 0; v < n; v++) {
            if (alive[v] && degreeOf(v) == 0) {
                alive[v] = 0;
                answer++;
            }
        }
    };

    size_t segIdx = 0;
    while (unknownEdges > 0) {
        finalizeIsolated();
        if (unknownEdges == 0) break;

        int aliveCnt = 0;
        for (int v = 0; v < n; v++) if (alive[v]) aliveCnt++;

        if (aliveCnt <= k + 1) {
            vector<int> seq;
            seq.reserve(aliveCnt);
            for (int v = 0; v < n; v++) if (alive[v]) seq.push_back(v);
            executeSeq(seq, false);
            continue;
        }

        if (segIdx < best.segs.size()) {
            const vector<int>& chunks = best.segs[segIdx++];
            vector<int> seq;
            seq.reserve(aliveCnt);
            int s = best.s;
            for (int c : chunks) {
                int L = c * s;
                int R = min(n, L + s);
                for (int p = L; p < R; p++) if (alive[p]) seq.push_back(p);
            }
            executeSeq(seq, true);
        } else {
            // Safety fallback: directly test one remaining unknown pair.
            int u = -1, v = -1;
            for (int i = 0; i < n && u == -1; i++) if (alive[i]) {
                for (int w = 0; w < W; w++) if (unk[i][w]) {
                    int b = __builtin_ctzll(unk[i][w]);
                    int j = w * 64 + b;
                    if (j < n && alive[j]) { u = i; v = j; break; }
                    else { unk[i][w] &= ~(1ULL << b); }
                }
            }
            if (u == -1) { finalizeIsolated(); break; }
            vector<int> seq = {u, v};
            executeSeq(seq, false);
        }
    }
    finalizeIsolated();

    cout << "! " << answer << '\n';
    cout.flush();
    return 0;
}

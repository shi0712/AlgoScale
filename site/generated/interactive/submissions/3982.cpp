#include <bits/stdc++.h>
using namespace std;
using u128 = unsigned __int128;

int n;
vector<vector<char>> hasEdge;
vector<pair<int,int>> finalEdges;
vector<pair<vector<char>, string>> history;
long long queryCount = 0;
static mt19937_64 rng_engine((uint64_t)chrono::steady_clock::now().time_since_epoch().count() ^ (uintptr_t)&rng_engine);
static inline uint64_t rng_next() { return rng_engine(); }

static inline void addEdge(int a, int b) {
    if (a == b) return;
    if (!hasEdge[a][b]) {
        hasEdge[a][b] = hasEdge[b][a] = 1;
        finalEdges.push_back({a, b});
    }
}

static inline void applyResponse(const string &resp, vector<int> &S, int bit, vector<u128> &sig) {
    if (bit >= 0) {
        u128 m = (u128)1 << bit;
        for (int v : S) {
            // nothing here for sig; caller updates all active
        }
    }
}

string askQuery(const vector<int> &S) {
    static vector<char> inS;
    inS.assign(n, 0);
    for (int v : S) inS[v] = 1;
    string out;
    out.reserve(2 * n + 4);
    out.push_back('?');
    for (int i = 0; i < n; ++i) {
        out.push_back(' ');
        out.push_back(inS[i] ? '1' : '0');
    }
    out.push_back('\n');
    cout << out << flush;
    string resp;
    if (!(cin >> resp)) {
        exit(0);
    }
    ++queryCount;
    history.push_back({inS, resp});
    return resp;
}

long long combSmall(int t, int w) {
    if (w < 0 || w > t) return 0;
    long long r = 1;
    for (int i = 1; i <= w; ++i) {
        r = r * (t - i + 1) / i;
        if (r > 2000000000LL) return r;
    }
    return r;
}

// Choose fixed-weight antichain codes for m vertices.
// Returns t and code vectors in low t bits.
pair<int, vector<u128>> chooseAntichain(int m) {
    int tmin = 1;
    while (true) {
        bool ok = false;
        for (int w = 1; w < tmin; ++w) {
            if (combSmall(tmin, w) >= m) { ok = true; break; }
        }
        if (ok) break;
        ++tmin;
    }
    int bestT = tmin, bestW = -1;
    double bestScore = 1e100;
    for (int w = 1; w < tmin; ++w) {
        if (combSmall(tmin, w) < m) continue;
        double dens = (double)w / (double)tmin;
        double score = fabs(dens - 1.0/3.0);
        if (score < bestScore) { bestScore = score; bestW = w; }
    }
    int t = bestT, w = bestW;
    vector<u128> codes;
    codes.reserve(m);
    int total = 1 << t;
    for (int mask = 0; mask < total && (int)codes.size() < m; ++mask) {
        if (__builtin_popcount((unsigned)mask) == w) {
            codes.push_back((u128)mask);
        }
    }
    return {t, codes};
}


struct AmbRep {
    int sz;
    int a, b;
};
struct AmbInfo {
    int vertex;
    vector<AmbRep> reps;
};

struct ViolGroup {
    int target; // vertex id
    int rsz;
    int ra, rb;
    vector<int> extras;
};

// Collect ambiguous vertices and symmetry-violating unique decodings.
bool collectAmbiguities(const vector<int> &active, const vector<u128> &code,
                        const vector<u128> &sig, int t1, int w1,
                        vector<AmbInfo> &ambs, const vector<int> &posActive,
                        vector<ViolGroup> &viols) {
    int m = (int)active.size();
    u128 antiMask = (((u128)1 << t1) - 1);
    vector<int> cand;
    cand.reserve(m);
    ambs.clear();
    viols.clear();
    vector<int> repSz(m, -1), repA(m, -1), repB(m, -1);
    int totalReps = 0;
    const int PER_CAP = 128;
    const int TOTAL_CAP = 6000;
    for (int idx = 0; idx < m; ++idx) {
        int v = active[idx];
        u128 M = sig[v];
        if (M == 0) {
            repSz[idx] = 0;
            continue;
        }
        cand.clear();
        for (int j = 0; j < m; ++j) {
            u128 c = code[active[j]];
            if ((c & ~M) == 0) cand.push_back(j);
        }
        int antWeight = __builtin_popcountll((unsigned long long)(M & antiMask));
        if (antWeight == w1) {
            bool hasSingle = false;
            int sj = -1;
            for (int j : cand) if (code[active[j]] == M) { hasSingle = true; sj = j; break; }
            if (hasSingle) {
                repSz[idx] = 1;
                repA[idx] = active[sj];
                continue;
            }
        }
        vector<AmbRep> reps;
        if (antWeight > w1 && antWeight <= 2 * w1) {
            int sz = (int)cand.size();
            bool exceeded = false;
            for (int a = 0; a < sz && !exceeded; ++a) {
                u128 ca = code[active[cand[a]]];
                for (int b = a + 1; b < sz; ++b) {
                    if ((ca | code[active[cand[b]]]) == M) {
                        reps.push_back({2, active[cand[a]], active[cand[b]]});
                        if ((int)reps.size() > PER_CAP) { exceeded = true; break; }
                    }
                }
            }
            if (exceeded) return false;
        }
        if (reps.size() == 1) {
            repSz[idx] = 2;
            repA[idx] = reps[0].a;
            repB[idx] = reps[0].b;
        } else if (reps.size() >= 2) {
            totalReps += (int)reps.size();
            if (totalReps > TOTAL_CAP) return false;
            ambs.push_back({v, move(reps)});
        }
    }
    // Symmetry violations among uniquely decoded vertices.
    // If w claims x, while x is uniquely decoded but does not claim w, then x
    // is a false decode of a higher-degree vertex (missing a masked neighbor w).
    for (int idx = 0; idx < m; ++idx) {
        if (repSz[idx] < 1) continue;
        int w = active[idx];
        int members[2] = {repA[idx], repB[idx]};
        int memCount = repSz[idx];
        for (int k = 0; k < memCount; ++k) {
            int x = members[k];
            int j = posActive[x];
            if (j < 0) continue;
            if (repSz[j] < 0) continue; // ambiguous or unresolved
            // Does x's unique representation contain w?
            bool contains = false;
            if (repSz[j] >= 1 && repA[j] == w) contains = true;
            if (repSz[j] == 2 && repB[j] == w) contains = true;
            if (contains) continue;
            if (repSz[j] == 0) continue; // isolated vertex falsely claimed by w
            // target x, extra neighbor w
            bool found = false;
            for (auto &vg : viols) {
                if (vg.target == x) {
                    bool dup = false;
                    for (int e : vg.extras) if (e == w) dup = true;
                    if (!dup) vg.extras.push_back(w);
                    found = true;
                    break;
                }
            }
            if (!found) {
                ViolGroup vg;
                vg.target = x;
                vg.rsz = repSz[j];
                vg.ra = repA[j];
                vg.rb = (repSz[j] == 2 ? repB[j] : -1);
                vg.extras.push_back(w);
                viols.push_back(vg);
            }
        }
    }
    return true;
}

// Check whether every active vertex's signature can be represented uniquely as
// OR of at most 2 active codes (or none for degree>2). Returns true and fills neigh
// with the decoded neighbor list (size 0/1/2) for decoded vertices, empty for high-degree.
// If ambiguous found, returns false quickly.
bool decodeAtMost2(const vector<int> &active, const vector<u128> &code,
                   const vector<u128> &sig, int t, int t1, int w1,
                   vector<vector<int>> &outNeigh) {
    (void)t;
    int m = (int)active.size();
    outNeigh.assign(m, {});
    u128 antiMask = (((u128)1 << t1) - 1);
    u128 MALL = (((u128)1 << t) - 1);
    vector<int> cand;
    cand.reserve(m);
    for (int idx = 0; idx < m; ++idx) {
        int v = active[idx];
        u128 M = sig[v];
        if (M == 0) {
            // unique empty representation
            outNeigh[idx].clear();
            continue;
        }
        cand.clear();
        for (int j = 0; j < m; ++j) {
            int u = active[j];
            u128 c = code[u];
            if ((c & ~M) == 0) cand.push_back(j);
        }
        int antWeight = __builtin_popcountll((unsigned long long)(M & antiMask));
        // Check single representation
        bool hasSingle = false;
        int singleJ = -1;
        // A single code has antichain part weight exactly w1.
        if (antWeight == w1) {
            for (int j : cand) {
                if (code[active[j]] == M) {
                    hasSingle = true;
                    singleJ = j;
                    break;
                }
            }
        }
        if (hasSingle) {
            // Pair union has antichain weight > w1, so no pair can equal M.
            outNeigh[idx] = {active[singleJ]};
            continue;
        }
        // Pair representations possible only if antWeight <= 2*w1
        int reps = 0;
        int pa = -1, pb = -1;
        if (antWeight > w1 && antWeight <= 2 * w1) {
            int sz = (int)cand.size();
            for (int a = 0; a < sz; ++a) {
                u128 ca = code[active[cand[a]]];
                for (int b = a + 1; b < sz; ++b) {
                    if ((ca | code[active[cand[b]]]) == M) {
                        ++reps;
                        if (reps == 1) { pa = cand[a]; pb = cand[b]; }
                        else return false; // ambiguous
                    }
                }
            }
        }
        if (reps == 1) {
            outNeigh[idx] = {active[pa], active[pb]};
        } else {
            // Assume high degree (>2)
            outNeigh[idx].clear();
            // Need distinguish unresolved from isolated: empty unique only when M==0,
            // which was handled above. Mark this vertex as unresolved by special value?
            // We'll encode unresolved as empty but since M!=0, caller sees sig[v]!=0 -> unresolved.
        }
    }
    (void)MALL;
    // Symmetry check: if a decoded vertex claims a decoded neighbor, the claim must reciprocate.
    vector<char> isDec(m, 0);
    for (int i = 0; i < m; ++i) {
        int v = active[i];
        if (sig[v] == 0 || !outNeigh[i].empty()) isDec[i] = 1;
    }
    static vector<int> pos;
    pos.assign(n, -1);
    for (int i = 0; i < m; ++i) pos[active[i]] = i;
    for (int i = 0; i < m; ++i) {
        if (!isDec[i] || outNeigh[i].empty()) continue;
        int v = active[i];
        for (int u : outNeigh[i]) {
            int j = pos[u];
            if (j >= 0 && isDec[j]) {
                bool found = false;
                for (int w : outNeigh[j]) if (w == v) { found = true; break; }
                if (!found) return false;
            }
        }
    }
    return true;
}

bool validateTree() {
    if ((int)finalEdges.size() != n - 1) return false;
    vector<int> par(n);
    iota(par.begin(), par.end(), 0);
    function<int(int)> find = [&](int x){ while(par[x]!=x){ par[x]=par[par[x]]; x=par[x]; } return x; };
    int comps = n;
    for (auto &e : finalEdges) {
        int a = find(e.first), b = find(e.second);
        if (a == b) return false;
        par[a] = b;
        --comps;
    }
    return comps == 1;
}

bool validateAgainstHistory() {
    // Compute predicted response of our tree for each query and compare.
    vector<vector<int>> adj(n);
    for (auto &e : finalEdges) {
        adj[e.first].push_back(e.second);
        adj[e.second].push_back(e.first);
    }
    for (auto &hq : history) {
        const vector<char> &inS = hq.first;
        const string &resp = hq.second;
        for (int v = 0; v < n; ++v) {
            bool pred = false;
            for (int u : adj[v]) if (inS[u]) { pred = true; break; }
            if ((resp[v] == '1') != pred) return false;
        }
    }
    return true;
}

// Exact fallback: query singleton neighborhoods for n-1 vertices.
void bruteSolve() {
    // Clear edges and redo using fresh singleton queries
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j) hasEdge[i][j] = 0;
    finalEdges.clear();
    for (int v = 0; v < n - 1; ++v) {
        vector<int> S = {v};
        string resp = askQuery(S);
        for (int u = 0; u < n; ++u) if (resp[u] == '1') addEdge(v, u);
    }
}

void bruteActive(const vector<int> &active) {
    int m = (int)active.size();
    if (m <= 1) return;
    for (int i = 0; i < m - 1; ++i) {
        int v = active[i];
        vector<int> S = {v};
        string resp = askQuery(S);
        for (int u = 0; u < n; ++u) if (resp[u] == '1') addEdge(v, u);
    }
}


// If final graph is a forest with several components (missing edges due to an
// over-eager degree<=2 decoding), find the missing edges using group queries.
void repairForest() {
    for (int guard = 0; guard < n; ++guard) {
        vector<int> par(n);
        iota(par.begin(), par.end(), 0);
        function<int(int)> find = [&](int x){ while(par[x]!=x){ par[x]=par[par[x]]; x=par[x]; } return x; };
        bool cycle = false;
        for (auto &e : finalEdges) {
            int a = find(e.first), b = find(e.second);
            if (a == b) { cycle = true; break; }
            par[a] = b;
        }
        if (cycle) return; // cannot simply repair here
        vector<int> root(n);
        for (int i = 0; i < n; ++i) root[i] = find(i);
        vector<vector<int>> comps;
        unordered_map<int,int> id;
        id.reserve(n * 2);
        for (int i = 0; i < n; ++i) {
            int r = root[i];
            auto it = id.find(r);
            if (it == id.end()) {
                int idx = (int)comps.size();
                id[r] = idx;
                comps.push_back({});
                it = id.find(r);
            }
            comps[it->second].push_back(i);
        }
        if (comps.size() <= 1) return;
        int ci = 0;
        for (int i = 1; i < (int)comps.size(); ++i)
            if (comps[i].size() < comps[ci].size()) ci = i;
        const vector<int> &C = comps[ci];
        vector<char> inC(n, 0);
        for (int v : C) inC[v] = 1;
        string resp = askQuery(C);
        vector<int> outsideNeighbors;
        for (int w = 0; w < n; ++w) {
            if (!inC[w] && resp[w] == '1') outsideNeighbors.push_back(w);
        }
        if (outsideNeighbors.empty()) return;
        for (int w : outsideNeighbors) {
            vector<int> cur = C;
            while (cur.size() > 1) {
                int half = (int)cur.size() / 2;
                vector<int> A(cur.begin(), cur.begin() + half);
                string r2 = askQuery(A);
                if (r2[w] == '1') cur.assign(cur.begin(), cur.begin() + half);
                else cur.assign(cur.begin() + half, cur.end());
            }
            int u = cur[0];
            addEdge(u, w);
        }
    }
}


// Exact minimax query solver for tiny n (4 or 5): enumerate all labeled trees.
void solveTiny(int nn) {
    // Generate all labeled trees via Prüfer sequences.
    struct TreeData {
        vector<pair<int,int>> edges;
        int dist[6][6];
    };
    vector<TreeData> trees;
    vector<int> seq(max(0, nn - 2));
    vector<vector<int>> seqs;
    function<void(int)> genSeq = [&](int pos) {
        if (pos == nn - 2) { seqs.push_back(seq); return; }
        for (int v = 1; v <= nn; ++v) { seq[pos] = v; genSeq(pos + 1); }
    };
    if (nn == 2) {
        // not used
    } else {
        genSeq(0);
    }
    for (auto &s : seqs) {
        int deg[6];
        for (int i = 1; i <= nn; ++i) deg[i] = 1;
        for (int x : s) ++deg[x];
        vector<pair<int,int>> es;
        int dcopy[6];
        for (int i = 1; i <= nn; ++i) dcopy[i] = deg[i];
        for (int x : s) {
            int l = 1;
            while (l <= nn && dcopy[l] != 1) ++l;
            es.push_back({l, x});
            --dcopy[l];
            --dcopy[x];
        }
        vector<int> rem;
        for (int i = 1; i <= nn; ++i) if (dcopy[i] == 1) rem.push_back(i);
        es.push_back({rem[0], rem[1]});
        TreeData td;
        td.edges = es;
        int adj[6][6] = {};
        for (auto &e : es) adj[e.first][e.second] = adj[e.second][e.first] = 1;
        for (int st = 1; st <= nn; ++st) {
            int q[8], qh = 0, qt = 0;
            for (int i = 1; i <= nn; ++i) td.dist[st][i] = -1;
            td.dist[st][st] = 0;
            q[qt++] = st;
            while (qh < qt) {
                int u = q[qh++];
                for (int v = 1; v <= nn; ++v) {
                    if (adj[u][v] && td.dist[st][v] < 0) {
                        td.dist[st][v] = td.dist[st][u] + 1;
                        q[qt++] = v;
                    }
                }
            }
        }
        trees.push_back(td);
    }

    vector<int> cand(trees.size());
    iota(cand.begin(), cand.end(), 0);
    vector<int> d(nn, 0);
    int totalQueries = nn * nn * nn * nn * nn;
    (void)totalQueries;

    while (cand.size() > 1) {
        int bestMax = INT_MAX;
        long long bestSumSq = LLONG_MAX;
        vector<int> bestD(nn, 0);
        int qCount = 1;
        for (int i = 0; i < nn; ++i) qCount *= nn;
        // Enumerate d arrays
        vector<int> cur(nn, 0);
        function<void(int)> tryAll = [&](int pos) {
            if (pos == nn) {
                int cntArr[64] = {};
                int maxc = 0;
                for (int ti : cand) {
                    int mask = 0;
                    for (int i = 1; i <= nn; ++i) {
                        bool on = false;
                        for (int j = 1; j <= nn; ++j) {
                            if (j != i && trees[ti].dist[i][j] <= cur[j - 1]) { on = true; break; }
                        }
                        if (on) mask |= 1 << (i - 1);
                    }
                    ++cntArr[mask];
                    if (cntArr[mask] > maxc) maxc = cntArr[mask];
                }
                long long sumSq = 0;
                for (int m = 0; m < (1 << nn); ++m) sumSq += 1LL * cntArr[m] * cntArr[m];
                if (maxc < bestMax || (maxc == bestMax && sumSq < bestSumSq)) {
                    bestMax = maxc;
                    bestSumSq = sumSq;
                    bestD = cur;
                }
                return;
            }
            for (int v = 0; v < nn; ++v) { cur[pos] = v; tryAll(pos + 1); }
        };
        tryAll(0);

        // Send general query bestD
        string out;
        out.reserve(4 * nn + 4);
        out.push_back('?');
        for (int i = 0; i < nn; ++i) {
            out.push_back(' ');
            out += to_string(bestD[i]);
        }
        out.push_back('\n');
        cout << out << flush;
        string resp;
        if (!(cin >> resp)) exit(0);
        int actualMask = 0;
        for (int i = 0; i < nn; ++i) if (resp[i] == '1') actualMask |= 1 << i;
        vector<int> nextCand;
        for (int ti : cand) {
            int mask = 0;
            for (int i = 1; i <= nn; ++i) {
                bool on = false;
                for (int j = 1; j <= nn; ++j) {
                    if (j != i && trees[ti].dist[i][j] <= bestD[j - 1]) { on = true; break; }
                }
                if (on) mask |= 1 << (i - 1);
            }
            if (mask == actualMask) nextCand.push_back(ti);
        }
        cand.swap(nextCand);
        if (cand.empty()) break;
    }
    cout << "!\n";
    if (!cand.empty()) {
        for (auto &e : trees[cand[0]].edges) {
            cout << e.first << ' ' << e.second << '\n';
        }
    }
    cout << flush;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;
    hasEdge.assign(n, vector<char>(n, 0));

    if (n == 2) {
        cout << "!\n1 2\n" << flush;
        return 0;
    }
    if (n == 3) {
        // One singleton query determines the middle vertex.
        vector<int> S = {0};
        string resp = askQuery(S);
        vector<int> nb;
        for (int i = 0; i < n; ++i) if (resp[i] == '1') nb.push_back(i);
        if (nb.size() == 2) {
            addEdge(0, 1); addEdge(0, 2);
        } else if (nb.size() == 1) {
            int j = nb[0];
            int k = 3 - 0 - j;
            addEdge(0, j); addEdge(j, k);
        } else {
            // Should not happen
            bruteSolve();
        }
        cout << "!\n";
        for (auto &e : finalEdges) cout << e.first+1 << ' ' << e.second+1 << '\n';
        cout << flush;
        return 0;
    }

    if (n <= 5) {
        solveTiny(n);
        return 0;
    }

    vector<char> inActive(n, 1);
    vector<int> active(n);
    iota(active.begin(), active.end(), 0);

    const int SAFETY_EXTRA = 0;
    const int BRUTE_SMALL = 8;
    const int HARD_BIT_LIMIT = 110;

    bool aborted = false;
    while ((int)active.size() > 1) {
        int m = (int)active.size();
        if (m <= BRUTE_SMALL) {
            bruteActive(active);
            active.clear();
            break;
        }

        // D1 phase: antichain codes, exactly decodes all degree 0/1 vertices.
        auto [t1, baseCodes] = chooseAntichain(m);
        int w1 = -1;
        for (int w = 1; w < t1; ++w) if (combSmall(t1, w) >= m) {
            // chooseAntichain picked some w; recover it by checking popcount of first code
            break;
        }
        // Determine weight from first generated code
        w1 = __builtin_popcountll((unsigned long long)baseCodes[0]);

        vector<u128> code(n, 0), sig(n, 0);
        for (int i = 0; i < m; ++i) code[active[i]] = baseCodes[i];

        int t = 0;
        for (int j = 0; j < t1; ++j) {
            vector<int> S;
            S.reserve(m);
            for (int v : active) if (((code[v] >> j) & 1) != 0) S.push_back(v);
            string resp = askQuery(S);
            u128 bitmask = (u128)1 << j;
            for (int v : active) if (resp[v] == '1') sig[v] |= bitmask;
            ++t;
        }

        // Decode leaves and isolated vertices exactly.
        map<u128, int> cmap;
        for (int v : active) cmap[code[v]] = v;
        vector<int> decodedLeaves;
        decodedLeaves.reserve(m);
        int r = 0;
        for (int v : active) {
            if (sig[v] == 0) {
                ++r;
                decodedLeaves.push_back(v);
            } else {
                auto it = cmap.find(sig[v]);
                if (it != cmap.end()) {
                    ++r;
                    decodedLeaves.push_back(v);
                    addEdge(v, it->second);
                }
            }
        }

        bool continueD2 = (r * 1000 < m * 360);
        if (!continueD2) {
            // Remove decoded leaves/isolates and go to next phase.
            for (int v : decodedLeaves) inActive[v] = 0;
            vector<int> nextActive;
            nextActive.reserve(m - r);
            for (int v : active) if (inActive[v]) nextActive.push_back(v);
            active.swap(nextActive);
            continue;
        }

        // Continue as D2 phase: append random p=1/3 queries until every vertex
        // has at most one representation as union of <=2 codes.
        int firstReadyExtra = -1;
        int extra = 0;
        vector<vector<int>> neigh;
        bool ready = false;
        while (true) {
            if (t >= t1 + 8) {
                if (decodeAtMost2(active, code, sig, t, t1, w1, neigh)) {
                    if (firstReadyExtra == -1) firstReadyExtra = extra;
                    if (extra >= firstReadyExtra + SAFETY_EXTRA) {
                        ready = true;
                        break;
                    }
                } else {
                    firstReadyExtra = -1;
                }
            }
            if (t >= HARD_BIT_LIMIT) {
                aborted = true;
                break;
            }
            // Choose next query: targeted at current ambiguities when feasible,
            // otherwise a random p=1/3 subset.
            vector<int> S;
            S.reserve(m);
            bool targeted = false;
            if (extra >= 4) {
                vector<int> posActive(n, -1);
                for (int i = 0; i < m; ++i) posActive[active[i]] = i;
                vector<AmbInfo> ambs;
                vector<ViolGroup> viols;
                if (collectAmbiguities(active, code, sig, t1, w1, ambs, posActive, viols) && (!ambs.empty() || !viols.empty())) {
                    const int SAMPLES = 300;
                    vector<char> bestChosen, chosen(m);
                    long long bestScore = -1;
                    for (int smp = 0; smp < SAMPLES; ++smp) {
                        // vary density among samples
                        int mode = smp % 4;
                        // probabilities: 1/4, 1/3, 1/3, 1/2
                        for (int i = 0; i < m; ++i) {
                            uint64_t r = rng_next();
                            if (mode == 0) chosen[i] = ((r & 3) == 0);
                            else if (mode == 3) chosen[i] = (r & 1);
                            else chosen[i] = ((r % 3) == 0);
                        }
                        long long score = 0;
                        // Violations are more important: satisfying one kills a bad unique rep.
                        for (const auto &vg : viols) {
                            // Need S exclude vg's rep members and include at least one extra.
                            bool ok = true;
                            if (vg.rsz >= 1 && chosen[posActive[vg.ra]]) ok = false;
                            if (vg.rsz == 2 && chosen[posActive[vg.rb]]) ok = false;
                            if (ok) {
                                bool hit = false;
                                for (int e : vg.extras) if (chosen[posActive[e]]) { hit = true; break; }
                                if (hit) score += 1000000000LL;
                            }
                        }
                        for (const auto &ai : ambs) {
                            int c0 = 0, c1 = 0;
                            for (const auto &rp : ai.reps) {
                                int pred = 0;
                                if (rp.sz == 1) pred = chosen[posActive[rp.a]];
                                else pred = chosen[posActive[rp.a]] | chosen[posActive[rp.b]];
                                if (pred) ++c1; else ++c0;
                            }
                            if (c0 > 0 && c1 > 0) {
                                // expected number of eliminated reps if the true rep is uniform
                                score += (2LL * c0 * c1 * 1000) / (c0 + c1);
                            }
                        }
                        if (score > bestScore) {
                            bestScore = score;
                            bestChosen = chosen;
                        }
                    }
                    if (bestScore > 0) {
                        for (int i = 0; i < m; ++i) if (bestChosen[i]) S.push_back(active[i]);
                        if (!S.empty()) targeted = true;
                    }
                }
            }
            if (!targeted) {
                for (int v : active) {
                    if ((int)(rng_next() % 3) == 0) S.push_back(v);
                }
            }
            if (S.empty()) {
                // Retry selection to avoid completely empty query
                continue;
            }
            string resp = askQuery(S);
            u128 bitmask = (u128)1 << t;
            for (int v : S) code[v] |= bitmask;
            for (int v : active) if (resp[v] == '1') sig[v] |= bitmask;
            ++t;
            ++extra;
        }
        if (aborted) break;

        // Re-decode final with the ready state (already filled by last check if ready;
        // ensure neigh corresponds to final state)
        if (!decodeAtMost2(active, code, sig, t, t1, w1, neigh)) {
            // Should not happen
            aborted = true;
            break;
        }

        // Remove all vertices with a unique representation (degree <=2); keep high degree.
        vector<int> nextActive;
        nextActive.reserve(m);
        for (int i = 0; i < m; ++i) {
            int v = active[i];
            bool isDecoded;
            if (sig[v] == 0) isDecoded = true;
            else isDecoded = !neigh[i].empty();
            // Note: if sig[v]!=0 and no representation -> unresolved high-degree.
            if (isDecoded) {
                inActive[v] = 0;
                if (!neigh[i].empty()) {
                    if (neigh[i].size() == 1) addEdge(v, neigh[i][0]);
                    else if (neigh[i].size() == 2) {
                        addEdge(v, neigh[i][0]);
                        addEdge(v, neigh[i][1]);
                    }
                }
            } else {
                nextActive.push_back(v);
            }
        }
        active.swap(nextActive);
    }

    if (!aborted) repairForest();
    if (aborted || !validateTree() || !validateAgainstHistory()) {
        bruteSolve();
    }

    cout << "!\n";
    for (auto &e : finalEdges) {
        cout << e.first + 1 << ' ' << e.second + 1 << '\n';
    }
    cout << flush;
    return 0;
}

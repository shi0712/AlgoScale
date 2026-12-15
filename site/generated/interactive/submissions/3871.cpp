// Automatized Mineral Classification
// ----------------------------------
// The belt is a FIFO queue of minerals; after every operation we learn the number of
// distinct classes currently on it.  Hence
//   * pushing x into a belt whose contents are a transversal (at most one element per
//     class) tells us whether class(x) is already represented on the belt;
//   * popping the oldest element x tells us whether class(x) still occurs later on the
//     belt (i.e. whether x was the last occurrence of its class there).
//
// Strategy
//   1) Push 1..N: first-occurrence elements R form a transversal of all K classes,
//      the remaining ones (D) are duplicates.  K==1 or K==N is answered immediately.
//   2) Every duplicate has to be assigned to its class.  We repeatedly
//        - sweep a set of unclassified elements (push all, pop all) to obtain the
//          "first occurrences" T and "last occurrences" L, both transversals, and
//          match them against a transversal of candidate classes;
//        - to reach a high coverage per sweep the remaining elements are processed in
//          randomly shuffled chunks of ~3*(#candidate classes) elements;
//        - very small candidate sets use a cheap per-element scan (with a frequency
//          ordered candidate list) and two classes use a pure adjacent-comparison chain.
//      "matchTransversal" is a level-wise binary search: all elements of a group are
//      tested against the union of the first halves of their candidate ranges, so a
//      single sweep handles every group at once.  Consecutive levels are chained
//      (the belt state of one level is reused by the next one) and small batches fall
//      back to a linear scan.
#include <bits/stdc++.h>
using namespace std;

// ---------------------------------------------------------------- belt access
static deque<int> blt;   // exact belt contents (queue)
static int cntNow = 0;   // current number of distinct classes on the belt

// push id; returns true iff the number of distinct classes increased
static inline bool qpush(int id) {
    printf("+ %d\n", id);
    fflush(stdout);
    int c;
    if (scanf("%d", &c) != 1) exit(0);
    bool inc = (c > cntNow);
    cntNow = c;
    blt.push_back(id);
    return inc;
}

// pop the oldest element; returns true iff the number of distinct classes decreased
static inline bool qpop() {
    printf("-\n");
    fflush(stdout);
    int c;
    if (scanf("%d", &c) != 1) exit(0);
    bool dec = (c < cntNow);
    cntNow = c;
    blt.pop_front();
    return dec;
}

static inline void clearBelt() {
    while (!blt.empty()) qpop();
}

// ---------------------------------------------------------------- state
static vector<int> classOf;   // final class label of every mineral
static vector<int> matchOf;   // scratch: matchOf[x] = candidate matched to x
static mt19937 solverRng(712367821u);

static inline int ceilLg(int x) {   // ceil(log2(x)) for x >= 1
    int r = 0, p = 1;
    while (p < x) { p <<= 1; r++; }
    return r;
}

// rough cost (in belt operations) of matching a elements against s candidates
static double levelMatchCost(int a, int s) {
    if (a <= 0 || s <= 1) return 0;
    return (double)ceilLg(s) * ((double)a + 0.8 * (double)s);
}

// linear scan of one element x against the transversal S[lo..hi)
static void linearMatchOne(int x, const vector<int>& S, int lo, int hi) {
    qpush(x);
    for (int i = lo; i < hi; i++) {
        bool inc = qpush(S[i]);
        if (!inc) { matchOf[x] = S[i]; break; }
    }
    clearBelt();
}

// Match the transversal X against the transversal S; every class of X occurs in S.
// For each x in X, matchOf[x] is set to the element of S of the same class.
// The belt must be empty on entry and is empty on exit.
static void matchTransversal(const vector<int>& X, const vector<int>& S) {
    if (X.empty()) return;
    int s = (int)S.size();
    if (s == 1) {
        for (int x : X) matchOf[x] = S[0];
        return;
    }
    int a = (int)X.size();

    // If X is much smaller than S, first find out which candidates are matched at all.
    double linCost = (double)a * (s + 3), lvlCost = levelMatchCost(a, s);
    double preCost = 2.0 * (a + s) + levelMatchCost(a, a);
    if (preCost < min(linCost, lvlCost)) {
        for (int x : X) qpush(x);                 // belt = X
        vector<int> act;
        for (int i = 0; i < s; i++) {             // S is a transversal -> clean bits
            bool inc = qpush(S[i]);
            if (!inc) act.push_back(S[i]);
        }
        clearBelt();
        matchTransversal(X, act);                 // |act| <= |X|, so no further recursion
        return;
    }

    int n = a;
    vector<int> lo(n, 0), hi(n, s);
    vector<int> active(n);
    iota(active.begin(), active.end(), 0);
    vector<int> nact, nact2;

    while (!active.empty()) {
        // all active ranges have the same length (they started at [0,s) and are halved)
        vector<pair<pair<int, int>, int>> iv;
        iv.reserve(active.size());
        double sumRange = 0;
        for (int i : active) {
            iv.push_back({{lo[i], hi[i]}, (lo[i] + hi[i]) / 2});
            sumRange += (hi[i] - lo[i]);
        }
        sort(iv.begin(), iv.end());
        iv.erase(unique(iv.begin(), iv.end()), iv.end());
        int maxRange = iv[0].first.second - iv[0].first.first;
        int mH = 0;
        for (auto& kv : iv) mH += kv.second - kv.first.first;

        double estLinear = sumRange + 3.0 * active.size();
        double estLevel = (double)ceilLg(maxRange) * (2.0 * active.size() + 1.5 * mH);
        if (estLinear < estLevel) {               // cheaper to scan remaining ranges
            for (int i : active) linearMatchOne(X[i], S, lo[i], hi[i]);
            return;
        }

        // tested set for this level: union of the first halves of the active ranges
        vector<int> H;
        H.reserve(mH);
        for (auto& kv : iv)
            for (int p = kv.first.first; p < kv.second; p++) H.push_back(p);
        sort(H.begin(), H.end());

        // ---- phase A: belt = [H]  ->  push X (bits), pop H
        for (int p : H) qpush(S[p]);
        for (int i : active) {
            int mid = (lo[i] + hi[i]) / 2;
            bool inc = qpush(X[i]);
            if (!inc) hi[i] = mid; else lo[i] = mid;
        }
        for (size_t t = 0; t < H.size(); t++) qpop();   // belt = active X elements
        nact.clear();
        for (int i : active) {
            if (hi[i] - lo[i] == 1) matchOf[X[i]] = S[lo[i]];
            else nact.push_back(i);
        }
        if (nact.empty()) { clearBelt(); return; }

        // ---- phase B (chained): build next level's set, push it, then pop X
        iv.clear();
        for (int i : nact) iv.push_back({{lo[i], hi[i]}, (lo[i] + hi[i]) / 2});
        sort(iv.begin(), iv.end());
        iv.erase(unique(iv.begin(), iv.end()), iv.end());
        vector<int> H2;
        for (auto& kv : iv)
            for (int p = kv.first.first; p < kv.second; p++) H2.push_back(p);
        sort(H2.begin(), H2.end());
        for (int p : H2) qpush(S[p]);             // belt = [active X, H2]
        for (int i : active) {                    // pop X: bit = class(X[i]) in H2 ?
            bool dec = qpop();
            if (hi[i] - lo[i] == 1) continue;     // already resolved, just remove it
            int mid = (lo[i] + hi[i]) / 2;
            if (!dec) hi[i] = mid; else lo[i] = mid;
        }
        // belt = [H2]; commit results of this level
        for (int i : active)
            if (hi[i] - lo[i] == 1) matchOf[X[i]] = S[lo[i]];
        nact2.clear();
        for (int i : active)
            if (hi[i] - lo[i] > 1) nact2.push_back(i);
        if (nact2.empty()) { clearBelt(); return; }
        for (size_t t = 0; t < H2.size(); t++) qpop();   // back to an empty belt
        active.swap(nact2);
    }
}

// Per-element linear scan of every element of cur against the transversal cand.
static void scanAll(const vector<int>& cur, vector<int>& cand) {
    int s = (int)cand.size();
    vector<int> freq(s, 0);
    vector<int> ord(s);
    iota(ord.begin(), ord.end(), 0);
    vector<int> Sv(s);
    for (int x : cur) {
        // try frequent classes first
        sort(ord.begin(), ord.end(), [&](int aa, int bb) { return freq[aa] > freq[bb]; });
        for (int i = 0; i < s; i++) Sv[i] = cand[ord[i]];
        qpush(x);
        int found = 0;
        for (int i = 0; i < s; i++) {
            bool inc = qpush(Sv[i]);
            if (!inc) { found = i; break; }
        }
        classOf[x] = classOf[Sv[found]];
        freq[ord[found]]++;
        clearBelt();
    }
}

// Two classes: walk along cur comparing adjacent elements (2 operations per element).
static void chain2(const vector<int>& cur, const vector<int>& cand) {
    int m = (int)cur.size();
    if (m == 0) return;
    {
        int x = cur[0];
        linearMatchOne(x, cand, 0, (int)cand.size());
        classOf[x] = classOf[matchOf[x]];
    }
    qpush(cur[0]);
    for (int i = 1; i < m; i++) {
        bool inc = qpush(cur[i]);   // inc -> different class than cur[i-1]
        qpop();                     // belt = [cur[i]]
        if (!inc) classOf[cur[i]] = classOf[cur[i - 1]];
        else {
            int other = (classOf[cur[i - 1]] == classOf[cand[0]]) ? cand[1] : cand[0];
            classOf[cur[i]] = classOf[other];
        }
    }
    clearBelt();
}

// ---------------------------------------------------------------- solver
static const int CHUNK_MUL = 3;   // chunk size = CHUNK_MUL * (#candidate classes)
static const int SCAN_MAX_S = 8;  // use per-element scan for <= this many candidates

static void solve(int n) {
    classOf.assign(n + 1, 0);
    matchOf.assign(n + 1, 0);

    // Phase 1: push 1..N and split into first occurrences (reps) and duplicates (dups)
    vector<int> reps, dups;
    reps.reserve(n);
    dups.reserve(n);
    for (int i = 1; i <= n; i++) {
        bool inc = qpush(i);
        if (inc) reps.push_back(i);
        else dups.push_back(i);
    }
    int K = (int)reps.size();
    if (K == n) {                      // all classes singleton
        for (int i = 1; i <= n; i++) classOf[i] = i;
        return;
    }
    if (K == 1) {                      // everything in one class
        for (int i = 1; i <= n; i++) classOf[i] = 1;
        return;
    }
    clearBelt();
    for (int r : reps) classOf[r] = r;

    // Phase 2: assign every duplicate to its class representative
    vector<int> cur = dups;
    vector<int> cand = reps;
    shuffle(cur.begin(), cur.end(), solverRng);

    while (!cur.empty()) {
        if (cand.size() == 1) {                 // single remaining class
            for (int x : cur) classOf[x] = classOf[cand[0]];
            break;
        }
        int s = (int)cand.size();
        int m = (int)cur.size();
        if (s == 2) { chain2(cur, cand); break; }
        if (s <= SCAN_MAX_S) { scanAll(cur, cand); break; }

        // one round: sweep cur, classify firsts and lasts, tighten cand
        vector<int> rem;
        {
            vector<char> isFirst(m), isLast(m);
            for (int i = 0; i < m; i++) isFirst[i] = qpush(cur[i]);
            for (int i = 0; i < m; i++) isLast[i] = qpop();
            vector<int> T, L2;
            for (int i = 0; i < m; i++) if (isFirst[i]) T.push_back(cur[i]);
            for (int i = 0; i < m; i++) if (isLast[i] && !isFirst[i]) L2.push_back(cur[i]);
            for (int i = 0; i < m; i++) if (!isFirst[i] && !isLast[i]) rem.push_back(cur[i]);
            if (!T.empty()) {
                matchTransversal(T, cand);
                for (int x : T) classOf[x] = classOf[matchOf[x]];
            }
            if (!L2.empty()) {
                matchTransversal(L2, cand);
                for (int x : L2) classOf[x] = classOf[matchOf[x]];
            }
            cand = T;                          // tight transversal of the active classes
        }

        // remaining elements: process in balanced shuffled chunks
        shuffle(rem.begin(), rem.end(), solverRng);
        int s2 = (int)cand.size();
        int chunkTarget = max(1, s2 * CHUNK_MUL);
        int remn = (int)rem.size();
        int nCh = (remn + chunkTarget - 1) / max(1, chunkTarget);
        int chunk = (nCh > 0) ? (remn + nCh - 1) / nCh : 1;
        if (chunk < 1) chunk = 1;

        vector<int> nxt;
        for (int st = 0; st < remn; st += chunk) {
            int en = min(remn, st + chunk);
            int len = en - st;
            vector<char> f(len), l(len);
            for (int i = 0; i < len; i++) f[i] = qpush(rem[st + i]);
            for (int i = 0; i < len; i++) l[i] = qpop();
            vector<int> Tc, Lc;
            for (int i = 0; i < len; i++) if (f[i]) Tc.push_back(rem[st + i]);
            for (int i = 0; i < len; i++) if (l[i] && !f[i]) Lc.push_back(rem[st + i]);
            for (int i = 0; i < len; i++) if (!f[i] && !l[i]) nxt.push_back(rem[st + i]);
            if (!Tc.empty()) {
                matchTransversal(Tc, cand);
                for (int x : Tc) classOf[x] = classOf[matchOf[x]];
            }
            if (!Lc.empty()) {
                matchTransversal(Lc, cand);
                for (int x : Lc) classOf[x] = classOf[matchOf[x]];
            }
        }
        cur.swap(nxt);
    }
}

int main() {
    int n;
    if (scanf("%d", &n) != 1) return 0;
    solve(n);
    map<int, vector<int>> grp;
    for (int i = 1; i <= n; i++) grp[classOf[i]].push_back(i);
    printf("! %d\n", (int)grp.size());
    for (auto& kv : grp) {
        printf("%d", (int)kv.second.size());
        for (int x : kv.second) printf(" %d", x);
        printf("\n");
    }
    fflush(stdout);
    return 0;
}

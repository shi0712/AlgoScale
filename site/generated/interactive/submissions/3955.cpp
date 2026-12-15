// Slot Machine - interactive
//
// Model: n wheels each at an unknown position in Z_n.  The judge reports the
// number of distinct visible symbols, which equals the number of distinct
// positions currently occupied by the wheels.
//
// Key facts used:
//  * Rotating one wheel changes the distinct count by -1, 0 or +1 only.
//  * Sweeping the reference wheel (rotating it by +1 repeatedly) reveals the
//    whole occupied-position set relative to the reference wheel.  Moreover the
//    observations along the sweep are simply
//        k(y) = m + [ y not in O ]
//    where O is the (fixed) set of positions occupied by all other wheels and
//    m = |O|.  Because k at y=0 is known, m is one of {k0-1, k0}, and the sweep
//    can stop as soon as O is determined (including by inference).
//  * For a single unidentified wheel we keep the hypothesis set
//    (x, unique?) where x in S is the wheel's position at the start of probing
//    and "unique" tells whether another wheel shares x.  The other wheels never
//    move while we probe, so each hypothesis gives exact predictions for every
//    candidate rotation.  A greedy expected-cost split identifies the wheel
//    (and can steer it onto the merge anchor) using one action per probe.
//  * Wheels already identified are merged onto a single anchor position, which
//    shrinks the occupied set during the run and makes later probes cheaper.
//  * If the occupied set is structurally bad for probing (e.g. a coset or a
//    near-full set), a few blind rotations plus one extra sweep reshuffle the
//    occupied set so that probing becomes efficient again.

#include <bits/stdc++.h>
using namespace std;

struct Hypothesis {
    int x;  // position of this wheel when probing started (in ref frame)
    int u;  // 0 = unique at x, 1 = shared with another wheel at x
};

struct Solver {
    int n;
    int curK = 0;
    bool finished = false;
    function<int(int, int)> emit;  // rotate wheel i by t, returns new k

    vector<char> occ;      // occupied positions, relative to reference wheel (at 0)
    vector<int> pos;       // current positions of known wheels (-1 unknown)
    vector<int> cntKnown;  // number of known wheels at each position
    int numKnown = 0;
    int anchor = 0;        // target position where identified wheels are merged

    // tunables
    static const int EST_TH = 12;   // estimated probes above which we reshuffle
    static const int EST_GOOD = 6;  // probes we consider cheap
    static const int PERT_M = 12;   // blind rotations per reshuffle
    static const int MAX_PERT = 1;  // number of reshuffles

    int pertCount = 0;
    unsigned pertSeed = 987654321u;

    void doMove(int i, int t) {
        if (finished) return;
        int nk = emit(i, t);
        curK = nk;
        if (nk == 1) finished = true;
    }

    int pc(const vector<char>& s) {
        int c = 0;
        for (char v : s) c += v;
        return c;
    }

    // ---------------- symmetry handling ----------------

    vector<int> sym(const vector<char>& s) {
        vector<int> res;
        for (int h = 0; h < n; h++) {
            bool ok = true;
            for (int i = 0; i < n; i++) {
                if (s[i] != s[(i + h) % n]) { ok = false; break; }
            }
            if (ok) res.push_back(h);
        }
        return res;
    }

    // Occupied set after rotating the reference wheel by t, if the reference
    // wheel was unique (refUnique=true) or shared with others (false).
    vector<char> makeNewS(const vector<char>& S0, bool refUnique, int t) {
        vector<char> ns(n, 0);
        for (int i = 0; i < n; i++) {
            if (!S0[i]) continue;
            if (refUnique && i == 0) continue;
            ns[(i - t + n) % n] = 1;
        }
        ns[0] = 1;
        return ns;
    }

    void breakSymmetry() {
        for (int iter = 0; iter < 60 && !finished; iter++) {
            vector<int> G = sym(occ);
            if (G.size() == 1) return;
            int bestT = -1, bestScore1 = INT_MAX, bestScore2 = INT_MAX;
            for (int t = 1; t < n; t++) {
                vector<char> A = makeNewS(occ, true, t);
                vector<char> B = makeNewS(occ, false, t);
                int s1 = max((int)sym(A).size(), (int)sym(B).size());
                int s2 = max(pc(A), pc(B));
                if (s1 < bestScore1 || (s1 == bestScore1 && s2 < bestScore2)) {
                    bestScore1 = s1; bestScore2 = s2; bestT = t;
                }
            }
            if (bestT == -1) return;
            vector<char> A = makeNewS(occ, true, bestT);
            vector<char> B = makeNewS(occ, false, bestT);
            doMove(0, bestT);
            if (finished) return;
            vector<char> actual;
            if (A == B) actual = A;
            else if (curK == pc(A)) actual = A;
            else actual = B;
            occ = actual;
            if (numKnown == 1) anchor = 0;
            else anchor = (anchor - bestT + n) % n;
            for (int i = 1; i < numKnown; i++)
                if (pos[i] >= 0) pos[i] = (pos[i] - bestT + n) % n;
            pos[0] = 0;
            cntKnown.assign(n, 0);
            for (int i = 0; i < numKnown; i++)
                if (pos[i] >= 0) cntKnown[pos[i]]++;
        }
    }

    // ---------------- sweep of the reference wheel ----------------

    // Moves the reference wheel by +1 repeatedly until the occupied set of the
    // other wheels (relative to the initial reference position) is determined.
    // Then converts occ to the new reference frame and updates known positions.
    void sweepLearn() {
        vector<int> kval(n, -1);
        int k0 = curK;
        kval[0] = k0;
        int y = 0;
        vector<char> Oabs(n, 0);
        while (true) {
            int obs = y + 1;
            int U = n - obs;

            // Hypothesis A: m = k0-1 (reference wheel was unique at start)
            bool feasA = true, uniqA = false;
            vector<char> candA(n, 0);
            int mA = k0 - 1;
            if (mA < 0) feasA = false;
            else {
                int cntO = 0;
                for (int t = 0; t <= y; t++) {
                    if (kval[t] == mA) { candA[t] = 1; cntO++; }
                    else if (kval[t] == k0) candA[t] = 0;
                    else { feasA = false; break; }
                }
                if (feasA) {
                    int need = mA - cntO;
                    if (need < 0 || need > U) feasA = false;
                    else if (need == 0) uniqA = true;
                    else if (need == U) {
                        uniqA = true;
                        for (int t = y + 1; t < n; t++) candA[t] = 1;
                    }
                }
            }

            // Hypothesis B: m = k0 (reference wheel was shared at start)
            bool feasB = true, uniqB = false;
            vector<char> candB(n, 0);
            int mB = k0;
            {
                int cntO = 0;
                for (int t = 0; t <= y; t++) {
                    if (kval[t] == mB) { candB[t] = 1; cntO++; }
                    else if (kval[t] == mB + 1) candB[t] = 0;
                    else { feasB = false; break; }
                }
                if (feasB) {
                    int need = mB - cntO;
                    if (need < 0 || need > U) feasB = false;
                    else if (need == 0) uniqB = true;
                    else if (need == U) {
                        uniqB = true;
                        for (int t = y + 1; t < n; t++) candB[t] = 1;
                    }
                }
            }

            bool done = false;
            if (feasA && feasB) {
                if (uniqA && uniqB && candA == candB) { Oabs = candA; done = true; }
            } else if (feasA && uniqA) { Oabs = candA; done = true; }
            else if (feasB && uniqB) { Oabs = candB; done = true; }
            if (done) break;
            if (y == n - 1) {
                Oabs = feasA ? candA : candB;
                break;
            }
            y++;
            doMove(0, 1);
            if (finished) return;
            kval[y] = curK;
        }
        vector<char> newo(n, 0);
        for (int t = 0; t < n; t++)
            if (Oabs[t]) newo[(t - y + n) % n] = 1;
        newo[0] = 1;
        occ = newo;
        for (int i = 1; i < numKnown; i++)
            if (pos[i] >= 0) pos[i] = (pos[i] - y + n) % n;
        pos[0] = 0;
        if (numKnown == 1) anchor = 0;
        else anchor = (anchor - y + n) % n;
        cntKnown.assign(n, 0);
        for (int i = 0; i < numKnown; i++)
            if (pos[i] >= 0) cntKnown[pos[i]]++;
    }

    // ---------------- estimate probing cost ----------------

    // Worst-case number of probes needed to identify a wheel under the greedy
    // strategy, capped at cap+1.
    int estProbes(const vector<char>& S, int k0, const vector<int>& ck,
                  int R, int Z, int cap) {
        vector<Hypothesis> H;
        for (int x = 0; x < n; x++) {
            if (!S[x]) continue;
            int c = ck[x];
            if (c == 0) {
                if (R - 1 >= Z - 1) H.push_back({x, 0});
                if (R - 1 >= Z) H.push_back({x, 1});
            } else {
                if (R - 1 >= Z) H.push_back({x, 1});
            }
        }
        if (H.empty()) {
            for (int x = 0; x < n; x++)
                if (S[x]) { H.push_back({x, 0}); H.push_back({x, 1}); }
        }
        int T = 0, steps = 0;
        while (H.size() > 1 && steps <= cap) {
            int bestT = -1;
            long long bestScore = LLONG_MAX;
            for (int t = 1; t < n; t++) {
                int cc[64];
                for (int i = 0; i <= n; i++) cc[i] = 0;
                for (auto &h : H) {
                    int oz = k0 - (h.u == 0 ? 1 : 0);
                    int p = (h.x + T + t) % n;
                    bool inO = (h.u == 0) ? (S[p] && p != h.x) : (bool)S[p];
                    cc[oz + (inO ? 0 : 1)]++;
                }
                int mx = 0;
                long long sq = 0;
                for (int i = 0; i <= n; i++) {
                    mx = max(mx, cc[i]);
                    sq += 1LL * cc[i] * cc[i];
                }
                long long score = (long long)mx * 1000000LL + sq;
                if (score < bestScore) { bestScore = score; bestT = t; }
            }
            if (bestT == -1) break;
            T = (T + bestT) % n;
            steps++;
            int cc[64];
            for (int i = 0; i <= n; i++) cc[i] = 0;
            vector<int> preds(H.size());
            for (size_t i = 0; i < H.size(); i++) {
                auto &h = H[i];
                int oz = k0 - (h.u == 0 ? 1 : 0);
                int p = (h.x + T) % n;
                bool inO = (h.u == 0) ? (S[p] && p != h.x) : (bool)S[p];
                int pred = oz + (inO ? 0 : 1);
                preds[i] = pred;
                cc[pred]++;
            }
            int bestP = -1, bcnt = -1;
            for (int i = 0; i <= n; i++)
                if (cc[i] > bcnt) { bcnt = cc[i]; bestP = i; }
            vector<Hypothesis> H2;
            for (size_t i = 0; i < H.size(); i++)
                if (preds[i] == bestP) H2.push_back(H[i]);
            H.swap(H2);
        }
        return steps;
    }

    // If probing the next wheel is estimated to be expensive, reshuffle the
    // unprocessed wheels with a few blind rotations and re-learn the occupied
    // set with one sweep.
    bool perturbIfBad(int j, int k0, int R, int Z) {
        if (MAX_PERT <= 0) return false;
        while (!finished && pertCount < MAX_PERT) {
            int est = estProbes(occ, k0, cntKnown, R, Z, 60);
            int avail = n - j;
            if (avail < 2) return false;
            if (est <= EST_TH) return false;
            long long gain = 1LL * avail * (est - EST_GOOD);
            long long cost = 1LL * PERT_M + n;
            if (gain <= cost) return false;
            int m = min(avail, PERT_M);
            pertCount++;
            for (int r = 0; r < m && !finished; r++) {
                pertSeed = pertSeed * 1103515245u + 12345u;
                int w = j + (int)((pertSeed >> 8) % (unsigned)avail);
                pertSeed = pertSeed * 1103515245u + 12345u;
                int t = 1 + (int)((pertSeed >> 8) % (unsigned)(n - 1));
                doMove(w, t);
            }
            if (finished) return true;
            sweepLearn();
            k0 = curK;
            int Z2 = 0;
            for (int y = 0; y < n; y++)
                if (occ[y] && cntKnown[y] == 0) Z2++;
            Z = Z2;
        }
        return finished;
    }

    // ---------------- initialisation ----------------

    void init(int n_, int k_, function<int(int, int)> emit_) {
        n = n_;
        curK = k_;
        emit = emit_;
        occ.assign(n, 0);
        pos.assign(n, -1);
        cntKnown.assign(n, 0);
        pos[0] = 0;
        cntKnown[0] = 1;
        numKnown = 1;
        anchor = 0;
        if (curK == 1) { finished = true; return; }
        if (k_ == n) {
            // All wheels unique and every position occupied.  One rotation
            // merges the reference wheel into another position and gives us
            // the exact occupied set.
            doMove(0, 1);
            if (finished) return;
            occ.assign(n, 1);
            occ[(n - 1) % n] = 0;
            return;
        }
        sweepLearn();
    }

    // ---------------- main solution ----------------

    void solve() {
        if (finished || curK == 1) return;
        breakSymmetry();
        if (finished) return;

        for (int j = 1; j < n && !finished; j++) {
            if (curK == 1) { finished = true; break; }
            breakSymmetry();
            if (finished) return;

            {
                int kk = curK, RR = n - numKnown, ZZ = 0;
                for (int y = 0; y < n; y++)
                    if (occ[y] && cntKnown[y] == 0) ZZ++;
                if (perturbIfBad(j, kk, RR, ZZ)) return;
                breakSymmetry();
                if (finished) return;
            }

            vector<char> S0 = occ;
            int k0 = curK;
            int R = n - numKnown;
            int Z = 0;
            for (int y = 0; y < n; y++)
                if (S0[y] && cntKnown[y] == 0) Z++;

            vector<Hypothesis> H;
            for (int x = 0; x < n; x++) {
                if (!S0[x]) continue;
                int ck = cntKnown[x];
                if (ck == 0) {
                    if (R - 1 >= Z - 1) H.push_back({x, 0});
                    if (R - 1 >= Z) H.push_back({x, 1});
                } else {
                    if (R - 1 >= Z) H.push_back({x, 1});
                }
            }
            if (H.empty()) {
                for (int x = 0; x < n; x++)
                    if (S0[x]) { H.push_back({x, 0}); H.push_back({x, 1}); }
            }

            int T = 0;
            while (H.size() > 1 && !finished) {
                int bestT = -1;
                long long bestScore = LLONG_MAX;
                for (int t = 1; t < n; t++) {
                    int cc[64];
                    int anchorCnt[64];
                    for (int i = 0; i <= n; i++) { cc[i] = 0; anchorCnt[i] = 0; }
                    for (auto &h : H) {
                        int oz = k0 - (h.u == 0 ? 1 : 0);
                        int p = (h.x + T + t) % n;
                        bool inO = (h.u == 0) ? (S0[p] && p != h.x) : (bool)S0[p];
                        int pred = oz + (inO ? 0 : 1);
                        cc[pred]++;
                        if (p == anchor) anchorCnt[pred]++;
                    }
                    long long score = 0;
                    for (int i = 0; i <= n; i++) if (cc[i]) {
                        int h = cc[i];
                        long long cost;
                        if (h == 1) {
                            cost = anchorCnt[i] ? 0 : 100;
                        } else {
                            int lg = 0;
                            while ((1 << lg) < h) lg++;
                            cost = 100LL * (2 + lg);
                            if (anchorCnt[i] > 0) cost -= 100 / h;
                        }
                        score += 1LL * h * cost;
                    }
                    if (score < bestScore) { bestScore = score; bestT = t; }
                }
                if (bestT == -1) break;
                T = (T + bestT) % n;
                doMove(j, bestT);
                if (finished) return;
                int obsK = curK;
                vector<Hypothesis> H2;
                for (auto &h : H) {
                    int oz = k0 - (h.u == 0 ? 1 : 0);
                    int p = (h.x + T) % n;
                    bool inO = (h.u == 0) ? (S0[p] && p != h.x) : (bool)S0[p];
                    int pred = oz + (inO ? 0 : 1);
                    if (pred == obsK) H2.push_back(h);
                }
                H.swap(H2);
                if (H.empty()) break;  // cannot happen for a valid configuration
            }
            if (finished) return;

            Hypothesis h = H[0];
            int pcur = (h.x + T) % n;
            // occupied positions of all wheels except j
            vector<char> O = S0;
            if (h.u == 0) O[h.x] = 0;

            // merge this wheel onto the anchor
            if (pcur != anchor) {
                int t = (anchor - pcur + n) % n;
                doMove(j, t);
                if (finished) return;
            }
            vector<char> newOcc = O;
            newOcc[anchor] = 1;
            occ = newOcc;
            pos[j] = anchor;
            cntKnown[anchor]++;
            numKnown++;
        }
        // All non-reference wheels have been merged onto anchor; the reference
        // wheel is still at position 0.  Finish it if needed.
        if (!finished && curK > 1 && anchor != 0) {
            doMove(0, anchor);
        }
    }
};

#ifndef LOCAL_TEST
int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int n, k;
    if (!(cin >> n)) return 0;
    if (!(cin >> k)) return 0;
    Solver solver;
    solver.emit = [&](int i, int t) -> int {
        int ts = t % n;
        if (ts > n / 2) ts -= n;
        cout << (i + 1) << ' ' << ts << '\n';
        cout.flush();
        int nk;
        if (!(cin >> nk)) exit(0);
        return nk;
    };
    solver.init(n, k, solver.emit);
    solver.solve();
    return 0;
}
#endif

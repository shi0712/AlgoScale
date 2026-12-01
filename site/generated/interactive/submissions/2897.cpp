#include <bits/stdc++.h>
using namespace std;

/*
  Interactive RPS vs. one of six hidden deterministic strategies.
  Encoding R=0,P=1,S=2 ; move x beats y  <=>  x == (y+1)%3.
  Feedback is 1 bit ("player" = we won, "ai" = loss OR tie).

  Method: maintain a large library of candidate deterministic bots grouped in
  plausibility tiers. Every round every live candidate predicts the AI move;
  we act on the first non-empty tier but filter ALL tiers against the observed
  bit, so a fallback tier is always up to date. The move is chosen by a cost
  model that trades immediate win probability (wins count toward the streak)
  against information gain and the risk of breaking a long streak.
  Each non-consensus round strictly shrinks the acting tier, so progress is
  guaranteed; on consensus we win deterministically.
  If every candidate dies (bot outside the library) we fall back to uniform
  random play, which still finishes with probability 1.
*/

struct Hyp { int32_t p1; int8_t type; int8_t p2; int8_t lastAi; };

static vector<int8_t> myHist;
static int cntMy[3] = {0, 0, 0};
static int trans[3][3] = {{0,0,0},{0,0,0},{0,0,0}};

static inline int dig(int32_t code, int idx) { while (idx-- > 0) code /= 3; return code % 3; }

static inline int argmaxAll(int tb) {
    int b = 0;
    for (int i = 1; i < 3; i++) {
        if (tb == 0) { if (cntMy[i] > cntMy[b]) b = i; }
        else         { if (cntMy[i] >= cntMy[b]) b = i; }
    }
    return b;
}
static inline int argmaxTrans(int pm, int tb) {
    if (trans[pm][0] + trans[pm][1] + trans[pm][2] == 0) return pm;
    int b = 0;
    for (int i = 1; i < 3; i++) {
        if (tb == 0) { if (trans[pm][i] > trans[pm][b]) b = i; }
        else         { if (trans[pm][i] >= trans[pm][b]) b = i; }
    }
    return b;
}

static int predictH(const Hyp &h) {
    const int t = (int)myHist.size();
    switch (h.type) {
        case 0: return (int)h.p1;                                   // constant
        case 1: return ((int)h.p1 + t) % 3;                         // cycle up
        case 2: return (((int)h.p1 - t) % 3 + 3) % 3;               // cycle down
        case 3: return t == 0 ? (int)h.p1 : (myHist[t-1] + h.p2) % 3; // our last + offset
        case 4: { if (t == 0) return (int)h.p1; int off = h.p2 % 3, tb = h.p2 / 3;
                  return (argmaxAll(tb) + off) % 3; }               // global frequency
        case 5: { if (t == 0) return (int)h.p1; int la = h.lastAi, ml = myHist[t-1];
                  int r = ((la - ml) % 3 + 3) % 3; return (la + dig(h.p2, r)) % 3; }
        case 6: { if (t == 0) return (int)h.p1; int la = h.lastAi, ml = myHist[t-1];
                  int r = ((la - ml) % 3 + 3) % 3; return (ml + dig(h.p2, r)) % 3; }
        case 7: { if (t == 0) return (int)h.p1; int off = h.p2 % 3, tb = h.p2 / 3;
                  return (argmaxTrans(myHist[t-1], tb) + off) % 3; } // order-1 Markov
        case 8: return dig(h.p1, t % (int)h.p2);                    // periodic
        case 9: return t == 0 ? (int)h.p2 : dig(h.p1, myHist[t-1]); // g(our last)
        case 10: return t == 0 ? (int)h.p2 : dig(h.p1, h.lastAi);   // g(its last)
        case 11: { int k = h.p2 / 3, d = h.p2 % 3;                  // delayed mirror
                   if (t < k) return dig(h.p1, t);
                   return (myHist[t-k] + d) % 3; }
        case 12: return t == 0 ? (int)h.p2 : dig(h.p1, myHist[t-1] * 3 + h.lastAi);
        case 13: { if (t == 0) return (int)h.p2 / 3;
                   if (t == 1) return (int)h.p2 % 3;
                   return dig(h.p1, myHist[t-1] * 3 + myHist[t-2]); }
        case 14: { if (t == 0) return (int)h.p1;                    // windowed frequency
                   int off = h.p2 % 3, tmp = h.p2 / 3, tb = tmp % 2, k = tmp / 2;
                   int c[3] = {0,0,0};
                   int st = t - k; if (st < 0) st = 0;
                   for (int i = st; i < t; i++) c[myHist[i]]++;
                   int b = 0;
                   for (int i = 1; i < 3; i++) {
                       if (tb == 0) { if (c[i] > c[b]) b = i; }
                       else         { if (c[i] >= c[b]) b = i; }
                   }
                   return (b + off) % 3; }
    }
    return 0;
}

static inline Hyp mk(int p1, int type, int p2) {
    Hyp h; h.p1 = (int32_t)p1; h.type = (int8_t)type; h.p2 = (int8_t)p2; h.lastAi = (int8_t)-1;
    return h;
}

static vector<vector<Hyp>> tiers;

static void buildLibrary() {
    tiers.assign(6, vector<Hyp>());
    // Tier 0: the classics
    for (int c = 0; c < 3; c++) {
        tiers[0].push_back(mk(c, 0, 0));
        tiers[0].push_back(mk(c, 1, 0));
        tiers[0].push_back(mk(c, 2, 0));
        for (int off = 0; off < 3; off++) tiers[0].push_back(mk(c, 3, off));
    }
    // Tier 1: frequency / Markov / result-reactive
    for (int c = 0; c < 3; c++)
        for (int tb = 0; tb < 2; tb++)
            for (int off = 0; off < 3; off++) {
                tiers[1].push_back(mk(c, 4, tb * 3 + off));
                tiers[1].push_back(mk(c, 7, tb * 3 + off));
            }
    for (int c = 0; c < 3; c++)
        for (int d = 0; d < 27; d++) {
            tiers[1].push_back(mk(c, 5, d));
            tiers[1].push_back(mk(c, 6, d));
        }
    for (int c = 0; c < 3; c++)
        for (int k = 2; k <= 5; k++)
            for (int tb = 0; tb < 2; tb++)
                for (int off = 0; off < 3; off++)
                    tiers[1].push_back(mk(c, 14, (k * 2 + tb) * 3 + off));
    // Tier 2: periodic sequences, g(our last), g(its last)
    for (int p = 1; p <= 6; p++) {
        int lim = 1; for (int i = 0; i < p; i++) lim *= 3;
        for (int code = 0; code < lim; code++) tiers[2].push_back(mk(code, 8, p));
    }
    for (int g = 0; g < 27; g++)
        for (int c = 0; c < 3; c++) {
            tiers[2].push_back(mk(g, 9, c));
            tiers[2].push_back(mk(g, 10, c));
        }
    // Tier 3: delayed mirrors
    for (int k = 1; k <= 6; k++) {
        int lim = 1; for (int i = 0; i < k; i++) lim *= 3;
        for (int code = 0; code < lim; code++)
            for (int d = 0; d < 3; d++) tiers[3].push_back(mk(code, 11, k * 3 + d));
    }
    // Tier 4: arbitrary g(our last, its last)
    for (int g = 0; g < 19683; g++)
        for (int c = 0; c < 3; c++) tiers[4].push_back(mk(g, 12, c));
    // Tier 5: arbitrary g(our last two)
    for (int g = 0; g < 19683; g++)
        for (int c = 0; c < 9; c++) tiers[5].push_back(mk(g, 13, c));
}

static inline double Rfun(long long n, int s) {
    if (s >= 10) return 0.0;
    if (n < 1) n = 1;
    return (double)(10 - s) + 1.5 * (log((double)n) / log(3.0));
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    buildLibrary();
    vector<vector<int8_t>> preds(tiers.size());

    mt19937 rng((uint32_t)chrono::steady_clock::now().time_since_epoch().count() ^ 0x9e3779b9u);

    int streak = 0;
    bool libAlive = true;

    while (true) {
        int actTier = -1;
        if (libAlive) {
            for (size_t i = 0; i < tiers.size(); i++)
                if (!tiers[i].empty()) { actTier = (int)i; break; }
            if (actTier < 0) libAlive = false;
        }

        int m;
        if (libAlive) {
            for (size_t i = 0; i < tiers.size(); i++) {
                preds[i].resize(tiers[i].size());
                for (size_t j = 0; j < tiers[i].size(); j++)
                    preds[i][j] = (int8_t)predictH(tiers[i][j]);
            }
            long long N = (long long)tiers[actTier].size();
            long long c[3] = {0, 0, 0};
            for (int8_t p : preds[actTier]) c[(int)p]++;

            double best = 1e18; int bestM = 0; int ties = 0;
            for (int mm = 0; mm < 3; mm++) {
                long long w = c[(mm + 2) % 3], l = N - w;
                double pw = (double)w / (double)N, pl = (double)l / (double)N;
                double cost = 1.0 + pw * Rfun(w, streak + 1) + pl * Rfun(l, 0);
                if (cost < best - 1e-9) { best = cost; bestM = mm; ties = 1; }
                else if (cost < best + 1e-9) { ties++; if ((int)(rng() % (unsigned)ties) == 0) bestM = mm; }
            }
            m = bestM;
        } else {
            m = (int)(rng() % 3u);
        }

        cout << "RPS"[m] << '\n';
        cout.flush();

        string s;
        if (!(cin >> s)) return 0;
        bool win;
        if (s[0] == 'p' || s[0] == 'P') win = true;
        else if (s[0] == 'a' || s[0] == 'A') win = false;
        else return 0;                       // "-1" or anything unexpected

        if (libAlive) {
            for (size_t i = 0; i < tiers.size(); i++) {
                vector<Hyp> &T = tiers[i];
                vector<int8_t> &P = preds[i];
                size_t wi = 0;
                for (size_t j = 0; j < T.size(); j++) {
                    int a = (int)P[j];
                    bool predWin = (m == (a + 1) % 3);
                    if (predWin != win) continue;
                    T[j].lastAi = (int8_t)a;
                    T[wi++] = T[j];
                }
                T.resize(wi);
            }
        }

        if (!myHist.empty()) trans[myHist.back()][m]++;
        myHist.push_back((int8_t)m);
        cntMy[m]++;

        if (win) { if (++streak == 10) break; }
        else streak = 0;
    }
    return 0;
}

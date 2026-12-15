#include <bits/stdc++.h>
using namespace std;

/* ============================================================
   AI Takeover -- rock/paper/scissors against one of a small set of
   deterministic opponents.  We must win 10 rounds in a row, and we
   want to do it in as few rounds as possible.

   Moves:  0 = R, 1 = P, 2 = S
   beat(x)    = the move that beats x
   lose_to(x) = the move that x beats
   We win a round iff opponent_move == lose_to(our move).

   Feedback: "player" -> we won  (opponent's move known exactly)
             "ai"     -> we did not win (tie or loss), so the opponent's
                         move is one of the other two.

   Strategy: maintain a Bayesian version space over a family of simple
   deterministic opponent programs and play the move minimising the
   expected number of remaining rounds (exact expectimax, memoised).
   The state only needs (time mod 12, our last two moves, version space,
   current winning streak), so the search is small.

   If the version space ever becomes empty (opponent is something the
   model family does not describe), a generic fallback learner takes
   over:  statistics based programs, hidden 2-state machines, and
   generic response tables indexed by (time mod M, our last K moves).
   ============================================================ */

static inline int beat(int x) { return (x + 1) % 3; }
static inline int lose_to(int x) { return (x + 2) % 3; }

/* ---------------- hypothesis families ---------------- */
static const int NFAM = 6;
enum { FAM_CONST = 0, FAM_CBL, FAM_CYC, FAM_PER, FAM_LM, FAM_B2 };
static const int NW = 4;               /* 4 * 64 = 256 >= NHYP */
static const int NHYP_MAX = 256;

struct Pred {
    int fam = 0;
    int c = 0;        /* FAM_CONST                        */
    int init = 0;     /* FAM_CBL / FAM_LM / FAM_B2        */
    int init2 = 0;    /* FAM_B2                           */
    int kind = 0;     /* FAM_CBL/FAM_B2: 0 copy 1 beat 2 lose ; FAM_LM: code */
    int seqlen = 0;   /* FAM_CYC / FAM_PER                */
    int seq[4] = {0, 0, 0, 0};
    double w = 0;
};

static vector<Pred> hyps;
static int NHYP = 0;
static uint64_t fammask[NFAM][NW];
static double famW[NFAM];
static uint64_t pmask[14][3][3][3][NW];  /* [kt-1][l1][l2][opp move][word] */
static int pw3[8] = {1, 3, 9, 27, 81, 243, 729, 2187};

static int seqIdx(int kt, int p) {
    if (kt == 1) return 0;
    if (kt == 2) return 1 % p;
    int tm12 = kt - 3;              /* t mod 12 */
    int x = (tm12 + 11) % 12;       /* (t-1) mod 12 */
    return x % p;
}

static int predict(const Pred &p, int kt, int l1, int l2) {
    switch (p.fam) {
        case FAM_CONST:
            return p.c;
        case FAM_CBL:
            if (kt == 1) return p.init;
            if (p.kind == 1) return beat(l1);
            if (p.kind == 2) return lose_to(l1);
            return l1;
        case FAM_CYC:
        case FAM_PER:
            return p.seq[seqIdx(kt, p.seqlen)];
        case FAM_LM:
            if (kt == 1) return p.init;
            return (p.kind / pw3[l1]) % 3;
        case FAM_B2:
            if (kt == 1) return p.init;
            if (kt == 2) return p.init2;
            if (p.kind == 1) return beat(l2);
            if (p.kind == 2) return lose_to(l2);
            return l2;
    }
    return 0;
}

static void buildHyps() {
    vector<double> famTot(NFAM, 0.0);
    famTot[FAM_CONST] = 0.42;
    famTot[FAM_CBL] = 0.18;
    famTot[FAM_CYC] = 0.18;
    famTot[FAM_PER] = 0.03;
    famTot[FAM_LM] = 0.12;
    famTot[FAM_B2] = 0.07;

    vector<vector<Pred> > fams(NFAM);

    for (int c = 0; c < 3; c++) {
        Pred p; p.fam = FAM_CONST; p.c = c;
        fams[FAM_CONST].push_back(p);
    }
    for (int init = 0; init < 3; init++)
        for (int kind = 0; kind < 3; kind++) {
            Pred p; p.fam = FAM_CBL; p.init = init; p.kind = kind;
            fams[FAM_CBL].push_back(p);
        }
    /* non-constant period 2 */
    for (int a = 0; a < 3; a++)
        for (int b = 0; b < 3; b++)
            if (a != b) {
                Pred p; p.fam = FAM_CYC; p.seqlen = 2; p.seq[0] = a; p.seq[1] = b;
                fams[FAM_CYC].push_back(p);
            }
    /* 3-cycles, both directions */
    for (int a = 0; a < 3; a++)
        for (int d = 1; d <= 2; d++) {
            Pred p; p.fam = FAM_CYC; p.seqlen = 3;
            p.seq[0] = a; p.seq[1] = (a + d) % 3; p.seq[2] = (a + 2 * d) % 3;
            fams[FAM_CYC].push_back(p);
        }
    /* all canonical sequences of period <= 4 */
    for (int len = 1; len <= 4; len++) {
        int total = pw3[len];
        for (int code = 0; code < total; code++) {
            int s[4]; int tmp = code;
            for (int i = 0; i < len; i++) { s[i] = tmp % 3; tmp /= 3; }
            bool canon = true;
            for (int q = 1; q < len && canon; q++) {
                if (len % q) continue;
                bool ok = true;
                for (int i = 0; i < len; i++) if (s[i] != s[i % q]) { ok = false; break; }
                if (ok) canon = false;
            }
            if (!canon) continue;
            Pred p; p.fam = FAM_PER; p.seqlen = len;
            for (int i = 0; i < len; i++) p.seq[i] = s[i];
            fams[FAM_PER].push_back(p);
        }
    }
    /* arbitrary function of our previous move, arbitrary first move */
    for (int init = 0; init < 3; init++)
        for (int code = 0; code < 27; code++) {
            Pred p; p.fam = FAM_LM; p.init = init; p.kind = code;
            fams[FAM_LM].push_back(p);
        }
    /* copy / beat / lose to our move from two rounds ago */
    for (int i1 = 0; i1 < 3; i1++)
        for (int i2 = 0; i2 < 3; i2++)
            for (int kind = 0; kind < 3; kind++) {
                Pred p; p.fam = FAM_B2; p.init = i1; p.init2 = i2; p.kind = kind;
                fams[FAM_B2].push_back(p);
            }

    hyps.clear();
    for (int f = 0; f < NFAM; f++) {
        double w = famTot[f] / (double)fams[f].size();
        famW[f] = w;
        for (size_t i = 0; i < fams[f].size(); i++) {
            Pred p = fams[f][i];
            p.w = w;
            hyps.push_back(p);
        }
    }
    NHYP = (int)hyps.size();
    if (NHYP > NHYP_MAX) abort();

    memset(fammask, 0, sizeof(fammask));
    for (int i = 0; i < NHYP; i++)
        fammask[hyps[i].fam][i >> 6] |= 1ULL << (i & 63);

    memset(pmask, 0, sizeof(pmask));
    for (int kt = 1; kt <= 14; kt++)
        for (int l1 = 0; l1 < 3; l1++)
            for (int l2 = 0; l2 < 3; l2++)
                for (int i = 0; i < NHYP; i++) {
                    int m = predict(hyps[i], kt, l1, l2);
                    pmask[kt - 1][l1][l2][m][i >> 6] |= 1ULL << (i & 63);
                }
}

/* ---------------- belief weights ---------------- */
static inline double wsum(const uint64_t *m) {
    double t = 0;
    for (int f = 0; f < NFAM; f++) {
        int c = __builtin_popcountll(m[0] & fammask[f][0])
              + __builtin_popcountll(m[1] & fammask[f][1])
              + __builtin_popcountll(m[2] & fammask[f][2])
              + __builtin_popcountll(m[3] & fammask[f][3]);
        if (c) t += c * famW[f];
    }
    return t;
}

/* ---------------- expectimax with memoization ---------------- */
struct Key {
    uint64_t m[NW];
    uint32_t misc;
    bool operator==(const Key &o) const {
        return misc == o.misc && m[0] == o.m[0] && m[1] == o.m[1] &&
               m[2] == o.m[2] && m[3] == o.m[3];
    }
};
struct KeyHash {
    size_t operator()(const Key &k) const {
        uint64_t h = 0x9e3779b97f4a7c15ULL ^ (uint64_t)k.misc;
        for (int i = 0; i < NW; i++) {
            uint64_t x = k.m[i] + 0x9e3779b97f4a7c15ULL;
            x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
            x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
            x ^= x >> 31;
            h ^= x + 0x9e3779b97f4a7c15ULL + (h << 6) + (h >> 2);
        }
        return (size_t)h;
    }
};

static unordered_map<Key, double, KeyHash> memo;
static const size_t MEMO_LIMIT = 8000000;

static inline int nextKey(int kt) {
    if (kt == 1) return 2;
    if (kt == 2) return 6;
    return (kt == 14) ? 3 : kt + 1;
}

static inline void mkMisc(Key &k, int kt, int l1, int l2, int streak) {
    k.misc = (uint32_t)kt | ((uint32_t)l1 << 5) | ((uint32_t)l2 << 8) |
             ((uint32_t)streak << 11);
}

static double solve(int kt, int l1, int l2, const uint64_t *S, int streak) {
    Key key;
    for (int i = 0; i < NW; i++) key.m[i] = S[i];
    mkMisc(key, kt, l1, l2, streak);
    unordered_map<Key, double, KeyHash>::iterator it = memo.find(key);
    if (it != memo.end()) return it->second;

    double probs[3];
    uint64_t tmp[NW];
    for (int mm = 0; mm < 3; mm++) {
        for (int i = 0; i < NW; i++) tmp[i] = S[i] & pmask[kt - 1][l1][l2][mm][i];
        probs[mm] = wsum(tmp);
    }
    int nz = 0, only = -1;
    for (int mm = 0; mm < 3; mm++) if (probs[mm] > 0) { nz++; only = mm; }
    double res;
    if (nz <= 1) {
        res = (double)(10 - streak);
        (void)only;
    } else if (memo.size() > MEMO_LIMIT) {
        res = (double)(10 - streak) + 6.0;      /* safety valve */
    } else {
        double tot = probs[0] + probs[1] + probs[2];
        double best = 1e18;
        int nkt = nextKey(kt);
        for (int mm = 0; mm < 3; mm++) {
            if (probs[mm] <= 0) continue;
            int x = beat(mm);
            double p = probs[mm] / tot;
            uint64_t Sw[NW], Sl[NW];
            for (int i = 0; i < NW; i++) {
                Sw[i] = S[i] & pmask[kt - 1][l1][l2][mm][i];
                Sl[i] = S[i] & ~pmask[kt - 1][l1][l2][mm][i];
            }
            double cost = 1.0;
            if (streak + 1 < 10) cost += p * solve(nkt, x, l1, Sw, streak + 1);
            cost += (1.0 - p) * solve(nkt, x, l1, Sl, 0);
            if (cost < best) best = cost;
        }
        res = best;
    }
    memo.emplace(key, res);
    return res;
}

static int policy(int kt, int l1, int l2, const uint64_t *S, int streak) {
    double probs[3];
    uint64_t tmp[NW];
    for (int mm = 0; mm < 3; mm++) {
        for (int i = 0; i < NW; i++) tmp[i] = S[i] & pmask[kt - 1][l1][l2][mm][i];
        probs[mm] = wsum(tmp);
    }
    int nz = 0, only = -1;
    for (int mm = 0; mm < 3; mm++) if (probs[mm] > 0) { nz++; only = mm; }
    if (nz <= 1) return beat(only < 0 ? 0 : only);
    double tot = probs[0] + probs[1] + probs[2];
    double best = 1e18;
    int bestx = beat(0);
    int nkt = nextKey(kt);
    for (int mm = 0; mm < 3; mm++) {
        if (probs[mm] <= 0) continue;
        int x = beat(mm);
        double p = probs[mm] / tot;
        uint64_t Sw[NW], Sl[NW];
        for (int i = 0; i < NW; i++) {
            Sw[i] = S[i] & pmask[kt - 1][l1][l2][mm][i];
            Sl[i] = S[i] & ~pmask[kt - 1][l1][l2][mm][i];
        }
        double cost = 1.0;
        if (streak + 1 < 10) cost += p * solve(nkt, x, l1, Sw, streak + 1);
        cost += (1.0 - p) * solve(nkt, x, l1, Sl, 0);
        if (cost < best) { best = cost; bestx = x; }
    }
    return bestx;
}

/* ============================================================
   Fallback engine -- used only when the primary version space is
   empty, i.e. the opponent is nothing like the modelled families.
   ============================================================ */

/* --- tier A: statistics based programs ------------------- */
static const int NKP = 27;
static int kpStyle(int i) { return i / 9; }
static int kpMap(int i) { return (i / 3) % 3; }
static int kpInit(int i) { return i % 3; }

static int statPredict(int style, int map, int init, const vector<int> &mym) {
    if (mym.empty()) return init;
    int cnt[3] = {0, 0, 0}, lastpos[3] = {-1, -1, -1};
    for (int i = 0; i < (int)mym.size(); i++) {
        cnt[mym[i]]++;
        lastpos[mym[i]] = i;
    }
    int best = 0;
    for (int m = 1; m < 3; m++) {
        if (style == 0) {
            if (cnt[m] > cnt[best]) best = m;
        } else if (style == 1) {
            if (cnt[m] > cnt[best] ||
                (cnt[m] == cnt[best] && lastpos[m] > lastpos[best])) best = m;
        } else {
            if (cnt[m] >= cnt[best]) best = m;
        }
    }
    if (map == 1) return beat(best);
    if (map == 2) return lose_to(best);
    return best;
}

/* --- tier B: hidden 2-state machines ---------------------
   hypothesis = (initial "previous move" i0, initial state s0,
                 response table resp[state][last], transition table trans[state][last])
   prediction: pred = resp[state][last], then state = trans[state][last]
   --------------------------------------------------------- */
static const int N2S = 3 * 2 * 729 * 64;    /* 279936 */
static vector<unsigned short> s2R;
static vector<unsigned char> s2T;
static vector<unsigned char> s2State;
static vector<int> s2List;
static bool s2Ready = false;
static unsigned char respDigit[729][6];
static unsigned char transBit[64][6];

static void s2Filter(int last1, int myMove, bool win);

static void s2TablesInit() {
    for (int r = 0; r < 729; r++)
        for (int k = 0; k < 6; k++) respDigit[r][k] = (unsigned char)((r / pw3[k]) % 3);
    for (int tr = 0; tr < 64; tr++)
        for (int k = 0; k < 6; k++) transBit[tr][k] = (unsigned char)((tr >> k) & 1);
}

static void s2Setup(const vector<int> &obsMove, const vector<char> &obsWin) {
    s2R.assign(N2S, 0);
    s2T.assign(N2S, 0);
    s2State.assign(N2S, 0);
    s2List.clear();
    s2List.reserve(N2S);
    for (int idx = 0; idx < N2S; idx++) {
        int rem = idx;
        int tr = rem % 64; rem /= 64;
        int r = rem % 729; rem /= 729;
        int s0 = rem % 2; rem /= 2;
        (void)rem;                 /* = i0 */
        s2R[idx] = (unsigned short)r;
        s2T[idx] = (unsigned char)tr;
        s2State[idx] = (unsigned char)s0;
        s2List.push_back(idx);
    }
    for (size_t i = 0; i < obsMove.size(); i++) {
        int last1 = (i == 0) ? -1 : obsMove[i - 1];
        s2Filter(last1, obsMove[i], obsWin[i] != 0);
    }
    s2Ready = true;
}

static void s2Filter(int last1, int myMove, bool win) {
    int lost = lose_to(myMove);
    size_t w = 0;
    for (size_t i = 0; i < s2List.size(); i++) {
        int idx = s2List[i];
        int l = (last1 < 0) ? (idx / 93312) : last1;
        int st = s2State[idx];
        int pred = respDigit[s2R[idx]][st * 3 + l];
        bool ok = win ? (pred == lost) : (pred != lost);
        if (ok) {
            s2State[idx] = transBit[s2T[idx]][st * 3 + l];
            s2List[w++] = idx;
        }
    }
    s2List.resize(w);
}

static void s2Vote(int last1, int counts[3]) {
    counts[0] = counts[1] = counts[2] = 0;
    for (size_t i = 0; i < s2List.size(); i++) {
        int idx = s2List[i];
        int l = (last1 < 0) ? (idx / 93312) : last1;
        int st = s2State[idx];
        counts[respDigit[s2R[idx]][st * 3 + l]]++;
    }
}

/* --- tier C: generic response tables ---------------------
   opponent move is an unknown function of (t mod M, our last K moves)
   --------------------------------------------------------- */
struct LadderModel {
    int K, M, nctx;
    vector<unsigned char> mask;
    bool alive;
};

static vector<LadderModel> ladder;

static void initLadder() {
    vector<pair<int, int> > pairs;
    static const int maxM[5] = {16, 8, 4, 2, 2};
    for (int K = 0; K <= 4; K++)
        for (int M = 1; M <= maxM[K]; M++)
            pairs.push_back(make_pair(K, M));
    sort(pairs.begin(), pairs.end(), [](const pair<int, int> &a, const pair<int, int> &b) {
        int ca = (a.first + 1) * pw3[a.first] * a.second;
        int cb = (b.first + 1) * pw3[b.first] * b.second;
        if (ca != cb) return ca < cb;
        return a < b;
    });
    ladder.clear();
    for (size_t i = 0; i < pairs.size(); i++) {
        LadderModel mo;
        mo.K = pairs[i].first;
        mo.M = pairs[i].second;
        mo.nctx = (mo.K + 1) * pw3[mo.K] * mo.M;
        mo.mask.assign(mo.nctx, 7);
        mo.alive = true;
        ladder.push_back(mo);
    }
}

static int ctxOf(const LadderModel &mo, int t, const vector<int> &mym) {
    int K = mo.K, M = mo.M;
    int d = (int)mym.size();
    if (d > K) d = K;
    int code = 0;
    for (int i = 1; i <= d; i++) code += mym[mym.size() - i] * pw3[i - 1];
    int idx = d * pw3[K] + code;
    return idx * M + (M > 1 ? (t % M) : 0);
}

/* ------------------------------------------------------------------ */
int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    buildHyps();

    uint64_t S[NW];
    for (int i = 0; i < NW; i++) S[i] = 0;
    for (int i = 0; i < NHYP; i++) S[i >> 6] |= 1ULL << (i & 63);

    vector<char> kpAlive(NKP, 1);
    initLadder();

    vector<int> mym;                 /* our moves so far */
    vector<int> obsMove;
    vector<char> obsWin;
    bool primaryAlive = true;
    int streak = 0;
    int l1 = 0, l2 = 0;

    for (int t = 1;; t++) {
        int kt = (t == 1) ? 1 : (t == 2 ? 2 : 3 + (t % 12));
        int last1 = mym.empty() ? -1 : mym.back();

        int x = 0;
        if (primaryAlive) {
            x = policy(kt, l1, l2, S, streak);
        } else {
            int kpVotes[3] = {0, 0, 0};
            int kpAliveCnt = 0, kpLast = -1;
            bool kpAllSame = true;
            for (int i = 0; i < NKP; i++) {
                if (!kpAlive[i]) continue;
                int pr = statPredict(kpStyle(i), kpMap(i), kpInit(i), mym);
                kpVotes[pr]++;
                kpAliveCnt++;
                if (kpLast < 0) kpLast = pr;
                else if (pr != kpLast) kpAllSame = false;
            }
            int s2Counts[3] = {0, 0, 0};
            int s2AliveCnt = 0, s2Last = -1;
            bool s2AllSame = true;
            if (s2Ready) {
                s2Vote(last1, s2Counts);
                for (int m = 0; m < 3; m++) {
                    s2AliveCnt += s2Counts[m];
                    if (s2Counts[m]) {
                        if (s2Last < 0) s2Last = m;
                        else s2AllSame = false;
                    }
                }
            }
            /* 1) a ladder model that already knows this context */
            int ladConf = -1;
            for (size_t i = 0; i < ladder.size() && ladConf < 0; i++) {
                LadderModel &mo = ladder[i];
                if (!mo.alive) continue;
                int ctx = ctxOf(mo, t, mym);
                unsigned char msk = mo.mask[ctx];
                if (__builtin_popcount((unsigned)msk) == 1) {
                    int m = 0;
                    while (!((msk >> m) & 1)) m++;
                    ladConf = m;
                }
            }
            bool done = false;
            if (ladConf >= 0) { x = beat(ladConf); done = true; }
            if (!done && kpAliveCnt > 0 && kpAllSame) { x = beat(kpLast); done = true; }
            if (!done && s2AliveCnt > 0 && s2AllSame) { x = beat(s2Last); done = true; }
            if (!done && kpAliveCnt > 0) {
                int b = 0;
                for (int m = 1; m < 3; m++) if (kpVotes[m] > kpVotes[b]) b = m;
                x = beat(b); done = true;
            }
            if (!done && s2AliveCnt > 0) {
                int b = 0;
                for (int m = 1; m < 3; m++) if (s2Counts[m] > s2Counts[b]) b = m;
                x = beat(b); done = true;
            }
            if (!done) {
                bool picked = false;
                for (size_t i = 0; i < ladder.size() && !picked; i++) {
                    LadderModel &mo = ladder[i];
                    if (!mo.alive) continue;
                    int ctx = ctxOf(mo, t, mym);
                    unsigned char msk = mo.mask[ctx];
                    int pc = __builtin_popcount((unsigned)msk);
                    if (pc == 0) continue;
                    int m = 0;
                    while (!((msk >> m) & 1)) m++;
                    x = beat(m);
                    picked = true;
                }
                if (!picked) x = (t % 3);
            }
        }

        cout << "RPS"[x] << "\n" << flush;

        string resp;
        if (!(cin >> resp)) return 0;
        bool win = (resp == "player");

        /* primary version space update */
        if (primaryAlive) {
            uint64_t keep[NW];
            int lost = lose_to(x);
            if (win) {
                for (int i = 0; i < NW; i++)
                    keep[i] = S[i] & pmask[kt - 1][l1][l2][lost][i];
            } else {
                for (int i = 0; i < NW; i++)
                    keep[i] = S[i] & ~pmask[kt - 1][l1][l2][lost][i];
            }
            bool any = false;
            for (int i = 0; i < NW; i++) { S[i] = keep[i]; if (S[i]) any = true; }
            if (!any) primaryAlive = false;
        }

        /* fallback bookkeeping */
        for (int i = 0; i < NKP; i++) {
            if (!kpAlive[i]) continue;
            int pr = statPredict(kpStyle(i), kpMap(i), kpInit(i), mym);
            bool ok = win ? (pr == lose_to(x)) : (pr != lose_to(x));
            if (!ok) kpAlive[i] = 0;
        }
        for (size_t i = 0; i < ladder.size(); i++) {
            LadderModel &mo = ladder[i];
            if (!mo.alive) continue;
            int ctx = ctxOf(mo, t, mym);
            unsigned char &msk = mo.mask[ctx];
            if (win) msk &= (unsigned char)(1 << lose_to(x));
            else msk &= (unsigned char)(~(1 << lose_to(x)));
            if (msk == 0) mo.alive = false;
        }
        if (s2Ready) s2Filter(last1, x, win);

        obsMove.push_back(x);
        obsWin.push_back(win ? 1 : 0);
        mym.push_back(x);

        if (!primaryAlive && !s2Ready) {
            s2TablesInit();
            s2Setup(obsMove, obsWin);
        }

        if (win) {
            streak++;
            if (streak >= 10) return 0;
        } else {
            streak = 0;
        }

        l2 = l1;
        l1 = x;
    }
}

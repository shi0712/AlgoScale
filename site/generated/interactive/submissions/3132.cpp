#include <bits/stdc++.h>
using namespace std;

struct Pattern {
    int q = 0, K = 0;
    int l[4]{}, r[4]{};
    int code[16]{};
    bool all1 = false;
    unsigned char goodNo = 0, goodCal = 0, goodInit = 0;
};

struct Option {
    const Pattern* p = nullptr;
    bool cal = false;
    int cost = 0;
    int bound = 0;
};

int n;
vector<int> cand;
vector<unsigned char> stateMask;
vector<Pattern> pats[5][9];
int noMask[5][4], calMask[5][4][2], initMask[5];

int ask(int l, int r) {
    cout << "? " << l << ' ' << r << '\n' << flush;
    int x;
    if (!(cin >> x)) std::exit(0);
    if (x < 0) std::exit(0);
    int len = r - l + 1;
    if (x == len - 1) return 1;
    if (x == len) return 0;
    std::exit(0);
    return 0;
}

void buildAllowed(int q) {
    for (int s = 0; s < 4; s++) {
        int a = s >> 1, b = s & 1;
        for (int p = 0; p < (1 << q); p++) {
            bool ok = true;
            int x2 = a, x1 = b;
            for (int j = 0; j < q; j++) {
                int x = (p >> j) & 1;
                if (x2 == x1 && x1 == x) ok = false;
                x2 = x1;
                x1 = x;
            }
            if (ok) noMask[q][s] |= (1 << p);
            for (int d = 0; d < 2; d++) {
                if (ok && !(x2 == x1 && x1 == d)) {
                    calMask[q][s][d] |= (1 << p);
                }
            }
        }
    }

    for (int p = 0; p < (1 << q); p++) {
        bool ok = true;
        int x2 = -1, x1 = -1;
        for (int j = 0; j < q; j++) {
            int x = (p >> j) & 1;
            if (x2 != -1 && x2 == x1 && x1 == x) ok = false;
            x2 = x1;
            x1 = x;
        }
        if (ok) initMask[q] |= (1 << p);
    }
}

bool cap(const Pattern& p, int mask) {
    int lim = 1 << p.q;
    for (int y = 0; y < lim; y++) {
        int cnt = 0;
        for (int i = 0; i < p.K; i++) {
            if ((mask >> (p.code[i] ^ y)) & 1) cnt++;
        }
        if (cnt > 2) return false;
    }
    return true;
}

void buildPatterns(int q, int K) {
    vector<pair<int, int>> ranges;
    for (int l = 0; l < K; l++) {
        for (int r = l; r < K; r++) ranges.push_back({l, r});
    }

    long long total = 1;
    for (int j = 0; j < q; j++) total *= (long long)ranges.size();
    pats[q][K].reserve((size_t)total);

    vector<int> idx(q, 0);
    while (true) {
        Pattern p;
        p.q = q;
        p.K = K;
        p.all1 = false;
        p.goodNo = p.goodCal = p.goodInit = 0;

        for (int j = 0; j < q; j++) {
            p.l[j] = ranges[idx[j]].first;
            p.r[j] = ranges[idx[j]].second;
            if (p.l[j] == 0 && p.r[j] == K - 1) p.all1 = true;
        }

        for (int i = 0; i < K; i++) {
            int c = 0;
            for (int j = 0; j < q; j++) {
                if (i >= p.l[j] && i <= p.r[j]) c |= (1 << j);
            }
            p.code[i] = c;
        }

        for (int s = 0; s < 4; s++) {
            if (cap(p, noMask[q][s])) p.goodNo |= (1 << s);
            for (int d = 0; d < 2; d++) {
                if (cap(p, calMask[q][s][d])) {
                    p.goodCal |= (1 << (2 * s + d));
                }
            }
        }
        if (cap(p, initMask[q])) p.goodInit = 1;

        pats[q][K].push_back(p);

        int j = q - 1;
        while (j >= 0) {
            idx[j]++;
            if (idx[j] < (int)ranges.size()) break;
            idx[j] = 0;
            j--;
        }
        if (j < 0) break;
    }
}

int calNeed(int uni) {
    int need = 0;
    for (int s = 0; s < 4; s++) {
        if ((uni >> s) & 1) need |= (3 << (2 * s));
    }
    return need;
}

const Pattern* findBest(int q, bool cal, int uni, int N, bool needAllOne) {
    int top = min(N, q == 4 ? 5 : 8);
    for (int K = top; K >= 2; K--) {
        for (const Pattern& p : pats[q][K]) {
            if (!cal && needAllOne && !p.all1) continue;
            if (cal) {
                int need = calNeed(uni);
                if ((p.goodCal & need) == need) return &p;
            } else {
                if ((p.goodNo & uni) == uni) return &p;
            }
        }
    }
    return nullptr;
}

Option makeOption(const Pattern* p, bool cal, int N) {
    Option o;
    o.p = p;
    o.cal = cal;
    o.cost = p->q + (cal ? 1 : 0);
    o.bound = 2 * ((N + p->K - 1) / p->K);
    return o;
}

Option chooseDirect(int uni, int N) {
    Option best;
    for (int q = 2; q <= 4; q++) {
        for (int cal = 0; cal <= 1; cal++) {
            if (q == 2 && !cal) continue;
            const Pattern* p = findBest(q, cal, uni, N, q >= 3);
            if (!p) continue;
            Option o = makeOption(p, cal, N);
            if (!best.p || o.bound < best.bound ||
                (o.bound == best.bound && o.cost < best.cost) ||
                (o.bound == best.bound && o.cost == best.cost && p->K > best.p->K)) {
                best = o;
            }
        }
    }
    return best;
}

Option chooseInit(int N) {
    Option best;
    for (int q = 3; q <= 4; q++) {
        int top = min(N, q == 4 ? 5 : 8);
        const Pattern* found = nullptr;
        for (int K = top; K >= 2 && !found; K--) {
            for (const Pattern& p : pats[q][K]) {
                if (p.all1 && p.goodInit) {
                    found = &p;
                    break;
                }
            }
        }
        if (!found) continue;
        Option o = makeOption(found, false, N);
        if (!best.p || o.bound < best.bound ||
            (o.bound == best.bound && o.cost < best.cost) ||
            (o.bound == best.bound && o.cost == best.cost && found->K > best.p->K)) {
            best = o;
        }
    }
    return best;
}

Option fallbackOption(int uni, int N) {
    Option best;
    int bestScore = -1;
    int need = calNeed(uni);
    for (int q = 2; q <= 4; q++) {
        int top = min(N, q == 4 ? 5 : 8);
        for (int K = top; K >= 2; K--) {
            for (const Pattern& p : pats[q][K]) {
                bool cal = (q == 2 ? false : !p.all1);
                int score;
                if (cal) score = __builtin_popcount((unsigned)(p.goodCal & need));
                else score = __builtin_popcount((unsigned)(p.goodNo & uni));
                Option o = makeOption(&p, cal, N);
                if (score > bestScore ||
                    (score == bestScore && o.cost < best.cost) ||
                    (score == bestScore && o.cost == best.cost && o.bound < best.bound)) {
                    bestScore = score;
                    best = o;
                }
            }
        }
    }
    return best;
}

void runBlock(const Pattern& p, bool cal, bool initial) {
    int N = (int)cand.size();
    int K = p.K;

    vector<int> start(K), finish(K);
    int base = N / K, rem = N % K;
    int pos = 0;
    for (int g = 0; g < K; g++) {
        int len = base + (g < rem ? 1 : 0);
        start[g] = pos;
        pos += len;
        finish[g] = pos;
    }

    vector<int> ql(p.q), qr(p.q);
    for (int j = 0; j < p.q; j++) {
        if (p.l[j] == 0 && p.r[j] == K - 1) {
            ql[j] = 1;
            qr[j] = n;
        } else {
            int first = -1, last = -1;
            for (int g = 0; g < K; g++) {
                if ((p.code[g] >> j) & 1) {
                    if (first == -1) first = g;
                    last = g;
                }
            }
            ql[j] = cand[start[first]];
            qr[j] = cand[finish[last] - 1];
        }
    }

    int ymask = 0;
    for (int j = 0; j < p.q; j++) {
        ymask |= (ask(ql[j], qr[j]) << j);
    }

    int d = 0;
    if (cal) d = 1 - ask(1, n);

    vector<int> ncand;
    vector<unsigned char> nstate;
    ncand.reserve(N);
    nstate.reserve(N);

    for (int g = 0; g < K; g++) {
        int cw = p.code[g];
        for (int i = start[g]; i < finish[g]; i++) {
            int e = ymask ^ cw;
            int nm = 0;

            if (initial) {
                if ((initMask[p.q] >> e) & 1) {
                    int a = (e >> (p.q - 2)) & 1;
                    int b = (e >> (p.q - 1)) & 1;
                    nm |= (1 << (2 * a + b));
                }
            } else {
                int old = stateMask[i];
                for (int s = 0; s < 4; s++) {
                    if (!((old >> s) & 1)) continue;
                    int allow = cal ? calMask[p.q][s][d] : noMask[p.q][s];
                    if (!((allow >> e) & 1)) continue;
                    int a, b;
                    if (cal) {
                        a = (e >> (p.q - 1)) & 1;
                        b = d;
                    } else {
                        a = (e >> (p.q - 2)) & 1;
                        b = (e >> (p.q - 1)) & 1;
                    }
                    nm |= (1 << (2 * a + b));
                }
            }

            if (nm) {
                ncand.push_back(cand[i]);
                nstate.push_back((unsigned char)nm);
            }
        }
    }

    cand.swap(ncand);
    stateMask.swap(nstate);
}

void knownUpdate() {
    int d = 1 - ask(1, n);
    vector<int> ncand;
    vector<unsigned char> nstate;
    ncand.reserve(cand.size());
    nstate.reserve(cand.size());

    for (size_t i = 0; i < cand.size(); i++) {
        int old = stateMask[i];
        int nm = 0;
        for (int s = 0; s < 4; s++) {
            if (!((old >> s) & 1)) continue;
            int a = s >> 1, b = s & 1;
            if (a == b && b == d) continue;
            nm |= (1 << (2 * b + d));
        }
        if (nm) {
            ncand.push_back(cand[i]);
            nstate.push_back((unsigned char)nm);
        }
    }

    cand.swap(ncand);
    stateMask.swap(nstate);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;

    buildAllowed(2);
    buildAllowed(3);
    buildAllowed(4);

    for (int K = 2; K <= 8; K++) buildPatterns(2, K);
    for (int K = 2; K <= 8; K++) buildPatterns(3, K);
    for (int K = 2; K <= 5; K++) buildPatterns(4, K);

    cand.resize(n);
    iota(cand.begin(), cand.end(), 1);
    stateMask.clear();

    Option init = chooseInit(n);
    if (init.p) {
        runBlock(*init.p, false, true);
    } else {
        int d = 1 - ask(1, n);
        stateMask.assign(n, 0);
        for (int i = 0; i < n; i++) {
            stateMask[i] = (unsigned char)((1 << d) | (1 << (2 + d)));
        }
    }

    int stuck = 0;
    while (cand.size() > 2) {
        int N = (int)cand.size();
        int uni = 0;
        for (unsigned char x : stateMask) uni |= x;

        const Pattern* p3 = findBest(3, false, uni, N, true);
        if (p3 && p3->K >= 5) {
            runBlock(*p3, false, false);
            stuck = 0;
            continue;
        }

        knownUpdate();
        N = (int)cand.size();
        uni = 0;
        for (unsigned char x : stateMask) uni |= x;

        const Pattern* p2 = findBest(2, false, uni, N, false);
        if (p2) {
            runBlock(*p2, false, false);
            stuck = 0;
            continue;
        }

        Option o = chooseDirect(uni, N);
        if (!o.p) {
            if (stuck < 3) {
                knownUpdate();
                stuck++;
                continue;
            }
            o = fallbackOption(uni, N);
            if (!o.p) return 0;
        }

        runBlock(*o.p, o.cal, false);
        stuck = 0;
    }

    for (size_t i = 0; i < cand.size() && i < 2; i++) {
        cout << "! " << cand[i] << '\n' << flush;
        int res;
        if (!(cin >> res)) return 0;
        if (res < 0) return 0;
        if (res == 1) {
            cout << "#\n" << flush;
            return 0;
        }
        if (res != 0) return 0;
    }

    cout << "#\n" << flush;
    return 0;
}

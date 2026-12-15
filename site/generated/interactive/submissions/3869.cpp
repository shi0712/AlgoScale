#include <bits/stdc++.h>
using namespace std;

using ll = long long;
using ull = unsigned long long;

// States
static const int DEAD = 0;
static const int SE   = 1; // empty history (before any query)
static const int L0   = 2; // last history bit 0 (length 1)
static const int L1   = 3; // last history bit 1 (length 1)
static const int S00  = 4;
static const int S01  = 5;
static const int S10  = 6;
static const int S11  = 7;

static int n;
static vector<int> stateArr;
static ll fibo[100];

static inline int transState(int st, int b, int s) {
    int d = b ^ s;
    switch (st) {
        case SE:  return d == 0 ? L0 : L1;
        case L0:  return d == 0 ? S00 : S01;
        case L1:  return d == 0 ? S10 : S11;
        case S00: return d == 1 ? S01 : DEAD;
        case S01: return d == 0 ? S10 : S11;
        case S10: return d == 0 ? S00 : S01;
        case S11: return d == 0 ? S10 : DEAD;
        default:  return DEAD;
    }
}

static inline ll weightOf(int st, int t) {
    if (t == 0) return 1;
    if (st == SE) return 2 * fibo[t + 1];
    if (st == L0 || st == L1) return fibo[t + 2];
    if (st == S00 || st == S11) return fibo[t + 1];
    if (st == S01 || st == S10) return fibo[t + 2];
    return 0;
}

static inline ll vValue(int st, int t) {
    if (t <= 0 || st == SE) return 0;
    ll mag;
    if (st == S00 || st == S11) mag = fibo[t + 1];
    else mag = fibo[t + 1] - fibo[t];
    int sign = (st == L0 || st == S00 || st == S10) ? 1 : -1;
    return sign * mag;
}

// ---------- Exact minimax solver for small candidate sets ----------

static unordered_map<ull, unsigned char> exactMemo;

static inline ull makeKey(ull code, int m, int dead, int d) {
    return ((ull)d << 40) | ((ull)dead << 39) | ((ull)m << 34) | code;
}

static bool winExact(ull code, int m, int dead, int d) {
    if (m <= 2) return true;
    if (d <= 0) return false;
    ull key = makeKey(code, m, dead, d);
    auto it = exactMemo.find(key);
    if (it != exactMemo.end()) return it->second != 0;

    int st[12];
    ull tmp = code;
    for (int i = 0; i < m; ++i) {
        st[i] = (int)(tmp & 7ULL);
        tmp >>= 3;
    }

    int blocks = m * (m + 1) / 2;
    int total = blocks + (dead ? 1 : 0);
    for (int mode = 0; mode < total; ++mode) {
        int a = 0, b = -1;
        if (dead && mode == 0) {
            a = 0; b = -1; // empty block (query an interval with no alive candidate)
        } else {
            int idx = mode - (dead ? 1 : 0);
            int cnt = 0;
            bool found = false;
            for (int aa = 0; aa < m && !found; ++aa) {
                for (int bb = aa; bb < m; ++bb) {
                    if (cnt == idx) { a = aa; b = bb; found = true; break; }
                    ++cnt;
                }
            }
            if (!found) continue;
        }

        bool good = true;
        for (int s = 0; s < 2; ++s) {
            ull ncode = 0;
            int nc = 0;
            for (int i = 0; i < m; ++i) {
                int bi = (b >= 0 && i >= a && i <= b) ? 1 : 0;
                int ns = transState(st[i], bi, s);
                if (ns) {
                    ncode |= ((ull)ns << (3 * nc));
                    ++nc;
                }
            }
            if (nc == 0) continue; // impossible response for the adversary
            if (nc > 2) {
                int nd = dead || (nc < m);
                if (!winExact(ncode, nc, nd, d - 1)) {
                    good = false;
                    break;
                }
            }
        }
        if (good) {
            exactMemo[key] = 1;
            return true;
        }
    }
    exactMemo[key] = 0;
    return false;
}

static void collectAlive(vector<int>& pos, vector<int>& st) {
    pos.clear();
    st.clear();
    for (int i = 0; i < n; ++i) {
        if (stateArr[i] != DEAD) {
            pos.push_back(i);
            st.push_back(stateArr[i]);
        }
    }
}

static ull encodeStates(const vector<int>& st) {
    ull code = 0;
    for (int i = 0; i < (int)st.size(); ++i) {
        code |= ((ull)st[i] << (3 * i));
    }
    return code;
}

// Returns the optimal number of remaining queries for the current alive compact state.
static int optimalRemaining(const vector<int>& st, int dead) {
    int m = (int)st.size();
    if (m <= 2) return 0;
    ull code = encodeStates(st);
    for (int d = 1; d <= 14; ++d) {
        if (winExact(code, m, dead, d)) return d;
    }
    return 14;
}

// Find one optimal query pattern for the given horizon d.
// Empty pattern is returned as a>b.
static pair<int,int> findOptimalPattern(const vector<int>& st, int dead, int d) {
    int m = (int)st.size();
    int blocks = m * (m + 1) / 2;
    int total = blocks + (dead ? 1 : 0);
    for (int mode = 0; mode < total; ++mode) {
        int a = 0, b = -1;
        if (dead && mode == 0) {
            a = 0; b = -1;
        } else {
            int idx = mode - (dead ? 1 : 0);
            int cnt = 0;
            bool found = false;
            for (int aa = 0; aa < m && !found; ++aa) {
                for (int bb = aa; bb < m; ++bb) {
                    if (cnt == idx) { a = aa; b = bb; found = true; break; }
                    ++cnt;
                }
            }
            if (!found) continue;
        }

        bool good = true;
        for (int s = 0; s < 2; ++s) {
            ull ncode = 0;
            int nc = 0;
            for (int i = 0; i < m; ++i) {
                int bi = (b >= 0 && i >= a && i <= b) ? 1 : 0;
                int ns = transState(st[i], bi, s);
                if (ns) {
                    ncode |= ((ull)ns << (3 * nc));
                    ++nc;
                }
            }
            if (nc == 0) continue;
            if (nc > 2) {
                int nd = dead || (nc < m);
                if (!winExact(ncode, nc, nd, d - 1)) {
                    good = false;
                    break;
                }
            }
        }
        if (good) return {a, b};
    }
    return {0, -1};
}

// Choose a contiguous block of alive candidates minimizing the imbalance
// of the two possible responses for the weighted potential.
static pair<int,int> chooseBalancedBlock(const vector<int>& pos,
                                         const vector<int>& st,
                                         int t) {
    int m = (int)pos.size();
    vector<ll> v(m);
    for (int i = 0; i < m; ++i) v[i] = vValue(st[i], t);
    vector<ll> pref(m + 1, 0);
    for (int i = 0; i < m; ++i) pref[i + 1] = pref[i] + v[i];
    ll V = pref[m];

    map<ll, int> seen;
    seen[pref[0]] = 0;

    __int128 bestAbs = (__int128)1 << 120;
    int bestI = 0, bestJ = 1;

    for (int j = 1; j <= m; ++j) {
        ll D = 2 * pref[j] - V; // we want 2*pref[i] closest to D
        ll f = (D >= 0) ? (D / 2) : -((-D + 1) / 2); // floor(D/2)

        auto consider = [&](map<ll,int>::iterator it) {
            if (it == seen.end()) return;
            ll sum = pref[j] - it->first;
            __int128 diff = (__int128)2 * sum - V;
            if (diff < 0) diff = -diff;
            if (diff < bestAbs) {
                bestAbs = diff;
                bestI = it->second;
                bestJ = j;
            }
        };

        auto it = seen.lower_bound(f);
        consider(it);
        if (it != seen.begin()) {
            auto it2 = prev(it);
            consider(it2);
        }
        if (!seen.count(pref[j])) seen[pref[j]] = j;
    }
    return {bestI, bestJ - 1};
}

static void sendQuery(int l, int r) {
    cout << "? " << l << " " << r << "\n" << flush;
}

static int readJudgeInt() {
    int x;
    if (!(cin >> x)) {
        // stream closed: terminate immediately
        exit(0);
    }
    return x;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;

    fibo[0] = 0;
    fibo[1] = 1;
    for (int i = 2; i < 90; ++i) fibo[i] = fibo[i - 1] + fibo[i - 2];

    stateArr.assign(n, SE);
    exactMemo.reserve(1 << 18);
    exactMemo.max_load_factor(0.7f);

    const int SMALL = 8;

    if (n > SMALL) {
        // Minimal horizon satisfying the information-theoretic weight bound.
        int Q = 1;
        while (true) {
            __int128 D = (__int128)2 * fibo[Q + 1];
            __int128 lhs = (__int128)n * D;
            __int128 rhs = ((__int128)1) << (Q + 1);
            if (lhs <= rhs) break;
            ++Q;
        }

        int done = 0;
        while (true) {
            vector<int> pos, st;
            collectAlive(pos, st);
            int m = (int)pos.size();
            if (m <= SMALL) break;
            if (done >= Q) {
                // Should not happen given the potential bound; continue safely anyway.
                // Keep going with the same remaining horizon of 1 if needed.
            }
            int t = Q - done;
            if (t <= 0) t = 1;

            auto seg = chooseBalancedBlock(pos, st, t);
            int a = seg.first, b = seg.second;
            int l = pos[a] + 1;
            int r = pos[b] + 1;
            sendQuery(l, r);
            int y = readJudgeInt();
            int s = (r - l + 1) - y;

            int idx = 0;
            for (int i = 0; i < n; ++i) {
                if (stateArr[i] == DEAD) continue;
                int bi = (idx >= a && idx <= b) ? 1 : 0;
                stateArr[i] = transState(stateArr[i], bi, s);
                ++idx;
            }
            ++done;
        }
    }

    // Exact optimal endgame
    while (true) {
        vector<int> pos, st;
        collectAlive(pos, st);
        int m = (int)pos.size();
        if (m <= 2) {
            // Nominate remaining possible candidates (at most two).
            for (int i = 0; i < m; ++i) {
                int cand = pos[i] + 1;
                cout << "! " << cand << "\n" << flush;
                int resp = readJudgeInt();
                if (resp == 1) break;
            }
            cout << "#\n" << flush;
            return 0;
        }

        int dead = (m < n) ? 1 : 0;
        int d = optimalRemaining(st, dead);
        auto pat = findOptimalPattern(st, dead, d);
        int a = pat.first, b = pat.second;

        int l, r;
        if (b < a) {
            // empty block: pick any dead position
            int deadPos = -1;
            for (int i = 0; i < n; ++i) {
                if (stateArr[i] == DEAD) { deadPos = i; break; }
            }
            if (deadPos < 0) {
                // should not occur when dead == 1
                deadPos = pos[0];
            }
            l = r = deadPos + 1;
        } else {
            l = pos[a] + 1;
            r = pos[b] + 1;
        }
        sendQuery(l, r);
        int y = readJudgeInt();
        int s = (r - l + 1) - y;

        int idx = 0;
        for (int i = 0; i < n; ++i) {
            if (stateArr[i] == DEAD) continue;
            int bi = (b >= a && idx >= a && idx <= b) ? 1 : 0;
            stateArr[i] = transState(stateArr[i], bi, s);
            ++idx;
        }
    }
}

#include <bits/stdc++.h>
using namespace std;
using ll = long long;

static const int LIM = 1000000000;
static const int NB = 30;

static int K;
static int curOff = 0;

static inline int pc32(uint32_t x){ return __builtin_popcount(x); }

static int askOffset(int newOff){
    int x = newOff - curOff;
    printf("- %d\n", x);
    fflush(stdout);
    int v;
    if (scanf("%d", &v) != 1) exit(0);
    curOff = newOff;
    return v;
}

// ---------------- count all n in [1,LIM] with popcount k ----------------
static ll countAll(int k){
    ll dp[2][31], ndp[2][31];
    memset(dp, 0, sizeof(dp));
    dp[1][0] = 1;
    for(int p = NB-1; p >= 0; --p){
        memset(ndp, 0, sizeof(ndp));
        int lb = (LIM >> p) & 1;
        for(int tight = 0; tight < 2; ++tight)
            for(int c = 0; c <= k; ++c){
                ll w = dp[tight][c];
                if(!w) continue;
                for(int x = 0; x < 2; ++x){
                    if(tight && x > lb) continue;
                    int nt = tight && (x == lb);
                    int nc = c + x;
                    if(nc > k || nc + p < k) continue;
                    ndp[nt][nc] += w;
                }
            }
        memcpy(dp, ndp, sizeof(dp));
    }
    return dp[0][k] + dp[1][k];
}

// ---------------- distribution of popcount(n - S) for popcount(n)=k ----------------
static ll dp0[2][2][31][31], ndp0[2][2][31][31];
static void dist_q0(int k, int S, ll out[31]){
    memset(dp0, 0, sizeof(dp0));
    dp0[1][0][0][0] = 1;
    for(int p = NB-1; p >= 0; --p){
        memset(ndp0, 0, sizeof(ndp0));
        int sb = (S >> p) & 1, lb = (LIM >> p) & 1;
        for(int tight = 0; tight < 2; ++tight)
        for(int req = 0; req < 2; ++req)
        for(int cN = 0; cN <= k; ++cN)
        for(int cQ = 0; cQ <= 30; ++cQ){
            ll w = dp0[tight][req][cN][cQ];
            if(!w) continue;
            for(int x = 0; x < 2; ++x){
                if(tight && x > lb) continue;
                int nt = tight && (x == lb);
                for(int in = 0; in < 2; ++in){
                    int t = x - sb - in;
                    if((t < 0 ? 1 : 0) != req) continue;
                    int r = ((t % 2) + 2) % 2;
                    int ncN = cN + x, ncQ = cQ + r;
                    if(ncN > k || ncQ > 30) continue;
                    if(ncN + p < k) continue;
                    ndp0[nt][in][ncN][ncQ] += w;
                }
            }
        }
        memcpy(dp0, ndp0, sizeof(dp0));
    }
    for(int c = 0; c <= 30; ++c) out[c] = 0;
    for(int c = 0; c <= 30; ++c)
        for(int tight = 0; tight < 2; ++tight)
            out[c] += dp0[tight][0][k][c];
}

// ---------------- distribution of popcount(n - Snew) given pc(n-S1)=v1 ----------------
static void dist_q1(int k, int S1, int v1, int Snew, ll out[31]){
    int D1 = k + 1, D2 = v1 + 1;
    int total = 8 * D1 * D2 * 31;
    static vector<ll> cur, nxt;
    cur.assign(total, 0);
    nxt.assign(total, 0);
    auto pack = [&](int t, int r1, int rQ, int cN, int c1, int cQ){
        return ((((t*2 + r1)*2 + rQ)*D1 + cN)*D2 + c1)*31 + cQ;
    };
    vector<int> act, nact;
    act.reserve(4096);
    int start = pack(1,0,0,0,0,0);
    cur[start] = 1;
    act.push_back(start);
    for(int p = NB-1; p >= 0; --p){
        nact.clear();
        int s1b = (S1 >> p) & 1, s2b = (Snew >> p) & 1, lb = (LIM >> p) & 1;
        for(int idx : act){
            ll w = cur[idx];
            int tmp = idx;
            int cQ = tmp % 31; tmp /= 31;
            int c1 = tmp % D2; tmp /= D2;
            int cN = tmp % D1; tmp /= D1;
            int rQ = tmp & 1; tmp >>= 1;
            int r1 = tmp & 1; tmp >>= 1;
            int tight = tmp;
            for(int x = 0; x < 2; ++x){
                if(tight && x > lb) continue;
                int nt = tight && (x == lb);
                for(int in1 = 0; in1 < 2; ++in1){
                    if(p == 0 && in1 != 0) continue;
                    int t1 = x - s1b - in1;
                    if((t1 < 0 ? 1 : 0) != r1) continue;
                    int rb1 = ((t1 % 2) + 2) % 2;
                    int nc1 = c1 + rb1;
                    if(nc1 > v1 || nc1 + p < v1) continue;
                    for(int inQ = 0; inQ < 2; ++inQ){
                        if(p == 0 && inQ != 0) continue;
                        int tQ = x - s2b - inQ;
                        if((tQ < 0 ? 1 : 0) != rQ) continue;
                        int rbQ = ((tQ % 2) + 2) % 2;
                        int ncN = cN + x, ncQ = cQ + rbQ;
                        if(ncN > k || ncQ > 30) continue;
                        if(ncN + p < k) continue;
                        int nidx = pack(nt, in1, inQ, ncN, nc1, ncQ);
                        if(nxt[nidx] == 0) nact.push_back(nidx);
                        nxt[nidx] += w;
                    }
                }
            }
        }
        for(int idx : act) cur[idx] = 0;
        swap(cur, nxt);
        swap(act, nact);
    }
    for(int c = 0; c <= 30; ++c) out[c] = 0;
    for(int idx : act){
        int tmp = idx;
        int cQ = tmp % 31; tmp /= 31;
        int c1 = tmp % D2; tmp /= D2;
        int cN = tmp % D1; tmp /= D1;
        int rQ = tmp & 1; tmp >>= 1;
        int r1 = tmp & 1; tmp >>= 1;
        if(r1 != 0 || rQ != 0) continue;
        if(cN != k || c1 != v1) continue;
        out[cQ] += cur[idx];
    }
    // restore zero state for reuse
    for(int idx : act) cur[idx] = 0;
    act.clear();
}

// ---------------- count and minimum n for fixed constraint (S1,v1) ----------------
static ll minCand1(int k, int S1, int v1, ll &total){
    int D1 = k + 1, D2 = v1 + 1;
    int sz = 4 * D1 * D2;
    vector<ll> cnt(sz, 0), mn(sz, LLONG_MAX), ncnt(sz), nmn(sz);
    auto id = [&](int t, int r, int cN, int c1){ return ((t*2 + r)*D1 + cN)*D2 + c1; };
    cnt[id(1,0,0,0)] = 1;
    mn[id(1,0,0,0)] = 0;
    for(int p = NB-1; p >= 0; --p){
        fill(ncnt.begin(), ncnt.end(), 0);
        fill(nmn.begin(), nmn.end(), LLONG_MAX);
        int sb = (S1 >> p) & 1, lb = (LIM >> p) & 1;
        for(int t = 0; t < 2; ++t)
        for(int r = 0; r < 2; ++r)
        for(int cN = 0; cN <= k; ++cN)
        for(int c1 = 0; c1 <= v1; ++c1){
            int idx = id(t, r, cN, c1);
            if(!cnt[idx]) continue;
            for(int x = 0; x < 2; ++x){
                if(t && x > lb) continue;
                int nt = t && (x == lb);
                for(int in = 0; in < 2; ++in){
                    if(p == 0 && in != 0) continue;
                    int tt = x - sb - in;
                    if((tt < 0 ? 1 : 0) != r) continue;
                    int rr = ((tt % 2) + 2) % 2;
                    int ncN = cN + x, nc1 = c1 + rr;
                    if(ncN > k || nc1 > v1) continue;
                    if(ncN + p < k || nc1 + p < v1) continue;
                    int nidx = id(nt, in, ncN, nc1);
                    ncnt[nidx] += cnt[idx];
                    ll val = mn[idx] + ((ll)x << p);
                    if(val < nmn[nidx]) nmn[nidx] = val;
                }
            }
        }
        cnt.swap(ncnt);
        mn.swap(nmn);
    }
    total = 0;
    ll best = LLONG_MAX;
    for(int t = 0; t < 2; ++t){
        int idx = id(t, 0, k, v1);
        total += cnt[idx];
        if(mn[idx] < best) best = mn[idx];
    }
    return best;
}

// ---------------- enumeration of consistent candidates ----------------
static void dfs0(int p, int tight, int cN, uint32_t val, int k, vector<uint32_t> &out){
    int left = p + 1;
    if(cN > k || cN + left < k) return;
    if(p < 0){
        if(cN == k) out.push_back(val);
        return;
    }
    int lb = (LIM >> p) & 1;
    for(int x = 0; x < 2; ++x){
        if(tight && x > lb) continue;
        int nt = tight && (x == lb);
        dfs0(p-1, nt, cN + x, val | ((uint32_t)x << p), k, out);
    }
}

// ---------------- feasibility-table enumeration ----------------
static void enum_q1(int k, int S1, int v1, vector<uint32_t> &out){
    int D1 = k + 1, D2 = v1 + 1;
    int stCnt = 4 * D1 * D2;
    vector<uint8_t> feas((size_t)(NB + 1) * stCnt, 0);
    auto ID = [&](int t, int r, int cN, int c1){ return ((t*2 + r)*D1 + cN)*D2 + c1; };
    for(int t = 0; t < 2; ++t) feas[(size_t)NB*stCnt + ID(t,0,k,v1)] = 1;
    for(int p = 0; p < NB; ++p){
        int s1b = (S1 >> p) & 1, lb = (LIM >> p) & 1;
        uint8_t *dst = &feas[(size_t)p*stCnt];
        uint8_t *src = &feas[(size_t)(p == 0 ? NB : p-1)*stCnt];
        for(int t = 0; t < 2; ++t)
        for(int r = 0; r < 2; ++r)
        for(int cN = 0; cN <= k; ++cN)
        for(int c1 = 0; c1 <= v1; ++c1){
            uint8_t ok = 0;
            for(int x = 0; x < 2 && !ok; ++x){
                if(t && x > lb) continue;
                int nt = t && (x == lb);
                for(int in = 0; in < 2 && !ok; ++in){
                    if(p == 0 && in != 0) continue;
                    int tt = x - s1b - in;
                    if((tt < 0 ? 1 : 0) != r) continue;
                    int rr = ((tt % 2) + 2) % 2;
                    int ncN = cN + x, nc1 = c1 + rr;
                    if(ncN > k || nc1 > v1) continue;
                    if(src[ID(nt, in, ncN, nc1)]) ok = 1;
                }
            }
            dst[ID(t,r,cN,c1)] = ok;
        }
    }
    function<void(int,int,int,int,int,uint32_t)> rec = [&](int p, int t, int r, int cN, int c1, uint32_t val){
        if(p < 0){
            if(cN == k && c1 == v1 && r == 0) out.push_back(val);
            return;
        }
        int lb = (LIM >> p) & 1, sb = (S1 >> p) & 1;
        uint8_t *src = &feas[(size_t)(p == 0 ? NB : p-1)*stCnt];
        for(int x = 0; x < 2; ++x){
            if(t && x > lb) continue;
            int nt = t && (x == lb);
            for(int in = 0; in < 2; ++in){
                if(p == 0 && in != 0) continue;
                int tt = x - sb - in;
                if((tt < 0 ? 1 : 0) != r) continue;
                int rr = ((tt % 2) + 2) % 2;
                int ncN = cN + x, nc1 = c1 + rr;
                if(ncN > k || nc1 > v1) continue;
                if(!src[ID(nt, in, ncN, nc1)]) continue;
                rec(p-1, nt, in, ncN, nc1, val | ((uint32_t)x << p));
            }
        }
    };
    rec(NB-1, 1, 0, 0, 0, 0);
}

static void enum_q2(int k, int S0, int V0, int S1, int V1, vector<uint32_t> &out){
    int D1 = k + 1, D2 = V0 + 1, D3 = V1 + 1;
    int stCnt = 8 * D1 * D2 * D3;
    vector<uint8_t> feas((size_t)(NB + 1) * stCnt, 0);
    auto ID = [&](int t, int r0, int r1, int cN, int c0, int c1){
        return ((((t*2 + r0)*2 + r1)*D1 + cN)*D2 + c0)*D3 + c1;
    };
    for(int t = 0; t < 2; ++t) feas[(size_t)NB*stCnt + ID(t,0,0,k,V0,V1)] = 1;
    for(int p = 0; p < NB; ++p){
        int s0b = (S0 >> p) & 1, s1b = (S1 >> p) & 1, lb = (LIM >> p) & 1;
        uint8_t *dst = &feas[(size_t)p*stCnt];
        uint8_t *src = &feas[(size_t)(p == 0 ? NB : p-1)*stCnt];
        for(int t = 0; t < 2; ++t)
        for(int r0 = 0; r0 < 2; ++r0)
        for(int r1 = 0; r1 < 2; ++r1)
        for(int cN = 0; cN <= k; ++cN)
        for(int c0 = 0; c0 <= V0; ++c0)
        for(int c1 = 0; c1 <= V1; ++c1){
            uint8_t ok = 0;
            for(int x = 0; x < 2 && !ok; ++x){
                if(t && x > lb) continue;
                int nt = t && (x == lb);
                for(int in0 = 0; in0 < 2 && !ok; ++in0){
                    if(p == 0 && in0 != 0) continue;
                    int t0 = x - s0b - in0;
                    if((t0 < 0 ? 1 : 0) != r0) continue;
                    int rb0 = ((t0 % 2) + 2) % 2;
                    int nc0 = c0 + rb0;
                    if(nc0 > V0) continue;
                    for(int in1 = 0; in1 < 2 && !ok; ++in1){
                        if(p == 0 && in1 != 0) continue;
                        int t1 = x - s1b - in1;
                        if((t1 < 0 ? 1 : 0) != r1) continue;
                        int rb1 = ((t1 % 2) + 2) % 2;
                        int nc1 = c1 + rb1;
                        if(nc1 > V1) continue;
                        if(src[ID(nt, in0, in1, cN + x, nc0, nc1)]) ok = 1;
                    }
                }
            }
            dst[ID(t,r0,r1,cN,c0,c1)] = ok;
        }
    }
    function<void(int,int,int,int,int,int,int,uint32_t)> rec =
        [&](int p, int t, int r0, int r1, int cN, int c0, int c1, uint32_t val){
        if(p < 0){
            if(cN == k && c0 == V0 && c1 == V1 && r0 == 0 && r1 == 0) out.push_back(val);
            return;
        }
        int lb = (LIM >> p) & 1;
        int s0b = (S0 >> p) & 1, s1b = (S1 >> p) & 1;
        uint8_t *src = &feas[(size_t)(p == 0 ? NB : p-1)*stCnt];
        for(int x = 0; x < 2; ++x){
            if(t && x > lb) continue;
            int nt = t && (x == lb);
            for(int in0 = 0; in0 < 2; ++in0){
                if(p == 0 && in0 != 0) continue;
                int t0 = x - s0b - in0;
                if((t0 < 0 ? 1 : 0) != r0) continue;
                int rb0 = ((t0 % 2) + 2) % 2;
                int nc0 = c0 + rb0;
                if(nc0 > V0) continue;
                for(int in1 = 0; in1 < 2; ++in1){
                    if(p == 0 && in1 != 0) continue;
                    int t1 = x - s1b - in1;
                    if((t1 < 0 ? 1 : 0) != r1) continue;
                    int rb1 = ((t1 % 2) + 2) % 2;
                    int nc1 = c1 + rb1;
                    if(nc1 > V1) continue;
                    if(!src[ID(nt, in0, in1, cN + x, nc0, nc1)]) continue;
                    rec(p-1, nt, in0, in1, cN + x, nc0, nc1, val | ((uint32_t)x << p));
                }
            }
        }
    };
    rec(NB-1, 1, 0, 0, 0, 0, 0, 0);
}

// ---------------- selection of combinatorial offsets ----------------
static int chooseS1(int k){
    int minC0 = (int)((1LL << k) - 1);
    vector<int> offs;
    auto add = [&](ll v){ if(v >= 1 && v <= minC0) offs.push_back((int)v); };
    add(1); add(minC0);
    for(int b = 0; b <= 30; ++b){ add(1LL << b); add((1LL << b) - 1); }
    for(int i = 1; i <= 32; ++i) add((ll)minC0 * i / 33);
    if(minC0 <= 2500){
        for(int v = 1; v <= minC0; ++v) offs.push_back(v);
    } else {
        mt19937_64 rng(0x9E3779B97F4A7C15ULL ^ (uint64_t)k);
        int samples = 600;
        for(int i = 0; i < samples; ++i) offs.push_back(1 + (int)(rng() % (uint64_t)minC0));
    }
    sort(offs.begin(), offs.end());
    offs.erase(unique(offs.begin(), offs.end()), offs.end());
    ll bestMx = LLONG_MAX, bestSq = LLONG_MAX;
    int bestS = 1;
    ll hist[31];
    for(int S : offs){
        dist_q0(k, S, hist);
        ll mx = 0, sq = 0, tot = 0;
        for(int v = 0; v <= 30; ++v){
            if(hist[v] > mx) mx = hist[v];
            sq += hist[v] * hist[v];
            tot += hist[v];
        }
        if(tot == 0) continue;
        if(mx < bestMx || (mx == bestMx && sq < bestSq)){
            bestMx = mx; bestSq = sq; bestS = S;
        }
    }
    return bestS;
}

static int chooseS2(int k, int S1, int v1, ll minC1){
    ll lo = (ll)S1 + 1, hi = minC1;
    if(lo > hi) return S1; // shouldn't happen for nonterminal
    vector<int> offs;
    auto add = [&](ll v){ if(v >= lo && v <= hi) offs.push_back((int)v); };
    add(hi);
    for(int b = 0; b <= 30; ++b){ add(1LL << b); add((1LL << b) - 1); }
    for(int i = 1; i <= 32; ++i) add(lo + (hi - lo) * i / 33);
    for(int t = 1; t <= 32; ++t) add(hi - t);
    ll range = hi - lo + 1;
    if(range <= 2500){
        for(ll v = lo; v <= hi; ++v) offs.push_back((int)v);
    } else {
        mt19937_64 rng(0xD1B54A32D192ED03ULL ^ ((uint64_t)S1 << 20) ^ (uint64_t)v1);
        int samples = 350;
        for(int i = 0; i < samples; ++i) offs.push_back((int)(lo + (ll)(rng() % (uint64_t)range)));
    }
    sort(offs.begin(), offs.end());
    offs.erase(unique(offs.begin(), offs.end()), offs.end());
    ll bestMx = LLONG_MAX, bestSq = LLONG_MAX;
    int bestS = (int)hi;
    ll hist[31];
    for(int S : offs){
        dist_q1(k, S1, v1, S, hist);
        ll mx = 0, sq = 0, tot = 0;
        for(int v = 0; v <= 30; ++v){
            if(hist[v] > mx) mx = hist[v];
            sq += hist[v] * hist[v];
            tot += hist[v];
        }
        if(tot == 0) continue;
        if(mx < bestMx || (mx == bestMx && sq < bestSq)){
            bestMx = mx; bestSq = sq; bestS = S;
        }
    }
    return bestS;
}

// ---------------- fallback: determine current value by one query per set bit ----------------
static void fallbackFinish(int baseS, int c){
    int curS = baseS;
    int obs = askOffset(curS + 1);
    curS += 1;
    int t = obs - (c - 1);
    ll M = 1LL << t;
    c -= 1;
    while(c > 0){
        curS = curS + (1 << t);
        int v2 = askOffset(curS);
        t = v2 - (c - 1);
        M += 1LL << t;
        c -= 1;
    }
    ll n = (ll)baseS + M;
    printf("! %lld\n", n);
    fflush(stdout);
    exit(0);
}

// ---------------- explicit greedy phase ----------------
static void solveExplicit(vector<uint32_t> &cands, int S, int vcur){
    uint64_t rngState = 0x243F6A8885A308D3ULL ^ ((uint64_t)cands.size() << 7) ^ (uint64_t)S;
    auto nextRand = [&]() -> uint64_t {
        rngState += 0x9E3779B97F4A7C15ULL;
        uint64_t z = rngState;
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
        return z ^ (z >> 31);
    };
    int iterations = 0;
    while(cands.size() > 1){
        if(iterations >= 18){
            fallbackFinish(S, vcur);
        }
        ++iterations;
        uint32_t minC = *min_element(cands.begin(), cands.end());
        int M = (int)cands.size();
        vector<int> offs;
        offs.reserve(512);
        auto add = [&](ll v){ if(v > (ll)S && v <= (ll)minC) offs.push_back((int)v); };
        add(minC);
        add((ll)S + 1);
        for(int b = 0; b <= 30; ++b){ add(1LL << b); add((1LL << b) - 1); }
        ll range = (ll)minC - S;
        if(range > 0){
            for(int i = 1; i <= 24; ++i) add((ll)S + range * i / 25);
            for(int t = 1; t <= 32; ++t) add((ll)minC - t);
        }
        if(range <= 6000 && range * (ll)M <= 40000000LL){
            for(ll v = (ll)S + 1; v <= (ll)minC; ++v) offs.push_back((int)v);
        } else {
            ll budget = 100000000LL;
            int samples = (int)max(24LL, min(360LL, budget / max(1, M)));
            if(range > 0)
                for(int i = 0; i < samples; ++i)
                    offs.push_back((int)((ll)S + 1 + (ll)(nextRand() % (uint64_t)range)));
            // candidate-derived offsets
            int step = max(1, M / 12);
            int added = 0;
            for(int i = 0; i < M && added < 80; i += step){
                ll n = cands[i];
                add(n); add(n - 1); add(n / 2);
                for(int b = 0; b <= 30 && added < 80; ++b){ add(n - (1LL << b)); ++added; }
            }
        }
        sort(offs.begin(), offs.end());
        offs.erase(unique(offs.begin(), offs.end()), offs.end());

        ll bestMx = LLONG_MAX, bestSq = LLONG_MAX;
        int bestOff = (int)minC;
        int hist[31];
        for(int off : offs){
            memset(hist, 0, sizeof(hist));
            ll mx = 0;
            bool aborted = false;
            for(uint32_t n : cands){
                int v = pc32(n - (uint32_t)off);
                int c = ++hist[v];
                if(c > mx){
                    mx = c;
                    if(mx > bestMx){ aborted = true; break; }
                }
            }
            if(aborted) continue;
            ll sq = 0;
            for(int v = 0; v <= 30; ++v) sq += (ll)hist[v] * hist[v];
            if(mx < bestMx || (mx == bestMx && sq < bestSq)){
                bestMx = mx; bestSq = sq; bestOff = off;
            }
        }
        int v = askOffset(bestOff);
        vcur = v;
        size_t w = 0;
        for(uint32_t n : cands){
            if(pc32(n - (uint32_t)bestOff) == v) cands[w++] = n;
        }
        cands.resize(w);
        S = bestOff;
    }
}

// ---------------- simple optimal method: one query per set bit ----------------
static void solveSubtractOne(){
    int c = K;
    int S = 0;
    vector<int> bits;
    int obs = askOffset(1);
    S = 1;
    int t = obs - (c - 1);
    bits.push_back(t);
    c -= 1;
    while(c > 0){
        int S2 = S + (1 << t);
        int v2 = askOffset(S2);
        S = S2;
        t = v2 - (c - 1);
        bits.push_back(t);
        c -= 1;
    }
    ll n = 0;
    for(int b : bits) n += (1LL << b);
    printf("! %lld\n", n);
    fflush(stdout);
}

int main(){
    if(scanf("%d", &K) != 1) return 0;
    if(K <= 5){
        solveSubtractOne();
        return 0;
    }
    ll total0 = countAll(K);
    const ll ENUM_LIMIT = 1500000;

    if(total0 <= 1){
        int minC0 = (int)((1LL << K) - 1);
        printf("! %d\n", minC0);
        fflush(stdout);
        return 0;
    }

    if(total0 <= ENUM_LIMIT){
        vector<uint32_t> cands;
        cands.reserve((size_t)total0 + 4);
        dfs0(NB-1, 1, 0, 0, K, cands);
        solveExplicit(cands, 0, K);
        printf("! %u\n", cands[0]);
        fflush(stdout);
        return 0;
    }

    int S1 = chooseS1(K);
    int v1 = askOffset(S1);
    ll total1 = 0;
    ll minC1 = minCand1(K, S1, v1, total1);

    if(total1 <= 1){
        printf("! %lld\n", minC1);
        fflush(stdout);
        return 0;
    }

    if(total1 <= ENUM_LIMIT){
        vector<uint32_t> cands;
        cands.reserve((size_t)total1 + 4);
        enum_q1(K, S1, v1, cands);
        solveExplicit(cands, S1, v1);
        printf("! %u\n", cands[0]);
        fflush(stdout);
        return 0;
    }

    int S2 = chooseS2(K, S1, v1, minC1);
    int v2 = askOffset(S2);
    vector<uint32_t> cands;
    cands.reserve((size_t)max(1024LL, min(total1, ENUM_LIMIT)));
    enum_q2(K, S1, v1, S2, v2, cands);
    solveExplicit(cands, S2, v2);
    printf("! %u\n", cands[0]);
    fflush(stdout);
    return 0;
}

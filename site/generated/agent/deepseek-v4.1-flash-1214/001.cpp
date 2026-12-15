#include <bits/stdc++.h>
using namespace std;

static const int INF = 1e9;

struct Solver {
    int n, m;
    vector<int> A, B;
    vector<int> Cp; // prefix xor of B
    vector<int> Q;  // prefix xor of doubled A, length 2n+1
    int endp;       // s+n
    int Ww;         // words for bitsets over positions 0..2n
    int idN;        // id of value Q[n]
    uint32_t Qn;
    unordered_map<uint32_t,int> valToId;
    vector<int> posId;
    vector<array<vector<int>,3>> occRes;
    vector<uint64_t> valBits;
    vector<array<uint64_t,3>> resMaskW; // [word][residue] bits with pos%3==residue

    // workspace bitsets
    vector<uint64_t> curBuf, nxtBuf;

    // snapshots for backtracking
    struct SnapO1 {
        vector<int> pre0_suf, pre0_extra, pre2, preInMin;
        vector<int> postBase; // size (m+1)*3
        vector<uint8_t> preInActive;
        vector<vector<uint64_t>> bits; // (m+1)*Ww
        vector<int> curPre0, curPre2, curPreInMin;
    };
    struct SnapO2 {
        vector<int> preBase;
        vector<int> post0_suf; // (m+1)*3
        vector<int> post0_ex, post0_exr;
        vector<int> post2; // (m+1)*3
        vector<int> postInMin; // (m+1)*3
        vector<uint8_t> postInActive;
        vector<vector<uint64_t>> bits;
    };

    int getId(uint32_t v) {
        auto it = valToId.find(v);
        if (it == valToId.end()) return -1;
        return it->second;
    }
    int nextOcc(int id, int res, int lowerEx, int maxPos) {
        if (id < 0) return INF;
        const auto &v = occRes[id][res];
        auto it = upper_bound(v.begin(), v.end(), lowerEx);
        if (it == v.end()) return INF;
        int p = *it;
        return (p <= maxPos ? p : INF);
    }
    inline uint64_t rangeMaskWord(int w, int lo, int hi) const {
        int base = w*64;
        if (base + 63 < lo || base > hi) return 0ULL;
        uint64_t mask = ~0ULL;
        if (base < lo) mask &= (~0ULL << (lo - base));
        if (base + 63 > hi) {
            int sh = hi - base + 1;
            if (sh >= 64) {}
            else mask &= ((1ULL << sh) - 1ULL);
        }
        return mask;
    }
    inline uint64_t threshMask(int w, int threshold) const {
        // bits with position >= threshold within word w
        int base = w*64;
        if (base >= threshold) return ~0ULL;
        int d = threshold - base;
        if (d >= 64) return 0ULL;
        return (~0ULL << d);
    }

    void init(uint32_t totalA) {
        endp = 0;
        int Np = 2*n + 1;
        Q.assign(Np, 0);
        for (int i = 0; i < 2*n; ++i) Q[i+1] = Q[i] ^ (uint32_t)A[i % n];
        Qn = (uint32_t)Q[n];
        valToId.reserve(Np*2);
        posId.assign(Np, 0);
        int D = 0;
        for (int p = 0; p < Np; ++p) {
            uint32_t v = (uint32_t)Q[p];
            auto it = valToId.find(v);
            if (it == valToId.end()) {
                valToId.emplace(v, D);
                posId[p] = D++;
            } else posId[p] = it->second;
        }
        idN = posId[n];
        Ww = (Np + 63) / 64;
        occRes.assign(D, {});
        for (int p = 0; p < Np; ++p) {
            int id = posId[p];
            occRes[id][p % 3].push_back(p);
        }
        valBits.assign((size_t)D * Ww, 0ULL);
        for (int p = 0; p < Np; ++p) {
            int id = posId[p];
            valBits[(size_t)id * Ww + (p >> 6)] |= (1ULL << (p & 63));
        }
        resMaskW.assign(Ww, {0,0,0});
        for (int w = 0; w < Ww; ++w) {
            int base = w*64;
            for (int b = 0; b < 64; ++b) {
                int p = base + b;
                if (p < Np) resMaskW[w][p % 3] |= (1ULL << b);
            }
        }
        curBuf.assign(Ww, 0ULL);
        nxtBuf.assign(Ww, 0ULL);
    }

    // Orientation 1: blocks before boundary0 are class1 (length == 1 mod 3),
    // blocks after boundary0 are class2 (length == 2 mod 3).
    // s > 0. If snap != nullptr, record snapshots for backtracking.
    bool solveO1(int s, SnapO1* snap) {
        int endp = s + n;
        int id0 = posId[s];
        int idEnd = posId[endp];
        // states current
        int pre0_suf = INF, pre0_extra = (s < n ? s : -1); // layer 0 singleton s
        int pre2 = INF;
        int preInMin = INF;
        bool preInActive = false;
        int postBase[3] = {INF,INF,INF};
        // buffers: curBuf as current preIn bitset
        // clear curBuf words in pre range [s, n-1] initially
        for (int w = 0; w < Ww; ++w) { curBuf[w] = 0; nxtBuf[w] = 0; }

        if (snap) {
            snap->pre0_suf.assign(m+1, INF);
            snap->pre0_extra.assign(m+1, -1);
            snap->pre2.assign(m+1, INF);
            snap->preInMin.assign(m+1, INF);
            snap->preInActive.assign(m+1, 0);
            snap->postBase.assign((m+1)*3, INF);
            snap->bits.assign(m+1, vector<uint64_t>(Ww, 0ULL));
            snap->pre0_suf[0] = pre0_suf;
            snap->pre0_extra[0] = pre0_extra;
            snap->pre2[0] = pre2;
            snap->preInMin[0] = preInMin;
            snap->preInActive[0] = preInActive;
            for (int r=0;r<3;r++) snap->postBase[r]=postBase[r];
        }

        for (int j = 0; j < m; ++j) {
            uint32_t Vnext = (uint32_t)(Q[s] ^ Cp[j+1]);
            int idNext = getId(Vnext);
            int rpre = (s + j) % 3;
            int rn = (rpre + 1) % 3;

            int nPre0_suf = INF;
            int nPre0_extra = -1;
            int nPre2 = INF;
            int nPostBase[3] = {INF,INF,INF};
            bool nPreInActive = false;
            int nPreInMin = INF;

            int eff0 = min(pre0_suf, (pre0_extra >= 0 ? pre0_extra : INF));

            // --- pre normal class1 transitions to q <= n (continuation or safe) ---
            // nonW class1 from state0 -> next pre0
            if (eff0 < INF) {
                int v = nextOcc(idNext, rn, eff0 + 3, n - 1);
                if (v < INF) nPre0_suf = min(nPre0_suf, v);
            }
            // nonW from state2 -> next pre2
            if (pre2 < INF) {
                int v = nextOcc(idNext, rn, pre2 + 3, n - 1);
                if (v < INF) nPre2 = min(nPre2, v);
            }
            // nonW from state1 -> next pre2
            if (preInMin < INF) {
                int v = nextOcc(idNext, rn, preInMin + 3, n - 1);
                if (v < INF) nPre2 = min(nPre2, v);
            } else if (preInActive) {
                // preInMin should be set if active
            }

            // safe injection q == n via nonW class1: exists any source state with min p <= n-4
            if (idNext == idN && (n % 3) == rn) { // Vnext == Q[n]
                int minp = min({eff0, pre2, preInMin});
                if (minp < INF && minp + 3 < n) { // n >= minp+4
                    nPostBase[n % 3] = min(nPostBase[n % 3], n);
                }
            }

            // --- pre Class1 W transitions + safe via W ---
            // Build combined W source word by word for pre range [s, n-1] from state0 and state1
            {
                int wStart = s / 64;
                int wEnd = (n - 1) / 64;
                const uint64_t* valNxt = (idNext >= 0 ? &valBits[(size_t)idNext * Ww] : nullptr);
                int idCur = getId((uint32_t)(Q[s] ^ Cp[j]));
                const uint64_t* valCur2 = (idCur >= 0 ? &valBits[(size_t)idCur * Ww] : nullptr);
                int minWord = INF;
                if (preInActive) minWord = min(minWord, preInMin >> 6);
                if (eff0 < INF) minWord = min(minWord, eff0 >> 6);
                if (valNxt && wStart <= wEnd && minWord < INF) {
                    int ws = max(wStart, minWord);
                    int sufWord = (pre0_suf < INF ? (pre0_suf >> 6) : INF);
                    uint64_t lowMask = ~0ULL, highMask = ~0ULL;
                    if (ws == wStart) lowMask = (~0ULL << (s & 63));
                    if (wEnd * 64 + 63 > n - 1) {
                        int sh = (n - 1) - wEnd * 64 + 1;
                        if (sh < 64) highMask = ((1ULL << sh) - 1ULL);
                    }
                    int state1WordMin = (preInActive ? (preInMin >> 6) : INF);
                    uint64_t carry = 0;
                    for (int w = ws; w <= wEnd; ++w) {
                        uint64_t src = 0;
                        if (preInActive && w >= state1WordMin) src = curBuf[w];
                        if (valCur2) {
                            uint64_t vword = valCur2[w];
                            if (vword) {
                                if (w > sufWord) {
                                    src |= (vword & resMaskW[w][rpre]);
                                } else if (w == sufWord) {
                                    src |= (vword & resMaskW[w][rpre] & threshMask(w, pre0_suf));
                                }
                            }
                            if (pre0_extra >= 0 && (pre0_extra >> 6) == w)
                                src |= (1ULL << (pre0_extra & 63));
                        }
                        uint64_t shifted = (src << 1) | carry;
                        carry = src >> 63;
                        uint64_t out = shifted & valNxt[w];
                        if (w == ws) out &= lowMask;
                        if (w == wEnd) out &= highMask;
                        nxtBuf[w] = out;
                        if (out) {
                            nPreInActive = true;
                            if (nPreInMin == INF) nPreInMin = w * 64 + __builtin_ctzll(out);
                        }
                    }
                    // zero words before ws that might be stale in nxtBuf? They are never read because next layer minWord >= ws? 
                    // To be safe, loop reading curBuf later uses range from minWord of next state; stale before not read.
                } else {
                    nPreInActive = false;
                    nPreInMin = INF;
                }
            }

            // safe injection q == n via W from state0 or state1
            if (idNext == idN && (n - 1) % 3 == rpre && n - 1 >= s && n - 1 < n) {
                // source p = n-1 must be in state0 or state1
                bool in0 = false;
                if (pre0_extra == n - 1) in0 = true;
                if (pre0_suf <= n - 1 && ((n-1) % 3) == rpre) {
                    // need Q[n-1] == V_j
                    uint32_t Vj = (uint32_t)(Q[s] ^ Cp[j]);
                    if ((uint32_t)Q[n-1] == Vj) in0 = true;
                }
                bool in1 = false;
                if (preInActive && ((n-1)>>6) < Ww) {
                    in1 = ((curBuf[(n-1)>>6] >> ((n-1)&63)) & 1ULL) != 0;
                }
                if (in0 || in1) {
                    nPostBase[n % 3] = min(nPostBase[n % 3], n);
                }
            }

            // --- pre -> post crossing Mid (dReq = 1) ---
            // d = 2n - p - q == 1 mod 3 -> q == 2n - p - 1 mod 3
            {
                int rq = ((2*(n%3)) - rpre - 1) % 3; if (rq < 0) rq += 3;
                int mid = nextOcc(idNext, rq, n, endp); // q > n
                if (mid < INF) {
                    int candMin = min({eff0, pre2, preInMin});
                    if (candMin < INF && candMin < n) {
                        nPostBase[rq] = min(nPostBase[rq], mid);
                    }
                }
            }

            // --- post class2 transitions ---
            for (int r = 0; r < 3; ++r) {
                if (postBase[r] < INF) {
                    int r2 = (r + 2) % 3;
                    int v = nextOcc(idNext, r2, postBase[r], endp);
                    if (v < INF) nPostBase[r2] = min(nPostBase[r2], v);
                }
            }

            // check if anything alive
            bool alive = (nPre0_suf < INF || nPre0_extra >= 0 || nPre2 < INF || nPreInActive ||
                          nPostBase[0] < INF || nPostBase[1] < INF || nPostBase[2] < INF);
            // update states
            pre0_suf = nPre0_suf;
            pre0_extra = nPre0_extra;
            pre2 = nPre2;
            preInActive = nPreInActive;
            preInMin = nPreInMin;
            for (int r=0;r<3;r++) postBase[r]=nPostBase[r];
            curBuf.swap(nxtBuf);
            // zero nxtBuf range for next write? We overwrite every word in range each layer,
            // and range stays [s,n-1]. fine.
            if (snap) {
                snap->pre0_suf[j+1] = pre0_suf;
                snap->pre0_extra[j+1] = pre0_extra;
                snap->pre2[j+1] = pre2;
                snap->preInMin[j+1] = preInMin;
                snap->preInActive[j+1] = preInActive;
                for (int r=0;r<3;r++) snap->postBase[(j+1)*3+r] = postBase[r];
                if (preInActive) {
                    for (int w=0; w<Ww; ++w) snap->bits[j+1][w] = curBuf[w];
                }
            }
            if (!alive) return false;
        }
        // final check at endp
        int rEnd = endp % 3;
        return postBase[rEnd] <= endp;
    }

    // Orientation 2: blocks before boundary0 are class2, after boundary0 class1.
    bool solveO2(int s, SnapO2* snap) {
        int endp = s + n;
        int id0 = posId[s];
        // current states
        int preBase = s; // class2 pre, min position (all same residue per layer)
        int post0_suf[3] = {INF,INF,INF};
        int post0_ex = -1, post0_exr = -1;
        int postInMin[3] = {INF,INF,INF};
        bool postInActive = false;
        int post2[3] = {INF,INF,INF};
        for (int w=0; w<Ww; ++w) { curBuf[w] = 0; nxtBuf[w] = 0; }

        if (snap) {
            snap->preBase.assign(m+1, INF);
            snap->post0_suf.assign((m+1)*3, INF);
            snap->post0_ex.assign(m+1, -1);
            snap->post0_exr.assign(m+1, -1);
            snap->post2.assign((m+1)*3, INF);
            snap->postInMin.assign((m+1)*3, INF);
            snap->postInActive.assign(m+1, 0);
            snap->bits.assign(m+1, vector<uint64_t>(Ww, 0ULL));
            snap->preBase[0] = preBase;
            for (int r=0;r<3;r++){ snap->post0_suf[r]=post0_suf[r]; snap->post2[r]=post2[r]; snap->postInMin[r]=postInMin[r]; }
            snap->post0_ex[0]=post0_ex; snap->post0_exr[0]=post0_exr;
            snap->postInActive[0]=postInActive;
        }

        for (int j = 0; j < m; ++j) {
            uint32_t Vnext = (uint32_t)(Q[s] ^ Cp[j+1]);
            int idNext = getId(Vnext);
            int idCur = getId((uint32_t)(Q[s] ^ Cp[j]));
            int rpre = (s + 2*j) % 3;
            int rn = (rpre + 2) % 3;

            int nPreBase = INF;
            int nPost0_suf[3] = {INF,INF,INF};
            int nPost0_ex = -1, nPost0_exr = -1;
            int nPost2[3] = {INF,INF,INF};
            int nPostInMin[3] = {INF,INF,INF};
            bool nPostInActive = false;

            // --- pre class2 normal to q <= n ---
            bool safeInjection = false;
            if (preBase < INF) {
                int v = nextOcc(idNext, rn, preBase, n - 1);
                if (v < INF) nPreBase = min(nPreBase, v);
                // safe q == n class2
                if (idNext == idN && (n % 3) == rn && n > preBase) {
                    // residue diff ensures >=2 if q>p? rn=(rpre+2)%3 and q residue n
                    safeInjection = true;
                }
            }
            // --- pre crossing Mid dReq = 2 ---
            if (preBase < INF) {
                int rq = ((2*(n%3)) - rpre - 2) % 3; if (rq < 0) rq += 3;
                int mid = nextOcc(idNext, rq, n, endp);
                if (mid < INF) nPost0_suf[rq] = min(nPost0_suf[rq], mid);
            }

            // --- post class1 transitions ---
            // effective source min per residue for state0
            int eff0[3];
            for (int r=0;r<3;r++) {
                eff0[r] = post0_suf[r];
                if (post0_ex >= 0 && post0_exr == r) eff0[r] = min(eff0[r], post0_ex);
            }
            // nonW class1 state0 -> next state0
            for (int r=0;r<3;r++) {
                if (eff0[r] < INF) {
                    int r2 = (r+1)%3;
                    int v = nextOcc(idNext, r2, eff0[r] + 3, endp);
                    if (v < INF) nPost0_suf[r2] = min(nPost0_suf[r2], v);
                }
            }
            // state1 bitset nonW -> post2
            for (int r=0;r<3;r++) {
                if (postInMin[r] < INF) {
                    int r2 = (r+1)%3;
                    int v = nextOcc(idNext, r2, postInMin[r] + 3, endp);
                    if (v < INF) nPost2[r2] = min(nPost2[r2], v);
                }
            }
            // state2 nonW -> post2
            for (int r=0;r<3;r++) {
                if (post2[r] < INF) {
                    int r2 = (r+1)%3;
                    int v = nextOcc(idNext, r2, post2[r] + 3, endp);
                    if (v < INF) nPost2[r2] = min(nPost2[r2], v);
                }
            }

            // --- W transitions to postIn bitset, target q in [n+1, endp] ---
            {
                int qlo = n + 1, qhi = endp;
                int wStart = n / 64;
                int wEnd = endp / 64;
                const uint64_t* valCur = (idCur >= 0 ? &valBits[(size_t)idCur * Ww] : nullptr);
                const uint64_t* valNxt = (idNext >= 0 ? &valBits[(size_t)idNext * Ww] : nullptr);
                int minWord = INF;
                if (postInActive) {
                    for (int r=0;r<3;r++) if (postInMin[r] < INF) minWord = min(minWord, postInMin[r] >> 6);
                }
                int maxSufT = -1;
                int minSufWord = INF;
                int finiteMask = 0;
                for (int r=0;r<3;r++) if (post0_suf[r] < INF) {
                    maxSufT = max(maxSufT, post0_suf[r]);
                    minSufWord = min(minSufWord, post0_suf[r] >> 6);
                    finiteMask |= (1 << r);
                }
                if (post0_ex >= 0) minWord = min(minWord, post0_ex >> 6);
                if (minSufWord < INF) minWord = min(minWord, minSufWord);
                if (valNxt && wStart <= wEnd && minWord < INF) {
                    int ws = max(wStart, minWord);
                    int maxSufWord = (maxSufT >= 0 ? (maxSufT >> 6) : -1);
                    uint64_t lowMask = ~0ULL, highMask = ~0ULL;
                    if (ws == wStart) {
                        int loBit = qlo - wStart*64;
                        if (loBit <= 0) lowMask = ~0ULL; else if (loBit >= 64) lowMask = 0ULL; else lowMask = (~0ULL << loBit);
                    }
                    if (wEnd * 64 + 63 > qhi) {
                        int sh = qhi - wEnd * 64 + 1;
                        if (sh < 64) highMask = ((1ULL << sh) - 1ULL);
                    }
                    // precompute union mask for finite residues if all bits valid
                    // all3 finite => no residue mask needed
                    int state1WordMin = INF;
                    if (postInActive) {
                        for (int r=0;r<3;r++) if (postInMin[r] < INF) state1WordMin = min(state1WordMin, postInMin[r] >> 6);
                    }
                    uint64_t carry = 0;
                    for (int w = ws; w <= wEnd; ++w) {
                        uint64_t src = 0;
                        if (postInActive && w >= state1WordMin) src = curBuf[w];
                        if (valCur) {
                            uint64_t vword = valCur[w];
                            if (vword) {
                                if (w > maxSufWord) {
                                    // all finite residues valid
                                    if (finiteMask == 7) src |= vword;
                                    else {
                                        uint64_t um = 0;
                                        for (int r=0;r<3;r++) if (finiteMask & (1<<r)) um |= resMaskW[w][r];
                                        src |= (vword & um);
                                    }
                                } else {
                                    uint64_t mask = 0;
                                    for (int r=0;r<3;r++) {
                                        int t = post0_suf[r];
                                        if (t >= INF) continue;
                                        if (w > (t >> 6)) {
                                            mask |= resMaskW[w][r];
                                        } else if (w == (t >> 6)) {
                                            mask |= (resMaskW[w][r] & threshMask(w, t));
                                        }
                                    }
                                    src |= (vword & mask);
                                }
                            }
                            if (post0_ex >= 0 && (post0_ex >> 6) == w)
                                src |= (1ULL << (post0_ex & 63));
                        }
                        uint64_t shifted = (src << 1) | carry;
                        carry = src >> 63;
                        uint64_t out = shifted & valNxt[w];
                        if (w == ws) out &= lowMask;
                        if (w == wEnd) out &= highMask;
                        nxtBuf[w] = out;
                        if (out) {
                            nPostInActive = true;
                            for (int r=0;r<3;r++) {
                                if (nPostInMin[r] == INF) {
                                    uint64_t x = out & resMaskW[w][r];
                                    if (x) nPostInMin[r] = w*64 + __builtin_ctzll(x);
                                }
                            }
                        }
                    }
                } else {
                    nPostInActive = false;
                }
            }

            // merge safe injection point n into next post0
            if (safeInjection) {
                int r = n % 3;
                if (nPost0_suf[r] > n) {
                    // n not covered by suffix
                    nPost0_ex = n; nPost0_exr = r;
                }
            }

            // update states
            preBase = nPreBase;
            for (int r=0;r<3;r++) {
                post0_suf[r] = nPost0_suf[r];
                post2[r] = nPost2[r];
                postInMin[r] = nPostInMin[r];
            }
            post0_ex = nPost0_ex; post0_exr = nPost0_exr;
            postInActive = nPostInActive;
            curBuf.swap(nxtBuf);
            if (snap) {
                snap->preBase[j+1] = preBase;
                for (int r=0;r<3;r++) {
                    snap->post0_suf[(j+1)*3+r] = post0_suf[r];
                    snap->post2[(j+1)*3+r] = post2[r];
                    snap->postInMin[(j+1)*3+r] = postInMin[r];
                }
                snap->post0_ex[j+1] = post0_ex;
                snap->post0_exr[j+1] = post0_exr;
                snap->postInActive[j+1] = postInActive;
                if (postInActive) {
                    // store range only? store all words for simplicity
                    for (int w=0; w<Ww; ++w) snap->bits[j+1][w] = curBuf[w];
                }
            }
            bool alive = (preBase < INF || post0_suf[0]<INF||post0_suf[1]<INF||post0_suf[2]<INF||
                          post0_ex>=0 || postInActive || post2[0]<INF||post2[1]<INF||post2[2]<INF);
            if (!alive) return false;
        }
        // final acceptance at endp
        int rEnd = endp % 3;
        if (post0_ex == endp) return true;
        if (post0_suf[rEnd] <= endp) return true;
        if (post2[rEnd] <= endp) return true;
        if (postInActive && ((endp>>6) < Ww)) {
            if ((curBuf[endp>>6] >> (endp & 63)) & 1ULL) return true;
        }
        return false;
    }

    // s == 0 special: all blocks class2 OR all blocks class1 with linear W-run.
    // We reuse simplified per-class DP.
    bool solveS0() {
        // try class2 all blocks
        {
            // DP over layers with min per residue (class2 nonW)
            int cur[3] = {INF,INF,INF};
            cur[0] = 0; // position 0 residue0
            for (int j=0;j<m;j++) {
                uint32_t Vnext = (uint32_t)Cp[j+1];
                int idNext = getId(Vnext);
                int nxt[3] = {INF,INF,INF};
                for (int r=0;r<3;r++) if (cur[r]<INF) {
                    int r2=(r+2)%3;
                    int v = nextOcc(idNext, r2, cur[r], n);
                    if (v<INF) nxt[r2]=min(nxt[r2],v);
                }
                for (int r=0;r<3;r++) cur[r]=nxt[r];
            }
            if (cur[n%3] <= n) return true;
        }
        // class1 all blocks with W-run linear and endpoint condition automatic (n>m)
        {
            // states: 0 before W (suffix), 1 in W bitset, 2 after W (suffix)
            // residue fixed per layer = j%3
            // layer0: before state singleton 0
            int b_suf = INF, b_extra = 0;
            int a_suf = INF;
            bool inActive = false;
            int inMin = INF;
            // clear curBuf range [0,n]
            for (int w=0; w<Ww; ++w) curBuf[w]=0;
            for (int j=0;j<m;j++) {
                uint32_t Vnext = (uint32_t)Cp[j+1];
                int idNext = getId(Vnext);
                int idCur = getId((uint32_t)Cp[j]);
                int rpre = j % 3;
                int rn = (rpre+1)%3;
                int nb_suf=INF, nb_extra=-1, na_suf=INF;
                bool ninActive=false; int ninMin=INF;
                int eff0=min(b_suf, b_extra>=0?b_extra:INF);
                // nonW from state0 -> next state0
                if (eff0<INF) {
                    int v=nextOcc(idNext,rn,eff0+3,n);
                    if (v<INF) nb_suf=min(nb_suf,v);
                }
                // nonW from state1 -> state2
                if (inMin<INF) {
                    int v=nextOcc(idNext,rn,inMin+3,n);
                    if (v<INF) na_suf=min(na_suf,v);
                }
                // nonW from state2 -> state2
                if (a_suf<INF) {
                    int v=nextOcc(idNext,rn,a_suf+3,n);
                    if (v<INF) na_suf=min(na_suf,v);
                }
                // W transitions bitset range [0,n]
                {
                    int wStart=0, wEnd=n/64;
                    const uint64_t* valCur = (idCur>=0? &valBits[(size_t)idCur*Ww] : nullptr);
                    const uint64_t* valNxt = (idNext>=0? &valBits[(size_t)idNext*Ww] : nullptr);
                    uint64_t carry=0;
                    for (int w=wStart; w<=wEnd; ++w) {
                        uint64_t src=0;
                        if (inActive) src|=curBuf[w];
                        if (valCur) {
                            uint64_t vword=valCur[w];
                            if (vword) {
                                uint64_t mask = resMaskW[w][rpre] & rangeMaskWord(w,0,n);
                                if (b_suf<INF) mask &= threshMask(w,b_suf);
                                else mask=0;
                                src |= (vword & mask);
                            }
                            if (b_extra>=0 && (b_extra>>6)==w) src |= (1ULL<<(b_extra&63));
                        }
                        uint64_t shifted=(src<<1)|carry;
                        carry=src>>63;
                        uint64_t out=0;
                        if (shifted && valNxt) out = shifted & valNxt[w] & rangeMaskWord(w,0,n);
                        nxtBuf[w]=out;
                        if (out) {
                            ninActive=true;
                            if (ninMin==INF) ninMin=w*64+__builtin_ctzll(out);
                        }
                    }
                }
                b_suf=nb_suf; b_extra=nb_extra; a_suf=na_suf; inActive=ninActive; inMin=ninMin;
                curBuf.swap(nxtBuf);
            }
            int rn0=n%3;
            if (b_extra==n) return true;
            if (b_suf<=n && rn0==((m%3))) return true; // residue fixed m%3
            if (a_suf<=n && rn0==((m%3))) return true;
            if (inActive && ((curBuf[n>>6]>>(n&63))&1ULL)) return true;
        }
        return false;
    }

    // Backtracking for O1 to get block boundary positions in doubled A
    vector<int> backtrackO1(int s, SnapO1& sn) {
        int endp2 = s + n;
        vector<int> pos(m+1);
        pos[m] = endp2;
        // state types: 0=PRE0, 1=PRE1, 2=PRE2, 3=POST
        // final state is POST
        // We can determine current state among multiple if final accepted; start with POST if postBase reachable
        int state = 3;
        int q = endp2;
        // verify POST membership; yes solveO1 returned true only via postBase
        for (int j = m; j >= 1; --j) {
            // transitions from layer j-1 to j using block B[j-1]
            uint32_t Vj = (uint32_t)(Q[s] ^ Cp[j]);
            uint32_t Vprev = (uint32_t)(Q[s] ^ Cp[j-1]);
            int idVj = getId(Vj);
            (void)idVj;
            int rprev = (s + (j-1)) % 3;
            int rj = (s + j) % 3;
            // previous states snapshot at layer j-1
            int p0_suf = sn.pre0_suf[j-1];
            int p0_ex = sn.pre0_extra[j-1];
            int p2 = sn.pre2[j-1];
            int pInMin = sn.preInMin[j-1];
            bool pInAct = sn.preInActive[j-1];
            int pPost[3] = { sn.postBase[(j-1)*3], sn.postBase[(j-1)*3+1], sn.postBase[(j-1)*3+2] };
            auto bitInPrev = [&](int p) -> bool {
                if (p < 0 || p >= 2*n+1) return false;
                return ((sn.bits[j-1][p>>6] >> (p&63)) & 1ULL) != 0;
            };
            int newState = -1, newP = -1;
            if (state == 3) { // current POST (q)
                // 1) POST same via class2 (if prev post p < q and residue diff2)
                int rr = (q % 3 + 1) % 3; // source residue = q-2 mod3 = q+1 mod3
                if (pPost[rr] < INF && pPost[rr] < q && (q - pPost[rr]) % 3 == 2) {
                    newState = 3; newP = pPost[rr];
                }
                // 2) crossing from PRE states (q > n)
                if (newState == -1 && q > n) {
                    int dReq = 1;
                    // try PRE0 eff, PRE2, PRE1
                    int cand[3] = { min(p0_suf, p0_ex>=0?p0_ex:INF), p2, pInMin };
                    int stId[3] = {0,2,1};
                    for (int t=0;t<3 && newState==-1;t++) {
                        int p = cand[t];
                        if (p >= INF || p >= n) continue;
                        int d = ((2*((n - p)%3) - (q - p)) % 3 + 3) % 3;
                        if (d == dReq) {
                            // Mid block length q-p >0; valid
                            newState = stId[t]; newP = p;
                        }
                    }
                }
                // 3) safe q == n from PRE class1 normal block
                if (newState == -1 && q == n) {
                    // nonW sources: min p among PRE states with q >= p+4, residue q == rj
                    int cand[3] = { min(p0_suf, p0_ex>=0?p0_ex:INF), p2, pInMin };
                    int stId[3] = {0,2,1};
                    if ((n % 3) == rj) {
                        for (int t=0;t<3 && newState==-1;t++) {
                            int p = cand[t];
                            if (p < INF && p + 3 < q) { newState = stId[t]; newP = p; }
                        }
                    }
                    // W sources p = n-1 in PRE0 or PRE1
                    if (newState == -1 && (n-1)%3 == rprev) {
                        uint32_t VprevVal = Vprev;
                        int p = n-1;
                        bool in0 = false;
                        if (p0_ex == p) in0 = true;
                        if (p0_suf <= p && (p%3)==rprev && (uint32_t)Q[p] == VprevVal) in0 = true;
                        if (in0) { newState = 0; newP = p; }
                        else if (pInAct && bitInPrev(p)) { newState = 1; newP = p; }
                    }
                }
            } else if (state == 1) { // current PRE1 bitset q
                // predecessor must be q-1 in PRE0 or PRE1 prev
                int p = q-1;
                if (p >= 0 && (p%3)==rprev) {
                    uint32_t VprevVal = Vprev;
                    bool in0 = false;
                    if (p0_ex == p) in0 = true;
                    if (p0_suf <= p && (p%3)==rprev && (uint32_t)Q[p] == VprevVal) in0 = true;
                    if (in0) { newState = 0; newP = p; }
                    else if (pInAct && bitInPrev(p)) { newState = 1; newP = p; }
                }
            } else if (state == 0) { // current PRE0 scalar q
                int p = min(p0_suf, p0_ex>=0?p0_ex:INF);
                if (p < INF && p + 3 < q) { newState = 0; newP = p; }
            } else if (state == 2) { // current PRE2 scalar q
                // from PRE2 or PRE1 via nonW class1
                int p2p = p2;
                if (p2p < INF && p2p + 3 < q) { newState = 2; newP = p2p; }
                else if (pInMin < INF && pInMin + 3 < q) { newState = 1; newP = pInMin; }
            }
            if (newState == -1) {
                // should not happen
                cerr << "backtrack O1 failed at j=" << j << " state=" << state << " q=" << q << "\n";
                return {};
            }
            pos[j-1] = newP;
            state = newState;
            q = newP;
        }
        return pos;
    }

    vector<int> backtrackO2(int s, SnapO2& sn) {
        int endp2 = s + n;
        vector<int> pos(m+1);
        pos[m] = endp2;
        // states: 0=PRE (class2), 1=POST0, 2=POST1(bitset), 3=POST2
        // determine final state
        int rEnd = endp2 % 3;
        int state = -1;
        if (sn.post0_ex[m] == endp2 || sn.post0_suf[m*3+rEnd] <= endp2) state = 1;
        else if (sn.post2[m*3+rEnd] <= endp2) state = 3;
        else if (sn.postInActive[m] && ((sn.bits[m][endp2>>6]>>(endp2&63))&1ULL)) state = 2;
        int q = endp2;
        for (int j = m; j >= 1; --j) {
            uint32_t Vprev = (uint32_t)(Q[s] ^ Cp[j-1]);
            int rprev = (s + 2*(j-1)) % 3;
            int rj = (s + 2*j) % 3;
            int pPre = sn.preBase[j-1];
            int p0_suf[3] = { sn.post0_suf[(j-1)*3], sn.post0_suf[(j-1)*3+1], sn.post0_suf[(j-1)*3+2] };
            int p0_ex = sn.post0_ex[j-1];
            int p0_exr = sn.post0_exr[j-1];
            int p2[3] = { sn.post2[(j-1)*3], sn.post2[(j-1)*3+1], sn.post2[(j-1)*3+2] };
            int pInMin[3] = { sn.postInMin[(j-1)*3], sn.postInMin[(j-1)*3+1], sn.postInMin[(j-1)*3+2] };
            bool pInAct = sn.postInActive[j-1];
            auto bitInPrev = [&](int p)->bool {
                if (p<0 || p>=2*n+1) return false;
                return ((sn.bits[j-1][p>>6]>>(p&63))&1ULL)!=0;
            };
            int newState=-1, newP=-1;
            if (state == 1) { // current POST0 q
                // 1) nonW class1 from POST0 prev
                int r = (q % 3 + 2) % 3; // source residue = q-1 mod3
                int eff = p0_suf[r];
                if (p0_ex >= 0 && p0_exr == r) eff = min(eff, p0_ex);
                if (eff < INF && eff + 3 < q) {
                    newState = 1; newP = eff;
                }
                // 2) crossing Mid from PRE (class2, dReq=2), q>n
                if (newState == -1 && q > n && pPre < INF && pPre < n) {
                    int d = ((2*((n - pPre)%3) - (q - pPre)) % 3 + 3) % 3;
                    if (d == 2) { newState = 0; newP = pPre; }
                }
                // 3) safe q==n from PRE class2 normal block
                if (newState == -1 && q == n && pPre < INF) {
                    if ((n - pPre) % 3 == 2 && n > pPre) {
                        newState = 0; newP = pPre;
                    }
                }
            } else if (state == 2) { // current POST1 bitset q
                int p = q - 1;
                if (p >= n) {
                    // check prev POST0 membership
                    int r = p % 3;
                    int eff = p0_suf[r];
                    if (p0_ex >= 0 && p0_exr == r) eff = min(eff, p0_ex);
                    bool in0 = false;
                    if (p0_ex == p) in0 = true;
                    if (p0_suf[r] <= p && (uint32_t)Q[p] == Vprev) in0 = true;
                    // extra membership
                    if (p0_ex == p) in0 = true;
                    if (in0) { newState = 1; newP = p; }
                    else if (pInAct && bitInPrev(p)) { newState = 2; newP = p; }
                }
            } else if (state == 3) { // current POST2 q
                int r = (q % 3 + 2) % 3; // source residue
                if (pInMin[r] < INF && pInMin[r] + 3 < q) {
                    newState = 2; newP = pInMin[r];
                } else if (p2[r] < INF && p2[r] + 3 < q) {
                    newState = 3; newP = p2[r];
                }
            } else if (state == 0) { // current PRE class2 q
                int p = pPre;
                if (p < INF && p < q && (q - p) % 3 == 2) {
                    newState = 0; newP = p;
                }
            }
            if (newState == -1) {
                cerr << "backtrack O2 failed at j=" << j << " state=" << state << " q=" << q << "\n";
                return {};
            }
            pos[j-1] = newP;
            state = newState;
            q = newP;
        }
        return pos;
    }

    // ---- Construct actual operation sequence from final safe boundaries and marker ----
    // Token game on boundary indices 0..n-1.
    // We have final safe set S and marker s. We reconstruct sequence by simulating
    // macro clearing on blocks with original boundaries, using local move sequences.
    // Token list: maintain circular doubly linked list of currently alive boundaries.
    // We'll implement operations directly on blocks via safe vertices.

    // Represent alive boundaries in a vector/list? n<=2000, we can simulate with vector O(n^2) worst 4e6 okay.
    // For block routines, we need move directions R/L and actual deletion.

    struct Ops {
        vector<int> ops; // 1 or 2
    };

    // We'll build operations by simulating boundary list with std::list and iterator? 
    // Simpler: blocks between safe boundaries; we know current alive boundaries subset; operations delete marked nodes.
    // Use a cyclic doubly linked list over original boundaries 0..n-1 with alive flag and prev/next arrays.
    vector<int> nxtB, prvB;
    vector<char> aliveB;
    int marker;
    int opCount;
    vector<int> resultOps;

    void initBoundary(int n_) {
        nxtB.resize(n_); prvB.resize(n_); aliveB.assign(n_, 1);
        for (int i=0;i<n_;i++){ nxtB[i]=(i+1)%n_; prvB[i]=(i+n_-1)%n_; }
        marker = 0;
        resultOps.clear();
    }
    inline void moveR() {
        // op1: delete successor, marker = next of deleted
        int d = nxtB[marker];
        int nm = nxtB[d];
        prvB[nm] = marker; nxtB[marker] = nm;
        aliveB[d] = 0;
        marker = nm;
        resultOps.push_back(1);
    }
    inline void moveL() {
        int d = prvB[marker];
        int nm = prvB[d];
        nxtB[nm] = marker; prvB[marker] = nm;
        aliveB[d] = 0;
        marker = nm;
        resultOps.push_back(2);
    }
    // R move stays within block currently at marker toward its clockwise end (safe boundary).
    // We'll implement local block sequences using only direction moves; they automatically work on alive list.

    // Clear a category1 block: token at its start safe boundary A, block length l=3s+1 (l>=4, s>=1),
    // ends at same boundary A, all internal marks deleted.
    // Sequence: R, (R,R,L)^(s-1), R, L. Wait earlier for L=3s marks, l=L+1=3s+1;
    // s=(l-1)/3. We derived sequence R + (R,R,L)^{s-1} + R + L.
    // Verify: for l=4 s=1: R,R,L deletes 3 marks ends A.
    void clearType1Block(int l) {
        int s = (l - 1) / 3;
        moveR();
        for (int i = 0; i < s - 1; ++i) { moveR(); moveR(); moveL(); }
        moveR();
        moveL();
    }
    // For chain clearing with interleaving, we need a version that reaches far endpoint B
    // after deleting all but one mark, without final L. Sequence R, (R,R,L)^{s-1}, R ends at B
    // leaving one mark inside block. Then caller clears next chain; then finishType1BlockFar() does L.
    void gotoFarType1Block(int l) {
        int s = (l - 1) / 3;
        moveR();
        for (int i = 0; i < s - 1; ++i) { moveR(); moveR(); moveL(); }
        moveR();
    }
    // Cross a category2 block: token at start boundary A, block length l=3s+2 (l>=2),
    // ends at far endpoint B, clears all marks.
    // For L=l-1=3s+1 marks. s=0 (l=2): sequence R.
    // s>=1 (l=5 etc): sequence R, (R,R,L)^{s-1}, R, L, R? derived: R + (RR L)^{s-1} + R + L + R? Wait earlier for L=3s+1 used s parameter conflict.
    // Let L=3q+1. Sequence: R + (R,R,L)^{q-1?} ... recheck:
    // For L=4 (q=1): R, R, L, R.
    // Derive with q=(L-1)/3. Start after first R state (0,L-2)=(0,3q-1).
    // Apply (R,R,L) q-1 times -> (0,2). Then R -> (1,0), L -> endpoint A residual1, R -> B.
    // Total: R + (R,R,L)^{q-1} + R + L + R.
    // For l=2, L=1 q=0 special: R.
    // For l=5, L=4 q=1: R + R + L + R = R,R,L,R correct.
    void crossType2Block(int l) {
        int L = l - 1;
        int q = (L - 1) / 3; // L=3q+1
        if (q == 0) { moveR(); return; }
        moveR();
        for (int i = 0; i < q - 1; ++i) { moveR(); moveR(); moveL(); }
        moveR();
        moveL();
        moveR();
    }

    // Clear a chain of consecutive type1 blocks starting from vertex at one end,
    // blocks in clockwise order have lengths lens[0..k-1], token at start of lens[0],
    // returns to same start vertex after clearing all. (No W inside chain.)
    void clearType1Chain(int startVertex, const vector<int>& lens, bool clockwise) {
        // We can implement recursively/iteratively using gotoFar/finish.
        // If only one block: clearType1Block.
        // If multiple: for first block in travel direction, gotoFar, recursively clear rest,
        // then move back across first block residual.
        // We'll write recursive function taking index range direction.
        if (lens.empty()) return;
        // We need actual blocks ordered in travel direction from startVertex.
        if (clockwise) {
            clearType1ChainRec(lens, 0, 1);
        } else {
            // reverse order: travel counterclockwise; local R direction? Our block routines assume travel from start A clockwise to end B.
            // If traveling counterclockwise, we can swap R/L roles: clearType1Block mirrored.
            // We'll handle by creating a transformed routine with mirrored moves.
            clearType1ChainRecCCW(lens);
        }
    }
    void clearType1ChainRec(const vector<int>& lens, int idx, int dir) {
        // dir=1 clockwise; assumes token at start endpoint of lens[idx] in dir direction
        if (dir == 1) {
            if (idx == (int)lens.size() - 1) {
                clearType1Block(lens[idx]);
                return;
            }
            gotoFarType1Block(lens[idx]);
            clearType1ChainRec(lens, idx + 1, dir);
            // token at far endpoint of block idx, residual one mark; move L crosses back to start
            moveL();
        } else {
            // counterclockwise: use mirrored sequence
            if (idx == (int)lens.size() - 1) {
                clearType1BlockCCW(lens[idx]);
                return;
            }
            gotoFarType1BlockCCW(lens[idx]);
            clearType1ChainRec(lens, idx + 1, dir);
            moveR(); // mirror of L
        }
    }
    void clearType1ChainRecCCW(const vector<int>& lens) {
        clearType1ChainRec(lens, 0, -1);
    }
    // Mirrored type1 block routines: swap R<->L.
    void clearType1BlockCCW(int l) {
        int s = (l - 1) / 3;
        moveL();
        for (int i = 0; i < s - 1; ++i) { moveL(); moveL(); moveR(); }
        moveL();
        moveR();
    }
    void gotoFarType1BlockCCW(int l) {
        int s = (l - 1) / 3;
        moveL();
        for (int i = 0; i < s - 1; ++i) { moveL(); moveL(); moveR(); }
        moveL();
    }
    void crossType2BlockCCW(int l) {
        int L = l - 1;
        int q = (L - 1) / 3;
        if (q == 0) { moveL(); return; }
        moveL();
        for (int i = 0; i < q - 1; ++i) { moveL(); moveL(); moveR(); }
        moveL();
        moveR();
        moveL();
    }

    // Internal mid first-exit path from marked token at boundary0 inside block between safe A and B.
    // We have block length l, offset j from A to boundary0, p=j-1 marks left, q=l-1-j marks right.
    // Target: d==1 -> exit A with residual cat2 (reach state (1,0) then L)
    //         d==2 -> exit B with residual cat2 (reach state (0,1) then R)
    // We execute moves on actual boundary list starting marker=boundary0 (marked).
    // State (p,q) token at marked node; move R/L as global.
    void internalExit(int l, int j) {
        int p = j - 1;
        int q = l - 1 - j;
        int d = (p - q) % 3; if (d < 0) d += 3;
        // target (1,0) if d==1, (0,1) if d==2
        // We'll reduce p,q using cycles:
        // if q>=4: R,R,L -> (p,q-3)
        // if p>=4: L,L,R -> (p-3,q)
        // For small states, BFS simple.
        // Build path greedily via BFS memo for states p,q<7; for larger reduce.
        while (p >= 4) {
            // L,L,R net p-3
            moveL(); moveL(); moveR();
            p -= 3;
        }
        while (q >= 4) {
            moveR(); moveR(); moveL();
            q -= 3;
        }
        // now p,q <=3; BFS path to target using internal transitions
        int tp = (d == 1 ? 1 : 0);
        int tq = (d == 1 ? 0 : 1);
        // small BFS over states 0..3 maybe transitions can increase one coord by1; use DFS
        // find path with BFS
        vector<pair<int,int>> Qb;
        map<pair<int,int>, pair<pair<int,int>,char>> par;
        Qb.push_back({p,q});
        par[{p,q}] = {{-1,-1},0};
        int head=0;
        while (head < (int)Qb.size()) {
            auto [a,b] = Qb[head++];
            if (a==tp && b==tq) break;
            // R: (a+1,b-2) if b>=2
            if (b>=2) {
                pair<int,int> ns={a+1,b-2};
                if (!par.count(ns)) { par[ns]={{a,b},'R'}; Qb.push_back(ns); }
            }
            // L: (a-2,b+1) if a>=2
            if (a>=2) {
                pair<int,int> ns={a-2,b+1};
                if (!par.count(ns)) { par[ns]={{a,b},'L'}; Qb.push_back(ns); }
            }
        }
        // reconstruct moves from target back to (p,q)
        vector<char> moves;
        pair<int,int> cur={tp,tq};
        while (!(cur.first==p && cur.second==q)) {
            auto it = par.find(cur);
            if (it == par.end()) { cerr << "internalExit BFS failed d=" << d << " p=" << p << " q=" << q << "\n"; return; }
            moves.push_back(it->second.second);
            cur = it->second.first;
        }
        reverse(moves.begin(), moves.end());
        for (char c : moves) {
            if (c=='R') moveR(); else moveL();
        }
        // final exit move: if target (1,0) move L to A; if (0,1) move R to B
        if (d == 1) moveL(); else moveR();
    }

    // Now construct full operations given pos[0..m] in doubled A starting at s.
    // We know final marker = s, final safe boundaries set S in 0..n-1, and final blocks lengths.
    // We'll simulate via our macro constructive using boundary list.
    vector<int> constructOps(int s, const vector<int>& pos, bool isO1) {
        // Build final safe boundaries in original labels: pos[j] % n, marker s.
        // Build blocks in marker order: lengths l[j]=pos[j]-pos[j-1] for j=1..m.
        // We'll use block structures in marker order vertices 0..m-1 where vertex0 is marker s.
        vector<int> lens(m);
        for (int j=0;j<m;j++) lens[j] = pos[j+1] - pos[j];
        // final safe boundaries in doubled order correspond vertex j = pos[j]%n, vertex0=marker s.
        // Find boundary0 location: position n absolute corresponds distance from s.
        // We know boundary0 may be safe (pos[j]==n) or internal in block k (pos[k]<n<pos[k+1]).
        int kSafe=-1, kMid=-1, joff=0;
        for (int j=0;j<=m;j++) if (pos[j]==n) kSafe=j;
        if (kSafe<0) {
            for (int j=0;j<m;j++) if (pos[j]<n && n<pos[j+1]) { kMid=j; joff = n - pos[j]; break; }
        }
        // Initialize boundary lists
        initBoundary(n);
        // We need categories/boundaries of blocks relative to marker order.
        // We'll construct operations leveraging actual boundary list and block routines.
        // Easier: During construction, we can identify blocks via their start/end safe labels and lengths.
        // We'll clear using routines with marker positioned at appropriate safe vertices.
        // Helper to move marker to a target safe boundary by local clearing? We rely on macro strategy.

        // Compute block start labels in marker order: pos[j] % n.
        vector<int> bstart(m), bend(m);
        for (int j=0;j<m;j++){ bstart[j]=pos[j]%n; bend[j]=pos[j+1]%n; }

        // category of block j: W l=1, '1' l>=2 mod3=1, '2' mod3=2, '0' mod3=0
        vector<int> cat(m);
        for (int j=0;j<m;j++) {
            if (lens[j]==1) cat[j]=-1; // W
            else cat[j] = lens[j]%3; // 0,1,2
        }

        // We'll need move marker to a safe vertex before clearing chains. In all our strategies,
        // token marker starts at boundary0 label 0 (original), which is:
        // - safe vertex k (vertex index relative marker?) if kSafe>=0: boundary0=pos[kSafe]=n -> original label0; relative marker pos index kSafe mod m. Vertex index in marker-order blocks: vertex j = start block j = pos[j]%n; boundary0 corresponds vertex kSafe mod m. So if kSafe==m treat vertex0 (marker).
        // - internal in block kMid, marker initial label0 is inside block kMid at offset joff from its start vertex kMid = pos[kMid]%n.
        // Our macro strategies for reachability:
        // We'll work in vertex indices 0..m-1 where vertex j = start of block j (marker-order), and block j goes vertex j -> vertex j+1.
        // Target final marker = vertex0 (label s). Initial token = boundary0.
        // We'll implement clearing blocks using their vertex indices and actual boundary labels.

        // Helper lambdas to manipulate by block index:
        // Clears a single type1/type2 block starting at its start endpoint (clockwise).
        // We assume marker is at block start boundary.
        auto atVertex = [&](int v) { return marker == bstart[(v%m+m)%m]; };

        // Global strategy will call clearing routines when marker at block start; if we need counterclockwise
        // clear from block's end endpoint, we use mirrored routines with marker at bend.

        // We'll implement a function to clear a chain of type1 blocks [from..] clockwise/counterclockwise.
        // But we need block indices/lens in travel order; routines use actual marker moves and don't need labels.
        // We just position marker at chain start endpoint.

        // Important: Some blocks may be W (lens=1) no marks; they remain walls.

        if (kSafe>=0) {
            // boundary0 safe vertex k = kSafe % m (if kSafe==m ->0)
            int k = kSafe % m;
            // Pattern: orientation O1 or O2; but construct based on actual categories:
            // Pre blocks 0..k-1, Post blocks k..m-1 in marker order.
            // For O1 (pre class1, post class2): Pre all class1 (W/1), Post all class2 (2).
            // For O2 (pre class2, post class1): Pre all class2, Post all class1.
            // Initial token at vertex k (boundary0); final target vertex0.
            // Need handle:
            // O1: Pre class1 (indices0..k-1), Post class2 (k..m-1).
            // Type2 arc = Post from vertex k to vertex0. Start token at k; traverse Post clockwise (k -> k+1 ... -> 0) crossing type2 blocks; end vertex0.
            // Before traverse, clear class1 run in Pre adjacent to vertex k (which is block k-1 going counterclockwise from k).
            // After traverse, clear class1 run in Pre adjacent to vertex0 (block0 going clockwise from0).
            // Pre is contiguous path vertex0 .. vertex k; W blocks may split into two runs at ends; nonW contiguous ensures only ends.
            // For O2: Pre class2 (0..k-1), Post class1 (k..m-1).
            // Type2 arc = Pre from vertex0 to k. Start token at vertex k = end of Pre arc. Traverse Pre counterclockwise from k across blocks k-1..0 ending vertex0.
            // Before traverse clear class1 run in Post adjacent to vertex k (block k going clockwise from k? Post is path k..m-1->0; adjacent to k is block k).
            // After ending vertex0, clear class1 run in Post adjacent to vertex0 (block m-1 going counterclockwise from0).
            // We'll write generic based on isO1:
            if (isO1) {
                // Pre is blocks 0..k-1 (class1), Post blocks k..m-1 (class2)
                // First clear trailing run of Pre from vertex k counterclockwise.
                vector<int> run;
                int jend = k-1;
                int idx = jend;
                while (idx >= 0 && cat[idx]==1) { run.push_back(lens[idx]); idx--; }
                bool allPre = (idx < 0);
                if (!run.empty()) clearType1Chain(k, run, false);
                // Traverse Post class2 clockwise k..m-1
                for (int t=0;t<m-k;t++) {
                    int bi=(k+t)%m;
                    crossType2Block(lens[bi]);
                }
                // Clear leading run of Pre from vertex0 clockwise unless already all Pre cleared
                if (!allPre) {
                    run.clear();
                    idx=0;
                    while (idx<k && cat[idx]==1) { run.push_back(lens[idx]); idx++; }
                    if (!run.empty()) clearType1Chain(0, run, true);
                }
            } else {
                // O2: Pre class2 blocks0..k-1, Post class1 blocks k..m-1
                vector<int> run;
                int idx=k;
                while (idx<m && cat[idx]==1) { run.push_back(lens[idx]); idx++; }
                bool allPost = (idx >= m);
                if (!run.empty()) clearType1Chain(k, run, true);
                // Traverse Pre type2 counterclockwise from vertex k to0
                for (int t=0;t<k;t++) {
                    int bi=(k-1-t+m)%m;
                    crossType2BlockCCW(lens[bi]);
                }
                if (!allPost && k < m) {
                    run.clear();
                    idx=m-1;
                    while (idx>=k && cat[idx]==1) { run.push_back(lens[idx]); idx--; }
                    if (!run.empty()) clearType1Chain(0, run, false);
                }
            }
        } else {
            // Internal: boundary0 inside block kMid, offset joff from block start.
            // Initial marker is boundary0 label0, inside block kMid.
            // Our O1/O2 pattern relative to Pre/Post classes and d condition.
            // We will perform internalExit(l, joff) which exits at endpoint A (start vertex kMid) if d==1,
            // or endpoint B (vertex kMid+1) if d==2, leaving residual type2 block of length2 between A/B,
            // with marker at exit endpoint.
            int k = kMid;
            int l = lens[k];
            // Determine d
            int p = joff - 1;
            int q = l - 1 - joff;
            int d = (p - q) % 3; if (d < 0) d += 3;
            // After internalExit residual block k now has length 2 (one mark) category2, and marker at:
            // d==1 -> vertex k (A), d==2 -> vertex k+1 (B).
            // For O1 (isO1): Pre class1, Post class2; our pattern d==1? Wait O1 preClass1 corresponds orientation dReq=1 for internal crossing!
            // In O1 solve, crossing Mid dReq=1, after crossing token at residual Mid endpoint side B? Actually internalExit d==1 exits at A (start of Mid=vertex k) leaving residual2; token at vertex k.
            // Then residual Mid block k category2 lies between vertex k and k+1; Post blocks k+1..m-1 category2; Pre 0..k-1 class1.
            // Treat residual Mid + Post as a single type2 arc from vertex k to vertex0? Blocks k (residual cat2), k+1...m-1 all type2, traversing clockwise from k crosses residual Mid then Post to0. Pre class1 is complement 0..k-1. Start token at k, target0. Clear type1 run in Pre adjacent to k counterclockwise? Wait Pre path vertices0..k; token at k, type2 arc starts at k going clockwise through Mid+Post to0; complement Pre from0 to k. Token at k can clear run at k end (blocks k-1...) counterclockwise then traverse Mid+Post clockwise to0 then clear run at0 clockwise. Same as O1 Safe with k blocks type2 starting at k, but note Mid block k already residual2; crossType2Block(2) works length2. So handle like O1 with type2 arc blocks k..m-1 and class1 run in Pre; starting vertex k. Yes residual Mid is block k in that arc.
            // If d==2, internalExit exits at B=vertex k+1 leaving residual Mid block k cat2 between k and k+1; marker at k+1.
            // For O2 (pre class2, post class1) with dReq=2: after crossing, residual Mid cat2 plus Pre class2 blocks0..k-1 form type2 arc from? Pre blocks0..k-1 from0 to k; residual Mid block k from k to k+1. Together type2 arc from vertex0 to vertex k+1. Marker at exit vertex k+1 (end of arc). Post class1 blocks k+1..m-1 complement from k+1 to0. Start token at k+1; traverse type2 arc counterclockwise from k+1 across residual Mid (block k) then Pre blocks k-1..0 ending0; then clear Post class1 complement? Before traverse clear class1 run in Post adjacent to start vertex k+1 clockwise blocks k+1...; after ending0 clear class1 run in Post adjacent vertex0 counterclockwise blocks m-1... This matches O2 Safe with "k'" = k+1 type2 prefix length k+1 (blocks0..k), Post class1 blocks k+1..m-1, start vertex k+1. Good.
            // So after internalExit, we can reduce to Safe strategy with effective split kEff:
            // if isO1 (d should be1): kEff=k; type2 blocks k..m-1; class1 blocks0..k-1; start vertex k.
            // if isO2 (d should be2): kEff=k+1; type2 blocks 0..k; class1 blocks k+1..m-1; start vertex k+1.
            // Note marker after internalExit: d==1 exits A=vertex k; d==2 exits B=vertex k+1. Matches.
            internalExit(l, joff);
            // Verify d matches orientation: O1 requires d==1, O2 d==2 per reachability. If not, bug.
            if (isO1) {
                int ke = k; // Pre blocks 0..ke-1
                vector<int> run;
                int jend = ke-1;
                int idx = jend;
                while (idx >= 0 && cat[idx]==1) { run.push_back(lens[idx]); idx--; }
                bool allPre = (idx < 0);
                if (!run.empty()) clearType1Chain(ke, run, false);
                // type2 arc blocks ke..m-1 (block k is residual Mid length2)
                for (int t=0;t<m-ke;t++) {
                    int bi=(ke+t)%m;
                    if (bi==k) crossType2Block(2);
                    else crossType2Block(lens[bi]);
                }
                if (!allPre) {
                    run.clear(); idx=0;
                    while (idx<ke && cat[idx]==1) { run.push_back(lens[idx]); idx++; }
                    if (!run.empty()) clearType1Chain(0, run, true);
                }
            } else {
                int ke = k+1; // Post blocks ke..m-1
                vector<int> run;
                int idx=ke;
                while (idx<m && cat[idx]==1) { run.push_back(lens[idx]); idx++; }
                bool allPost = (idx >= m);
                if (!run.empty()) clearType1Chain(ke, run, true);
                // type2 arc blocks 0..ke-1 counterclockwise from vertex ke (block k residual Mid)
                for (int t=0;t<ke;t++) {
                    int bi=(ke-1-t+m)%m;
                    if (bi==k) crossType2BlockCCW(2);
                    else crossType2BlockCCW(lens[bi]);
                }
                if (!allPost && ke < m) {
                    run.clear(); idx=m-1;
                    while (idx>=ke && cat[idx]==1) { run.push_back(lens[idx]); idx--; }
                    if (!run.empty()) clearType1Chain(0, run, false);
                }
            }
        }
        return resultOps;
    }


    // Find s=0 partition all class2; return true and pos if exists
    bool findS0Class2(vector<int>& pos) {
        vector<array<int,3>> snap(m+1);
        array<int,3> cur = {INF,INF,INF};
        cur[0]=0;
        snap[0]=cur;
        for (int j=0;j<m;j++) {
            int idNext = getId((uint32_t)Cp[j+1]);
            array<int,3> nxt = {INF,INF,INF};
            for (int r=0;r<3;r++) if (cur[r]<INF) {
                int r2=(r+2)%3;
                int v=nextOcc(idNext,r2,cur[r],n);
                if (v<INF) nxt[r2]=min(nxt[r2],v);
            }
            cur=nxt; snap[j+1]=cur;
        }
        if (cur[n%3] > n) return false;
        pos.assign(m+1,0); pos[m]=n;
        int q=n;
        for (int j=m;j>=1;j--) {
            int r=(q%3+1)%3; // source residue because add2
            int p=snap[j-1][r];
            if (p>=INF || p>=q) return false;
            pos[j-1]=p; q=p;
        }
        return true;
    }

    // Find s=0 partition all class1 with W-run; pos if exists
    bool findS0Class1(vector<int>& pos) {
        // snapshot scalars and bitsets per layer
        vector<int> sb_suf(m+1, INF), sb_ex(m+1,-1), sa_suf(m+1, INF), sinMin(m+1,INF);
        vector<uint8_t> sinAct(m+1,0);
        vector<vector<uint64_t>> bits(m+1, vector<uint64_t>(Ww,0));
        int b_suf=INF, b_ex=0, a_suf=INF, inMin=INF; bool inAct=false;
        for (int w=0;w<Ww;w++){ curBuf[w]=0; nxtBuf[w]=0; }
        sb_suf[0]=b_suf; sb_ex[0]=b_ex; sa_suf[0]=a_suf; sinMin[0]=inMin; sinAct[0]=inAct;
        for (int j=0;j<m;j++) {
            uint32_t Vnext=(uint32_t)Cp[j+1];
            int idNext=getId(Vnext);
            int idCur=getId((uint32_t)Cp[j]);
            int rpre=j%3, rn=(rpre+1)%3;
            int nb_suf=INF, nb_ex=-1, na_suf=INF, ninMin=INF; bool ninAct=false;
            int eff0=min(b_suf, b_ex>=0?b_ex:INF);
            if (eff0<INF) { int v=nextOcc(idNext,rn,eff0+3,n); if (v<INF) nb_suf=min(nb_suf,v); }
            if (inMin<INF) { int v=nextOcc(idNext,rn,inMin+3,n); if (v<INF) na_suf=min(na_suf,v); }
            if (a_suf<INF) { int v=nextOcc(idNext,rn,a_suf+3,n); if (v<INF) na_suf=min(na_suf,v); }
            {
                int wStart=0,wEnd=n/64;
                const uint64_t* valCur=(idCur>=0?&valBits[(size_t)idCur*Ww]:nullptr);
                const uint64_t* valNxt=(idNext>=0?&valBits[(size_t)idNext*Ww]:nullptr);
                uint64_t carry=0;
                for (int w=wStart;w<=wEnd;w++) {
                    uint64_t src=0;
                    if (inAct) src|=curBuf[w];
                    if (valCur) {
                        uint64_t vword=valCur[w];
                        if (vword) {
                            uint64_t mask=resMaskW[w][rpre]&rangeMaskWord(w,0,n);
                            if (b_suf<INF) mask&=threshMask(w,b_suf); else mask=0;
                            src|=(vword&mask);
                        }
                        if (b_ex>=0 && (b_ex>>6)==w) src|=(1ULL<<(b_ex&63));
                    }
                    uint64_t shifted=(src<<1)|carry; carry=src>>63;
                    uint64_t out=0;
                    if (shifted&&valNxt) out=shifted&valNxt[w]&rangeMaskWord(w,0,n);
                    nxtBuf[w]=out;
                    if (out){ ninAct=true; if(ninMin==INF) ninMin=w*64+__builtin_ctzll(out); }
                }
            }
            b_suf=nb_suf; b_ex=nb_ex; a_suf=na_suf; inMin=ninMin; inAct=ninAct;
            curBuf.swap(nxtBuf);
            sb_suf[j+1]=b_suf; sb_ex[j+1]=b_ex; sa_suf[j+1]=a_suf;
            sinMin[j+1]=inMin; sinAct[j+1]=inAct;
            if (inAct) for (int w=0;w<Ww;w++) bits[j+1][w]=curBuf[w];
        }
        // determine final state at q=n
        int state=-1;
        if (b_ex==n || (b_suf<=n && (n%3)==(m%3))) state=0;
        else if (a_suf<=n && (n%3)==(m%3)) state=2;
        else if (inAct && ((curBuf[n>>6]>>(n&63))&1ULL)) state=1;
        if (state==-1) return false;
        pos.assign(m+1,0); pos[m]=n;
        int q=n;
        auto bitInLayer = [&](int layer, int p)->bool {
            if (p<0 || p>=2*n+1) return false;
            return ((bits[layer][p>>6]>>(p&63))&1ULL)!=0;
        };
        for (int j=m;j>=1;j--) {
            int rprev=(j-1)%3;
            int p0_suf=sb_suf[j-1], p0_ex=sb_ex[j-1], p2=sa_suf[j-1], pInMin=sinMin[j-1];
            bool pInAct=sinAct[j-1];
            int newState=-1,newP=-1;
            if (state==1) {
                int p=q-1;
                if (p>=0 && (p%3)==rprev) {
                    uint32_t Vprev=(uint32_t)Cp[j-1];
                    bool in0=false;
                    if (p0_ex==p) in0=true;
                    if (p0_suf<=p && (p%3)==rprev && (uint32_t)Q[p]==Vprev) in0=true;
                    if (in0) { newState=0; newP=p; }
                    else if (pInAct && bitInLayer(j-1,p)) { newState=1; newP=p; }
                }
            } else if (state==0) {
                int p=min(p0_suf, p0_ex>=0?p0_ex:INF);
                if (p<INF && p+3<q) { newState=0; newP=p; }
            } else if (state==2) {
                if (p2<INF && p2+3<q) { newState=2; newP=p2; }
                else if (pInMin<INF && pInMin+3<q) { newState=1; newP=pInMin; }
            }
            if (newState==-1) return false;
            pos[j-1]=newP; state=newState; q=newP;
        }
        return true;
    }

    vector<int> constructOpsS0(const vector<int>& pos, bool allClass2) {
        vector<int> lens(m);
        for (int j=0;j<m;j++) lens[j]=pos[j+1]-pos[j];
        vector<int> cat(m);
        for (int j=0;j<m;j++) cat[j] = (lens[j]==1 ? -1 : lens[j]%3);
        initBoundary(n);
        if (allClass2) {
            // token at marker boundary 0 (which is vertex0)
            for (int j=0;j<m;j++) crossType2Block(lens[j]);
            return resultOps;
        }
        // all class1 with W-run
        // check if all blocks are nonW (cat==1)
        bool anyW=false; for(int j=0;j<m;j++) if(cat[j]==-1) anyW=true;
        if (!anyW) {
            // all blocks cat==1 (since n>m)
            clearType1Block(lens[0]); // returns marker to start vertex0
            // remaining blocks m-1 down to1 counterclockwise chain from vertex0
            vector<int> run;
            for (int j=m-1;j>=1;j--) run.push_back(lens[j]);
            if (!run.empty()) clearType1Chain(0, run, false);
        } else {
            // nonW runs at start and/or end
            vector<int> run;
            int idx=0;
            while (idx<m && cat[idx]==1) { run.push_back(lens[idx]); idx++; }
            if (!run.empty()) clearType1Chain(0, run, true);
            run.clear();
            idx=m-1;
            while (idx>=0 && cat[idx]==1) { run.push_back(lens[idx]); idx--; }
            if (!run.empty()) clearType1Chain(0, run, false);
        }
        return resultOps;
    }

    void solveCase() {
        // assume n>=2,m>=2
        if (n == m) {
            // handled outside
        }
        init((uint32_t)0);
        // s=0 first
        {
            vector<int> pos;
            if (findS0Class2(pos)) {
                auto ops = constructOpsS0(pos, true);
                cout << "Yes\n";
                for (int i=0;i<(int)ops.size();++i){ if(i) cout<<' '; cout<<ops[i]; }
                cout << '\n';
                return;
            }
            if (findS0Class1(pos)) {
                auto ops = constructOpsS0(pos, false);
                cout << "Yes\n";
                for (int i=0;i<(int)ops.size();++i){ if(i) cout<<' '; cout<<ops[i]; }
                cout << '\n';
                return;
            }
        }
        SnapO1 sn1; SnapO2 sn2;
        bool found = false;
        int foundS=-1, foundType=0;
        for (int s = 1; s < n && !found; ++s) {
            // quick check: can end total xor match? Q[s+n] = Q[s]^total; already total match, endp pos value Q[s]^Cp[m] = Q[s]^total = Q[s+n].
            if (solveO1(s, nullptr)) { found=true; foundS=s; foundType=1; }
            else if (solveO2(s, nullptr)) { found=true; foundS=s; foundType=2; }
        }
        if (found) {
            vector<int> pos;
            if (foundType == 1) {
                solveO1(foundS, &sn1);
                pos = backtrackO1(foundS, sn1);
            } else {
                solveO2(foundS, &sn2);
                pos = backtrackO2(foundS, sn2);
            }
            if (pos.empty() || (int)pos.size()!=m+1) {
                // fallback shouldn't happen
            }
            auto ops = constructOps(foundS, pos, foundType==1);
            // output
            cout << "Yes\n";
            for (int i=0;i<(int)ops.size();++i) {
                if (i) cout << ' ';
                cout << ops[i];
            }
            cout << '\n';
            return;
        }
        // s=0 case with reconstruction (to be completed)
        cout << "No\n";
    }
};

int main(){
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int c, t;
    if (!(cin >> c >> t)) return 0;
    for (int tc=0; tc<t; ++tc) {
        int n,m;
        cin >> n >> m;
        vector<int> A(n), B(m);
        for (int i=0;i<n;i++) cin >> A[i];
        for (int i=0;i<m;i++) cin >> B[i];
        uint32_t xa=0, xb=0;
        for (int x:A) xa ^= (uint32_t)x;
        for (int x:B) xb ^= (uint32_t)x;
        if (n == m) {
            bool ok = (A == B);
            if (ok) { cout << "Yes\n\n"; }
            else cout << "No\n";
            continue;
        }
        if (m == 1) {
            if (xa == xb) {
                cout << "Yes\n";
                for (int i=0;i<n-1;i++) { if(i) cout << ' '; cout << 1; }
                cout << '\n';
            } else cout << "No\n";
            continue;
        }
        if (xa != xb) { cout << "No\n"; continue; }
        Solver sol;
        sol.n=n; sol.m=m; sol.A=A; sol.B=B;
        sol.Cp.assign(m+1,0);
        for (int i=0;i<m;i++) sol.Cp[i+1]=sol.Cp[i]^B[i];
        sol.solveCase();
    }
    return 0;
}

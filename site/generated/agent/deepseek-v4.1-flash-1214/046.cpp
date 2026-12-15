#include <bits/stdc++.h>
using namespace std;

using ll = long long;
using i128 = __int128_t;

struct Monster {
    ll S, H, P;
};

struct Point {
    ll x;   // local x within block
    ll y;   // d = T - S
    int idx;
};

struct Frag {
    int blk;
    int l, r; // inclusive positions in hull[blk]
};

struct HullNode {
    int prev;
    Frag f;
};
static vector<HullNode> nodePool;

static int N;
static int Lmax;
static ll Tval;

static vector<ll> Hval; // 1..N, H[0]=0
static vector<ll> Pval; // 1..N
static vector<ll> dval; // 0..N, d[0]=0
static vector<char> activeFlag;

static const int BLOCK_SIZE = 1536;
static int Mblocks;
static vector<int> bl, br;
static vector<ll> totalH;
static vector<vector<Point>> hullv;
static vector<ll> offBlk;

static vector<ll> bit;
static inline void bitAdd(int i, ll v){
    for(; i<=N; i += i&-i) bit[i] += v;
}
static inline ll bitSum(int i){
    ll s=0;
    for(; i>0; i -= i&-i) s += bit[i];
    return s;
}

static inline bool badTurn(const Point& a, const Point& b, const Point& c){
    // pop b if slope(a,b) >= slope(b,c)
    ll dy1 = b.y - a.y, dx1 = b.x - a.x;
    ll dy2 = c.y - b.y, dx2 = c.x - b.x;
    return (i128)dy1 * dx2 >= (i128)dy2 * dx1;
}

static void rebuildBlock(int b){
    auto &v = hullv[b];
    v.clear();
    ll lx = 0;
    int l = bl[b], r = br[b];
    for(int i=l;i<=r;++i){
        if(activeFlag[i]){
            lx += Hval[i];
            Point np{lx, dval[i], i};
            while(v.size() >= 2 && badTurn(v[v.size()-2], v.back(), np)){
                v.pop_back();
            }
            v.push_back(np);
        }
    }
    totalH[b] = lx;
}

static inline int lowerBoundEdge(const vector<Point>& chain, int l, int r, ll dx, ll dy){
    // find first vertex index i in [l,r] such that edge slopes from i onward >= dy/dx
    int lo=0, hi=r-l;
    while(lo<hi){
        int mid=(lo+hi)>>1;
        int i=l+mid;
        ll edy = chain[i+1].y - chain[i].y;
        ll edx = chain[i+1].x - chain[i].x;
        if((i128)edy * dx < (i128)dy * edx) lo=mid+1;
        else hi=mid;
    }
    return l+lo;
}

static inline pair<int,int> getTangent(
    const vector<Point>& A, int al, int ar, ll offA,
    const vector<Point>& C, int cl, int cr, ll offC)
{
    int a=ar, b=cl;
    for(int it=0; it<64; ++it){
        ll dx = (offC - offA) + (C[b].x - A[a].x);
        ll dy = C[b].y - A[a].y;
        int na = lowerBoundEdge(A, al, ar, dx, dy);
        int nb = lowerBoundEdge(C, cl, cr, dx, dy);
        if(na==a && nb==b) return {a,b};
        a=na; b=nb;
    }
    // Fallback: local adjustment until slope is bracketed by both chains.
    for(int it=0; it<1000000; ++it){
        ll dx = (offC - offA) + (C[b].x - A[a].x);
        ll dy = C[b].y - A[a].y;
        if(a > al){
            ll pdy = A[a].y - A[a-1].y;
            ll pdx = A[a].x - A[a-1].x;
            if((i128)dy * pdx < (i128)pdy * dx){ --a; continue; }
        }
        if(a < ar){
            ll ndy = A[a+1].y - A[a].y;
            ll ndx = A[a+1].x - A[a].x;
            if((i128)dy * ndx > (i128)ndy * dx){ ++a; continue; }
        }
        if(b > cl){
            ll pdy = C[b].y - C[b-1].y;
            ll pdx = C[b].x - C[b-1].x;
            if((i128)dy * pdx < (i128)pdy * dx){ --b; continue; }
        }
        if(b < cr){
            ll ndy = C[b+1].y - C[b].y;
            ll ndx = C[b+1].x - C[b].x;
            if((i128)dy * ndx > (i128)ndy * dx){ ++b; continue; }
        }
        break;
    }
    return {a,b};
}

static vector<ll> diffSlope, diffConst;

static inline void addHinge(ll weight, ll dA, ll dD){
    if(weight<=0 || dA<=0) return;
    ll k = dD / dA;
    if(k >= (ll)Lmax) return;
    int start = (int)k + 1;
    if(start > Lmax) return;
    diffSlope[start] += (ll)((i128)weight * dA);
    diffConst[start] -= (ll)((i128)weight * dD);
}

// state of active hull edge stored at its left vertex id
static vector<ll> stStart, stDA, stDD;

static inline void finalizeEdge(int leftId, ll curP){
    ll sp = stStart[leftId];
    if(sp > curP){
        addHinge(sp - curP, stDA[leftId], stDD[leftId]);
    }
    stStart[leftId] = -1;
}

static inline void startEdge(int leftId, ll curP, ll dA, ll dD){
    stStart[leftId] = curP;
    stDA[leftId] = dA;
    stDD[leftId] = dD;
}

static inline int pushNode(int prevTop, int blk, int l, int r){
    HullNode nd;
    nd.prev = prevTop;
    nd.f = {blk, l, r};
    nodePool.push_back(nd);
    return (int)nodePool.size() - 1;
}

static void mergeIntoStack(int cb, ll offC, int& top, const vector<ll>& off){
    const auto& C = hullv[cb];
    int lenC = (int)C.size();
    if(lenC==0) return;
    while(true){
        if(top == -1){
            top = pushNode(-1, cb, 0, lenC-1);
            return;
        }
        HullNode node = nodePool[top];
        Frag F = node.f;
        int pprev = node.prev;
        const auto& A = hullv[F.blk];
        int al=F.l, ar=F.r;
        auto pr = getTangent(A, al, ar, off[F.blk], C, 0, lenC-1, offC);
        int aidx = pr.first, cidx = pr.second;
        if(aidx > al){
            if(aidx == ar){
                top = pushNode(top, cb, cidx, lenC-1);
            } else {
                int t1 = pushNode(pprev, F.blk, al, aidx);
                top = pushNode(t1, cb, cidx, lenC-1);
            }
            return;
        } else { // aidx == al
            if(pprev == -1){
                if(al == ar){
                    top = pushNode(top, cb, cidx, lenC-1);
                } else {
                    int t1 = pushNode(-1, F.blk, al, al);
                    top = pushNode(t1, cb, cidx, lenC-1);
                }
                return;
            }
            Frag P = nodePool[pprev].f;
            const auto& PA = hullv[P.blk];
            const Point& prev = PA[P.r];
            const Point& v = A[al];
            const Point& cc = C[cidx];
            ll dx1 = (off[F.blk] - off[P.blk]) + (v.x - prev.x);
            ll dy1 = v.y - prev.y;
            ll dx2 = (offC - off[F.blk]) + (cc.x - v.x);
            ll dy2 = cc.y - v.y;
            if((i128)dy1 * dx2 < (i128)dy2 * dx1){
                if(al == ar){
                    top = pushNode(top, cb, cidx, lenC-1);
                } else {
                    int t1 = pushNode(pprev, F.blk, al, al);
                    top = pushNode(t1, cb, cidx, lenC-1);
                }
                return;
            } else {
                top = pprev; // pop F
            }
        }
    }
}

static inline int blockOfIndex(int idx){
    if(idx==0) return 1;
    return (idx-1)/BLOCK_SIZE + 1;
}

// returns old hull edge spanning position p: (leftId,rightId,eSpan)
static bool findSpanning(const vector<Frag>& oldFrags, int b, const vector<Point>& oldHullB,
                         int p, int& outL, int& outR, int& outPos)
{
    int prevId = -1;
    int prevPos = -1;
    int posCounter = 0;
    for(const Frag& f : oldFrags){
        const vector<Point>& arr = (f.blk==b ? oldHullB : hullv[f.blk]);
        int len = f.r - f.l + 1;
        if(arr[f.r].idx <= p){
            prevId = arr[f.r].idx;
            prevPos = posCounter + (f.r - f.l);
            posCounter += len;
            continue;
        }
        if(arr[f.l].idx > p){
            if(prevId!=-1){
                outL = prevId;
                outR = arr[f.l].idx;
                outPos = prevPos;
                return true;
            } else {
                return false;
            }
        }
        // first idx > p inside [f.l, f.r]
        int lo=f.l, hi=f.r+1;
        while(lo<hi){
            int mid=(lo+hi)>>1;
            if(arr[mid].idx <= p) lo=mid+1;
            else hi=mid;
        }
        int pos = lo;
        if(pos > f.l){
            outL = arr[pos-1].idx;
            outR = arr[pos].idx;
            outPos = posCounter + (pos-1 - f.l);
            return true;
        } else {
            if(prevId!=-1){
                outL = prevId;
                outR = arr[f.l].idx;
                outPos = prevPos;
                return true;
            } else return false;
        }
    }
    return false;
}

int main(){
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int Lint;
    cin >> N >> Lint >> Tval;
    Lmax = Lint;
    vector<Monster> mons(N);
    for(int i=0;i<N;++i){
        cin >> mons[i].S >> mons[i].H >> mons[i].P;
    }
    // sort by S descending (d = T-S ascending)
    sort(mons.begin(), mons.end(), [](const Monster& a, const Monster& b){
        return a.S > b.S;
    });

    Hval.assign(N+1, 0);
    Pval.assign(N+1, 0);
    dval.assign(N+1, 0);
    activeFlag.assign(N+1, 0);
    activeFlag[0] = 1;
    for(int i=1;i<=N;++i){
        Hval[i] = mons[i-1].H;
        Pval[i] = mons[i-1].P;
        dval[i] = Tval - mons[i-1].S;
    }

    Mblocks = (N + BLOCK_SIZE - 1) / BLOCK_SIZE;
    bl.assign(Mblocks+1, 0);
    br.assign(Mblocks+1, 0);
    totalH.assign(Mblocks+1, 0);
    hullv.assign(Mblocks+1, {});
    offBlk.assign(Mblocks+1, 0);
    for(int b=1;b<=Mblocks;++b){
        if(b==1){ bl[b]=0; br[b]=min(N, BLOCK_SIZE); }
        else { bl[b]=(b-1)*BLOCK_SIZE+1; br[b]=min(N, b*BLOCK_SIZE); }
    }
    rebuildBlock(1);
    for(int b=2;b<=Mblocks;++b){
        // empty
        totalH[b]=0;
    }

    long long estimatedNodes = (long long)N * (Mblocks + 2) + 100;
    if(estimatedNodes > 0 && estimatedNodes < 20000000LL){
        nodePool.reserve((size_t)estimatedNodes);
    }
    int originTop = pushNode(-1, 1, 0, 0);
    vector<int> snapTop(Mblocks+1, originTop);
    snapTop[0] = -1;
    // after processing any t>=1 initially, stack has just origin fragment
    // (snapTop[t] = originTop for t>=1)
    int curGlobalTop = originTop;

    bit.assign(N+1, 0);
    diffSlope.assign(Lmax+2, 0);
    diffConst.assign(Lmax+2, 0);
    stStart.assign(N+1, -1);
    stDA.assign(N+1, 0);
    stDD.assign(N+1, 0);

    vector<int> order(N);
    iota(order.begin(), order.end(), 1);
    sort(order.begin(), order.end(), [&](int a, int b){
        if(Pval[a] != Pval[b]) return Pval[a] > Pval[b];
        return a < b;
    });

    vector<Frag> oldFrags;
    oldFrags.reserve(Mblocks+2);
    vector<Point> oldHullB;
    vector<Frag> newFrags;
    newFrags.reserve(Mblocks+2);

    for(int oi=0; oi<N; ++oi){
        int p = order[oi];
        ll curP = Pval[p];
        int b = blockOfIndex(p);

        oldFrags.clear();
        {
            int cur = curGlobalTop;
            while(cur != -1){
                oldFrags.push_back(nodePool[cur].f);
                cur = nodePool[cur].prev;
            }
            reverse(oldFrags.begin(), oldFrags.end());
        }

        bool needOldHull = false;
        for(const Frag& f : oldFrags){
            if(f.blk == b){ needOldHull = true; break; }
        }
        if(needOldHull) oldHullB = hullv[b];
        else oldHullB.clear();

        // Find spanning old edge before modifying block b
        int spanL=-1, spanR=-1, spanPos=-1;
        bool hasSpan = false;
        if(needOldHull){
            hasSpan = findSpanning(oldFrags, b, oldHullB, p, spanL, spanR, spanPos);
        } else {
            // Still could span across boundary of block b even if no fragment from block b
            // We need old hull for block b? findSpanning resolver uses oldHullB only for fragments blk==b.
            // If no fragment from b, oldHullB not used anywhere; can call with empty.
            hasSpan = findSpanning(oldFrags, b, oldHullB, p, spanL, spanR, spanPos);
        }

        // activate
        activeFlag[p] = 1;
        bitAdd(p, Hval[p]);
        rebuildBlock(b);

        // rebuild suffix from block b
        int curTop = snapTop[b-1];
        ll runningOff = 0;
        for(int t=1;t<b;++t) runningOff += totalH[t];
        for(int t=b;t<=Mblocks;++t){
            offBlk[t] = runningOff;
            if(!hullv[t].empty()){
                mergeIntoStack(t, offBlk[t], curTop, offBlk);
            }
            runningOff += totalH[t];
            snapTop[t] = curTop;
        }
        curGlobalTop = curTop;
        newFrags.clear();
        {
            int cur = curTop;
            while(cur != -1){
                newFrags.push_back(nodePool[cur].f);
                cur = nodePool[cur].prev;
            }
            reverse(newFrags.begin(), newFrags.end());
        }

        // total vertex counts
        int nO=0, nN=0;
        for(const Frag& f : oldFrags) nO += f.r - f.l + 1;
        for(const Frag& f : newFrags) nN += f.r - f.l + 1;

        // compute LCP
        int lcp=0;
        {
            int io=0, inw=0, po=0, pn=0;
            int minLen = min(nO,nN);
            while(io < (int)oldFrags.size() && inw < (int)newFrags.size() && lcp < minLen){
                Frag fo = oldFrags[io], fn = newFrags[inw];
                const vector<Point>& vo = (fo.blk==b ? oldHullB : hullv[fo.blk]);
                const vector<Point>& vn = hullv[fn.blk];
                int leno = fo.r - fo.l + 1;
                int lenn = fn.r - fn.l + 1;
                int remo = leno - po;
                int remn = lenn - pn;
                int ido = vo[fo.l+po].idx;
                int idn = vn[fn.l+pn].idx;
                if(ido != idn) break;
                int adv;
                if(fo.blk==fn.blk && fo.blk!=b){
                    adv = min(remo, remn);
                } else {
                    adv = 1;
                }
                if(lcp + adv > minLen) adv = minLen - lcp;
                lcp += adv; po += adv; pn += adv;
                if(po >= leno){ io++; po=0; }
                if(pn >= lenn){ inw++; pn=0; }
            }
        }
        // compute LCS bounded
        int lcs=0;
        {
            int io=(int)oldFrags.size()-1, inw=(int)newFrags.size()-1;
            int qo=0, qn=0;
            int maxSuf = min(nO,nN) - lcp;
            while(io>=0 && inw>=0 && lcs < maxSuf){
                Frag fo = oldFrags[io], fn = newFrags[inw];
                int leno = fo.r - fo.l + 1;
                int lenn = fn.r - fn.l + 1;
                if(qo >= leno){ io--; qo=0; continue; }
                if(qn >= lenn){ inw--; qn=0; continue; }
                const vector<Point>& vo = (fo.blk==b ? oldHullB : hullv[fo.blk]);
                const vector<Point>& vn = hullv[fn.blk];
                int ido = vo[fo.r - qo].idx;
                int idn = vn[fn.r - qn].idx;
                if(ido != idn) break;
                int adv;
                if(fo.blk==fn.blk && fo.blk!=b){
                    adv = min(leno - qo, lenn - qn);
                } else {
                    adv = 1;
                }
                if(lcs + adv > maxSuf) adv = maxSuf - lcs;
                lcs += adv; qo += adv; qn += adv;
                if(qo >= leno){ io--; qo=0; }
                if(qn >= lenn){ inw--; qn=0; }
            }
        }

        // changed old edge positions [oldStart,oldEnd)
        int oldStart = (lcp>=1 ? lcp-1 : 0);
        int oldEnd = min(nO-1, nO-lcs);
        if(oldStart<0) oldStart=0;
        if(oldEnd<oldStart) oldEnd=oldStart;
        bool spanChanged = hasSpan && spanPos>=oldStart && spanPos<oldEnd;

        // finalize changed old edges
        if(oldStart < oldEnd){
            int curPos=0;
            for(const Frag& f : oldFrags){
                int len=f.r-f.l+1;
                int fstart=curPos, fend=curPos+len;
                if(fend <= oldStart){ curPos=fend; continue; }
                if(fstart >= oldEnd) break;
                const vector<Point>& arr = (f.blk==b ? oldHullB : hullv[f.blk]);
                int from = max(oldStart,fstart) - fstart;
                int to = min(oldEnd,fend) - fstart;
                for(int offi=from; offi<to; ++offi){
                    int leftId = arr[f.l+offi].idx;
                    finalizeEdge(leftId, curP);
                }
                curPos=fend;
            }
        }

        // create new changed edges
        int newStart = (lcp>=1 ? lcp-1 : 0);
        int newEnd = min(nN-1, nN-lcs);
        if(newStart<0) newStart=0;
        if(newEnd<newStart) newEnd=newStart;
        if(newStart < newEnd){
            // iterate vertices positions [newStart, newEnd+1)
            int curPos=0;
            int prevId=-1;
            int needLo=newStart, needHi=newEnd+1;
            for(const Frag& f : newFrags){
                int len=f.r-f.l+1;
                int fstart=curPos, fend=curPos+len;
                if(fend <= needLo){ curPos=fend; continue; }
                if(fstart >= needHi) break;
                const vector<Point>& arr = hullv[f.blk];
                int from=max(needLo,fstart)-fstart;
                int to=min(needHi,fend)-fstart;
                for(int offi=from; offi<to; ++offi){
                    int id = arr[f.l+offi].idx;
                    if(prevId!=-1){
                        // edge prevId -> id; its left position is curPos? 
                        ll dA = bitSum(id) - bitSum(prevId);
                        ll dD = dval[id] - dval[prevId];
                        startEdge(prevId, curP, dA, dD);
                    }
                    prevId=id;
                }
                curPos=fend;
            }
        }

        // If old spanning edge was kept unchanged in vertex sequence, its dA changed by H_p (and maybe new active).
        if(hasSpan && !spanChanged){
            // finalize old state and reset with new dA
            ll oldSp = stStart[spanL];
            if(oldSp > curP){
                addHinge(oldSp - curP, stDA[spanL], stDD[spanL]);
            }
            ll dA = bitSum(spanR) - bitSum(spanL);
            ll dD = dval[spanR] - dval[spanL];
            startEdge(spanL, curP, dA, dD);
        }
    }

    // finalize all remaining edges at P=0 by traversing current global hull fragments
    {
        vector<Frag> finalFrags;
        int cur = curGlobalTop;
        while(cur != -1){
            finalFrags.push_back(nodePool[cur].f);
            cur = nodePool[cur].prev;
        }
        reverse(finalFrags.begin(), finalFrags.end());
        int prevId=-1;
        for(const Frag& f : finalFrags){
            const vector<Point>& arr = hullv[f.blk];
            for(int i=f.l;i<=f.r;++i){
                int id=arr[i].idx;
                if(prevId!=-1){
                    finalizeEdge(prevId, 0);
                }
                prevId=id;
            }
        }
    }

    // read Q and queries
    int Q; cin >> Q;
    vector<ll> queries(Q);
    for(int i=0;i<Q;++i) cin >> queries[i];

    // Sweep l = 1..L, answer queries (M strictly increasing)
    vector<int> ans(Q, 0);
    int curL = 0;
    ll curSlope = 0, curConst = 0;
    for(int j=0;j<Q;++j){
        ll M = queries[j];
        while(curL < Lmax){
            int nl = curL + 1;
            ll ns = curSlope + diffSlope[nl];
            ll nc = curConst + diffConst[nl];
            i128 fval = (i128)ns * nl + nc;
            if(fval <= (i128)M){
                curL = nl;
                curSlope = ns;
                curConst = nc;
            } else {
                break;
            }
        }
        ans[j] = curL;
    }

    // output
    string out;
    out.reserve((size_t)Q * 9);
    for(int i=0;i<Q;++i){
        out += to_string(ans[i]);
        out.push_back('\n');
    }
    fwrite(out.data(), 1, out.size(), stdout);
    return 0;
}

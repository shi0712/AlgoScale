#include <bits/stdc++.h>
using namespace std;

static const int MAXSTACKS = 180;

int n;
vector<int> a;          // word of ranks (0-based), length 2n
vector<int> P, Q;       // first / second occurrence positions

// ---------- fast io ----------
static inline int readInt(){
    int c = getchar_unlocked();
    while(c < '0' || c > '9'){ if(c==-1) return -1; c = getchar_unlocked(); }
    int x = 0;
    while(c >= '0' && c <= '9'){ x = x*10 + (c-'0'); c = getchar_unlocked(); }
    return x;
}
static char outbuf[1<<22];
static int outpos = 0;
static inline void writeInt(int x){
    char tmp[12]; int l=0;
    if(x==0) tmp[l++]='0';
    while(x>0){ tmp[l++] = '0' + (x%10); x/=10; }
    while(l>0) outbuf[outpos++] = tmp[--l];
    if(outpos > (1<<22)-32){ fwrite(outbuf,1,outpos,stdout); outpos=0; }
}

// scratch
vector<int> topVal, topId, valbuf;
vector<int> tailbuf;

// build the stack assignment from a v-order (ord = ranks in increasing value order)
// returns number of stacks used, fills stackId per position
int build_from_order(const vector<int>& ord, vector<int>& stackId){
    valbuf.assign(n, 0);
    for(int i=0;i<n;i++) valbuf[ord[i]] = i+1;
    topVal.clear(); topId.clear();
    stackId.assign(2*n, 0);
    for(int i=0;i<2*n;i++){
        int x = valbuf[a[i]];
        int j = (int)(upper_bound(topVal.begin(), topVal.end(), x) - topVal.begin());
        if(j == (int)topVal.size()){
            topVal.push_back(x); topId.push_back(j);
            stackId[i] = j;
        } else {
            topVal[j] = x;
            stackId[i] = topId[j];
        }
    }
    return (int)topVal.size();
}

// Adaptive block scheme.
//   blkOrder[i] = rank at block-coordinate position i (ascending)
//   idxOfRank[r] = position of r in blkOrder
//   c2rank[r]    = rank of r by secondary coordinate (0..n-1)
//   c2list[j]    = rank at secondary-coordinate position j
// Builds blocks from smallest block-coordinate upward; greedy limited by
// (width + number of previously built blocks) <= K, minimizing K.
// v-order = blocks in reverse built order, secondary coordinate descending.
vector<int> adaptive_blocks(const vector<int>& blkOrder, const vector<int>& idxOfRank,
                            const vector<int>& c2rank, const vector<int>& c2list){
    vector<int> vv(n);
    for(int i=0;i<n;i++) vv[i] = c2rank[blkOrder[i]];
    auto feasible = [&](int K, vector<int>& outBlk)->bool{
        outBlk.resize(n);
        int i = 0, bi = 0;
        while(i < n){
            int budget = K - bi;
            if(budget <= 0) return false;
            int len = 0, start = i;
            while(i < n){
                int val = -vv[i];
                int lo = 0, hi = len;
                while(lo < hi){ int mid=(lo+hi)>>1; if(tailbuf[mid] < val) lo = mid+1; else hi = mid; }
                if(lo == len){
                    if(len == budget) break;
                    tailbuf[len++] = val;
                } else tailbuf[lo] = val;
                i++;
            }
            if(i == start) return false;
            for(int j=start;j<i;j++) outBlk[j] = bi;
            bi++;
        }
        return true;
    };
    vector<int> blk;
    int K;
    {
        int est = (int)llround(2.2 * pow((double)n, 1.0/3.0)) + 4;
        if(est < 1) est = 1;
        if(est > n) est = n;
        vector<int> tmp;
        if(feasible(est, tmp)){
            int lo = 1, hi = est, bestK = est;
            while(lo <= hi){
                int mid = (lo+hi)>>1;
                if(feasible(mid, tmp)){ bestK = mid; hi = mid-1; }
                else lo = mid+1;
            }
            K = bestK;
        } else {
            int hi = est;
            while(hi < n && !feasible(hi, tmp)) hi = min(n, hi*2);
            int lo = est+1, bestK = hi;
            while(lo <= hi){
                int mid = (lo+hi)>>1;
                if(feasible(mid, tmp)){ bestK = mid; hi = mid-1; }
                else lo = mid+1;
            }
            K = bestK;
        }
        feasible(K, blk);
    }
    int t = 0;
    for(int i=0;i<n;i++) t = max(t, blk[i]+1);
    vector<vector<int>> buckets(t);
    for(int j=n-1;j>=0;j--){
        int r = c2list[j];
        buckets[blk[idxOfRank[r]]].push_back(r);
    }
    vector<int> ord; ord.reserve(n);
    for(int b=t-1;b>=0;b--)
        for(int r : buckets[b]) ord.push_back(r);
    return ord;
}

// Level based scheme (handles highly nested / grid structured inputs)
vector<int> level_scheme(const vector<int>& byP, const vector<int>& qrank){
    vector<int> bit(n+2, 0);
    vector<int> L(n, 1);
    int H = 1;
    for(int k=0;k<n;k++){
        int r = byP[k];
        int y = qrank[r];
        int best = 0;
        for(int i=y; i>0; i -= i&-i) best = max(best, bit[i]);
        L[r] = best + 1;
        if(L[r] > H) H = L[r];
        for(int i=y+1; i<=n+1; i += i&-i) bit[i] = max(bit[i], L[r]);
    }
    vector<int> cnt(H+1, 0);
    for(int r=0;r<n;r++) cnt[L[r]]++;
    vector<int> head(H+2, 0);
    for(int l=1;l<=H;l++) head[l+1] = head[l] + cnt[l];
    vector<int> posOf(head);
    vector<int> flat(n);
    for(int k=0;k<n;k++){ int r = byP[k]; int l = L[r]; flat[posOf[l]++] = r; }
    vector<int> ord; ord.reserve(n);
    for(int l=H; l>=1; l--){
        int st = head[l], en = head[l+1];
        int m = en - st;
        int s = max(1, (int)llround(sqrt((double)m)));
        for(int i=st; i<en; i += s){
            int j = min(en, i+s);
            for(int k2=j-1; k2>=i; k2--) ord.push_back(flat[k2]);
        }
    }
    return ord;
}

int main(){
    n = readInt();
    if(n <= 0) return 0;
    a.assign(2*n, 0);
    for(int i=0;i<2*n;i++){ int x = readInt(); a[i] = x-1; }
    P.assign(n, 0); Q.assign(n, 0);
    {
        vector<char> seen(n, 0);
        for(int i=0;i<2*n;i++){
            int r = a[i];
            if(!seen[r]){ seen[r]=1; P[r]=i; } else Q[r]=i;
        }
    }
    vector<int> byP; byP.reserve(n);
    vector<int> byQ; byQ.reserve(n);
    for(int i=0;i<2*n;i++){
        int r = a[i];
        if(i == P[r]) byP.push_back(r);
        else byQ.push_back(r);
    }
    vector<int> xr(n), qrank(n);
    for(int i=0;i<n;i++){ xr[byP[i]] = i; qrank[byQ[i]] = i; }
    tailbuf.assign(n+3, 0);

    vector<int> bestStack;
    int bestK = INT_MAX;
    auto consider = [&](vector<int>&& ord){
        vector<int> sid;
        int k = build_from_order(ord, sid);
        if(k < bestK){ bestK = k; bestStack.swap(sid); }
    };

    // Scheme 1: blocks by p-interval, secondary coordinate q descending
    consider(adaptive_blocks(byP, xr, qrank, byQ));

    // Scheme 2: mirror (equivalent to scheme 1 applied to the reversed word)
    {
        vector<int> byQr(byQ.rbegin(), byQ.rend());
        vector<int> byPr(byP.rbegin(), byP.rend());
        vector<int> qrm(n), xrm(n);
        // reversed instance: p' order = reversed q order, q' order = reversed p order
        for(int i=0;i<n;i++){ qrm[byQr[i]] = i; xrm[byPr[i]] = i; }
        vector<int> ord = adaptive_blocks(byQr, qrm, xrm, byPr);
        reverse(ord.begin(), ord.end());
        consider(std::move(ord));
    }

    if(bestK > MAXSTACKS){
        consider(level_scheme(byP, qrank));
    }
    if(bestK > MAXSTACKS){
        vector<int> ord(n);
        for(int i=0;i<n;i++) ord[i] = byP[n-1-i];
        consider(std::move(ord));
        for(int i=0;i<n;i++) ord[i] = byQ[n-1-i];
        consider(std::move(ord));
    }

    for(int i=0;i<2*n;i++){
        int s = bestStack[i] + 1;
        if(s > MAXSTACKS) s = MAXSTACKS;
        writeInt(s);
        outbuf[outpos++] = (i+1==2*n)? '\n' : ' ';
        if(outpos > (1<<22)-32){ fwrite(outbuf,1,outpos,stdout); outpos=0; }
    }
    fwrite(outbuf,1,outpos,stdout);
    return 0;
}

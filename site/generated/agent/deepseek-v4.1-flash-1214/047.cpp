#include <bits/stdc++.h>
using namespace std;

static int L, N, T, M, C;
static vector<int> A, B;      // a_i = x+y-L-1, b_i = x-y
static vector<int> ordA, ordB, rankA, rankB;

// patient i costs: bin0=M+a, bin1=M-a, bin2=M+b, bin3=M-b
// 2-option framework: A-option bin in {0,1}, B-option bin in {2,3}
// group g in [0,4): g=(binA==0?0:2)+(binB==2?0:1)

static vector<int> gAl[4], gBe[4];
static vector<int> dpbuf;
static vector<int> fbuf[4];

static int grpBinA(int g){ return (g<2)?0:1; }
static int grpBinB(int g){ return ((g&1)==0)?2:3; }

// exact LP dual certificate for the 2-option instance currently in gAl/gBe:
// returns true if infeasibility is proven (sound)
static bool lpCertCurrent(){
    int m = 0;
    for(int g=0;g<4;g++) m += (int)gAl[g].size();
    if(m==0) return false;
    static int cba[160000], cbb[160000];
    int idx=0;
    for(int g=0;g<4;g++){
        int ba = grpBinA(g), bb = grpBinB(g);
        for(size_t k=0;k<gAl[g].size();k++){ cba[idx]=ba; cbb[idx]=bb; idx++; }
    }
    for(int restart=0; restart<2; restart++){
        double y[4]={0.25,0.25,0.25,0.25};
        if(restart==1){ y[0]=0.1; y[1]=0.4; y[2]=0.1; y[3]=0.4; }
        double step=0.6;
        for(int it=0; it<26; it++){
            double gsur=0; double gr[4]={0,0,0,0};
            int pos=0;
            for(int g=0;g<4;g++){
                int ba=grpBinA(g), bb=grpBinB(g);
                for(size_t k=0;k<gAl[g].size();k++){
                    int al=gAl[g][k], be=gBe[g][k];
                    double va=y[ba]*al, vb=y[bb]*be;
                    if(va<=vb){ gsur+=va; gr[ba]+=al; }
                    else { gsur+=vb; gr[bb]+=be; }
                    pos++;
                }
            }
            if(gsur - C > 1e-9){
                long long Y[4];
                for(int h=0;h<4;h++){ Y[h]=(long long)llround(y[h]*1000000.0); if(Y[h]<0)Y[h]=0; }
                if(Y[0]+Y[1]+Y[2]+Y[3]>0){
                    long long lhs=0;
                    for(int g=0;g<4;g++){
                        int ba=grpBinA(g), bb=grpBinB(g);
                        for(size_t k=0;k<gAl[g].size();k++){
                            long long va=Y[ba]*gAl[g][k], vb=Y[bb]*gBe[g][k];
                            lhs += (va<vb?va:vb);
                        }
                    }
                    long long rhs=(long long)C*(Y[0]+Y[1]+Y[2]+Y[3]);
                    if(lhs > rhs) return true;
                }
            }
            for(int h=0;h<4;h++) gr[h] -= C;
            double ny[4]; double s=0;
            for(int h=0;h<4;h++){ ny[h]=y[h]+step*gr[h]/(double)(m+1); if(ny[h]<1e-5)ny[h]=1e-5; s+=ny[h]; }
            for(int h=0;h<4;h++) y[h]=ny[h]/s;
            step *= 0.86;
            if(step<1e-8) break;
        }
    }
    return false;
}

static bool checkPair(int ka, int kb){
    int fixed[4] = {0,0,0,0};
    for(int g=0;g<4;g++){ gAl[g].clear(); gBe[g].clear(); }
    long long totmin = 0;
    for(int i=0;i<N;i++){
        bool pa = rankA[i] < ka, pb = rankB[i] < kb;
        int binA = pa?0:1, binB = pb?2:3;
        int al = pa ? M+A[i] : M-A[i];
        int be = pb ? M+B[i] : M-B[i];
        if(al>C && be>C) return false;
        if(al>C){ fixed[binB]+=be; if(fixed[binB]>C) return false; totmin+=be; continue; }
        if(be>C){ fixed[binA]+=al; if(fixed[binA]>C) return false; totmin+=al; continue; }
        totmin += (al<be?al:be);
        int g = (binA==0?0:2) + (binB==2?0:1);
        gAl[g].push_back(al); gBe[g].push_back(be);
    }
    if(totmin > 4LL*C) return false;
    int cap[2] = { C-fixed[0], C-fixed[1] };
    // Hall + count necessary checks
    {
        static int tmps[160000];
        for(int mask=1; mask<16; mask++){
            int cnt = __builtin_popcount(mask);
            long long s=0; int m=0;
            for(int g=0;g<4;g++){
                int ba=grpBinA(g), bb=grpBinB(g);
                if(!((mask>>ba)&1) || !((mask>>bb)&1)) continue;
                for(size_t k=0;k<gAl[g].size();k++){
                    int al=gAl[g][k], be=gBe[g][k];
                    int mn = (al<be?al:be);
                    s += mn; tmps[m++] = mn;
                }
            }
            if(s > 1LL*cnt*C) return false;
            if(m>0){
                sort(tmps, tmps+m);
                for(int j=0;j<m;j++){
                    if(j>0 && tmps[j]==tmps[j-1]) continue;
                    int t = tmps[j];
                    if(t>0 && (m-j) > cnt*(C/t)) return false;
                }
            }
        }
    }
    // estimate DP cost; run LP certificate only if expensive
    long long est = 0;
    long long sumAlAll[4];
    for(int g=0;g<4;g++){
        long long sa=0; for(size_t k=0;k<gAl[g].size();k++) sa += gAl[g][k];
        sumAlAll[g]=sa;
        int capA = cap[g<2?0:1];
        long long lim = min<long long>(capA, sa);
        if(lim>0 && !gAl[g].empty()){
            long long s2=0; int cnt=0;
            // approximate: loop iterations = lim - al + 1 per item with al<=lim
            for(size_t k=0;k<gAl[g].size();k++){
                int al=gAl[g][k];
                if(al<=lim){ s2 += (lim - al + 1); cnt++; }
            }
            est += s2;
        }
    }
    if(est > 300000){
        if(lpCertCurrent()) return false;
    }
    long long totb[4] = {0,0,0,0};
    for(int g=0;g<4;g++){ long long s=0; for(size_t k=0;k<gBe[g].size();k++) s+=gBe[g][k]; totb[g]=s; }
    for(int g=0;g<4;g++){
        int capA = cap[g<2?0:1];
        long long sumAl = sumAlAll[g];
        int lim = (int)min<long long>(capA, sumAl);
        fbuf[g].assign(capA+1, 0);
        if(lim>0){
            dpbuf.assign(lim+1, -100000000);
            dpbuf[0]=0;
            size_t sz = gAl[g].size();
            const int* al_p = gAl[g].data();
            const int* be_p = gBe[g].data();
            int* dp = dpbuf.data();
            for(size_t k=0;k<sz;k++){
                int al=al_p[k], be=be_p[k];
                if(al>lim) continue;
                for(int w=lim; w>=al; --w){
                    int v = dp[w-al] + be;
                    if(v > dp[w]) dp[w] = v;
                }
            }
            int best = 0;
            for(int w=0; w<=lim; w++){ if(dp[w]>best) best=dp[w]; fbuf[g][w]=best; }
            for(int w=lim+1; w<=capA; w++) fbuf[g][w]=best;
        } else {
            int best=0;
            for(size_t k=0;k<gAl[g].size();k++) if(gAl[g][k]==0) best += gBe[g][k];
            for(int w=0; w<=capA; w++) fbuf[g][w]=best;
        }
    }
    int cap1 = cap[0], cap2 = cap[1];
    int hi = cap2;
    for(int w1=0; w1<=cap1; w1++){
        long long P3 = totb[0] - fbuf[0][w1];
        long long P4 = totb[1] - fbuf[1][cap1-w1];
        long long lim4 = (long long)C - fixed[3] - P4;
        while(hi>=0 && (totb[3]-fbuf[3][cap2-hi]) > lim4) hi--;
        if(hi<0) break;
        long long lim3 = (long long)C - fixed[2] - P3;
        long long need = totb[2] - lim3;
        int lo3;
        if(totb[2] <= lim3) lo3 = 0;
        else {
            lo3 = (int)(lower_bound(fbuf[2].begin(), fbuf[2].end(), (int)need) - fbuf[2].begin());
            if(lo3>cap2) continue;
        }
        if(lo3 <= hi) return true;
    }
    return false;
}

// global LP dual certificate (sound filter on the 4-option problem)
static bool lpCertGlobal(){
    static int c0[160000],c1[160000],c2[160000],c3[160000];
    for(int i=0;i<N;i++){ c0[i]=M+A[i]; c1[i]=M-A[i]; c2[i]=M+B[i]; c3[i]=M-B[i]; }
    for(int restart=0; restart<3; restart++){
        double y[4]={0.25,0.25,0.25,0.25};
        if(restart==1){ y[0]=y[1]=0.05; y[2]=y[3]=0.45; }
        if(restart==2){ y[0]=y[1]=0.45; y[2]=y[3]=0.05; }
        double step=0.6;
        for(int it=0; it<60; it++){
            double g=0; double gr[4]={0,0,0,0};
            for(int i=0;i<N;i++){
                double cc0=c0[i],cc1=c1[i],cc2=c2[i],cc3=c3[i];
                double best=y[0]*cc0; int bh=0; double bc=cc0;
                double v;
                v=y[1]*cc1; if(v<best){best=v;bh=1;bc=cc1;}
                v=y[2]*cc2; if(v<best){best=v;bh=2;bc=cc2;}
                v=y[3]*cc3; if(v<best){best=v;bh=3;bc=cc3;}
                g += best; gr[bh] += bc;
            }
            if(g - C > 1e-9){
                long long Y[4];
                for(int h=0;h<4;h++){ Y[h]=(long long)llround(y[h]*1000000.0); if(Y[h]<0)Y[h]=0; }
                if(Y[0]+Y[1]+Y[2]+Y[3]>0){
                    long long lhs=0;
                    for(int i=0;i<N;i++){
                        long long m0 = Y[0]*c0[i], v;
                        v=Y[1]*c1[i]; if(v<m0)m0=v;
                        v=Y[2]*c2[i]; if(v<m0)m0=v;
                        v=Y[3]*c3[i]; if(v<m0)m0=v;
                        lhs += m0;
                    }
                    long long rhs=(long long)C*(Y[0]+Y[1]+Y[2]+Y[3]);
                    if(lhs > rhs) return true;
                }
            }
            for(int h=0;h<4;h++) gr[h] -= C;
            double ny[4]; double s=0;
            for(int h=0;h<4;h++){ ny[h] = y[h] + step*gr[h]/(double)N; if(ny[h]<1e-5) ny[h]=1e-5; s+=ny[h]; }
            for(int h=0;h<4;h++) y[h]=ny[h]/s;
            step *= 0.88;
            if(step < 1e-8) break;
        }
    }
    return false;
}

int main(){
    if(scanf("%d %d %d",&L,&N,&T)!=3) return 0;
    M = L-1;
    C = T/2;
    A.resize(N); B.resize(N);
    for(int i=0;i<N;i++){
        int x,y; if(scanf("%d %d",&x,&y)!=2) return 0;
        A[i] = x+y-L-1;
        B[i] = x-y;
    }
    for(int i=0;i<N;i++){
        int c[4] = { M+A[i], M-A[i], M+B[i], M-B[i] };
        int mn = min(min(c[0],c[1]),min(c[2],c[3]));
        if(mn>C){ printf("No\n"); return 0; }
    }
    ordA.resize(N); ordB.resize(N); rankA.resize(N); rankB.resize(N);
    iota(ordA.begin(),ordA.end(),0); iota(ordB.begin(),ordB.end(),0);
    sort(ordA.begin(),ordA.end(),[&](int i,int j){ return A[i]!=A[j] ? A[i]<A[j] : i<j; });
    sort(ordB.begin(),ordB.end(),[&](int i,int j){ return B[i]!=B[j] ? B[i]<B[j] : i<j; });
    for(int i=0;i<N;i++){ rankA[ordA[i]]=i; rankB[ordB[i]]=i; }

    if(C < M){
        int cntA=0; for(int i=0;i<N;i++) if(A[i]<=C-M) cntA++;
        int cntB=0; for(int i=0;i<N;i++) if(B[i]<=C-M) cntB++;
        printf("%s\n", checkPair(cntA,cntB)?"Yes":"No");
        return 0;
    }

    {
        static int vmask[160000], vmin_[160000];
        long long totmin=0;
        for(int i=0;i<N;i++){
            int c[4] = { M+A[i], M-A[i], M+B[i], M-B[i] };
            int mask=0, mn=INT_MAX;
            for(int h=0;h<4;h++) if(c[h]<=C){ mask|=1<<h; mn=min(mn,c[h]); }
            if(mask==0){ printf("No\n"); return 0; }
            vmask[i]=mask; vmin_[i]=mn; totmin += mn;
        }
        if(totmin > 4LL*C){ printf("No\n"); return 0; }
        static int tmp[160000];
        for(int mask=1; mask<16; mask++){
            int cnt = __builtin_popcount(mask);
            long long s=0; int m=0;
            for(int i=0;i<N;i++) if((vmask[i] & ~mask)==0){ s += vmin_[i]; tmp[m++]=vmin_[i]; }
            if(s > 1LL*cnt*C){ printf("No\n"); return 0; }
            sort(tmp, tmp+m);
            for(int j=0;j<m;j++){
                if(j>0 && tmp[j]==tmp[j-1]) continue;
                int t=tmp[j];
                if(m-j > cnt*(C/t)){ printf("No\n"); return 0; }
            }
        }
        if(lpCertGlobal()){ printf("No\n"); return 0; }
    }

    vector<pair<int,int>> cand;
    cand.reserve(4*N+32);
    for(int i=0;i<N;i++){
        for(int da=0;da<=1;da++)for(int db=0;db<=1;db++){
            int ka = rankA[i]+da, kb = rankB[i]+db;
            if(ka>N||kb>N) continue;
            cand.push_back({ka,kb});
        }
    }
    {
        long long s=0; int ka=0; while(ka<N && s + (M+A[ordA[ka]]) <= C){ s+=M+A[ordA[ka]]; ka++; }
        long long t=0; int kb=0; while(kb<N && t + (M+B[ordB[kb]]) <= C){ t+=M+B[ordB[kb]]; kb++; }
        for(int da=-2;da<=2;da++)for(int db=-2;db<=2;db++){
            int a2=ka+da,b2=kb+db;
            if(a2>=0&&a2<=N&&b2>=0&&b2<=N) cand.push_back({a2,b2});
        }
    }
    sort(cand.begin(),cand.end());
    cand.erase(unique(cand.begin(),cand.end()),cand.end());

    // greedy pass (a success is a valid assignment)
    for(size_t ci=0; ci<cand.size(); ci++){
        int ka=cand[ci].first, kb=cand[ci].second;
        int load[4]={0,0,0,0};
        bool ok=true;
        for(int i=0;i<N && ok;i++){
            bool pa = rankA[i]<ka, pb = rankB[i]<kb;
            int binA = pa?0:1, binB = pb?2:3;
            int al = pa? M+A[i] : M-A[i];
            int be = pb? M+B[i] : M-B[i];
            if(al<=C && be<=C){
                if(al<be){ if(load[binA]+al<=C) load[binA]+=al; else if(load[binB]+be<=C) load[binB]+=be; else ok=false; }
                else { if(load[binB]+be<=C) load[binB]+=be; else if(load[binA]+al<=C) load[binA]+=al; else ok=false; }
            } else if(al<=C){ if(load[binA]+al<=C) load[binA]+=al; else ok=false; }
            else if(be<=C){ if(load[binB]+be<=C) load[binB]+=be; else ok=false; }
            else ok=false;
        }
        if(ok){ printf("Yes\n"); return 0; }
    }
    {
        vector<pair<long long,int>> scored(cand.size());
        for(size_t ci=0; ci<cand.size(); ci++){
            int ka=cand[ci].first, kb=cand[ci].second;
            int load[4]={0,0,0,0};
            int fails=0;
            for(int i=0;i<N;i++){
                bool pa = rankA[i]<ka, pb = rankB[i]<kb;
                int binA = pa?0:1, binB = pb?2:3;
                int al = pa? M+A[i] : M-A[i];
                int be = pb? M+B[i] : M-B[i];
                if(al<=C && be<=C){
                    if(al<be){ if(load[binA]+al<=C) load[binA]+=al; else if(load[binB]+be<=C) load[binB]+=be; else fails++; }
                    else { if(load[binB]+be<=C) load[binB]+=be; else if(load[binA]+al<=C) load[binA]+=al; else fails++; }
                } else if(al<=C){ if(load[binA]+al<=C) load[binA]+=al; else fails++; }
                else if(be<=C){ if(load[binB]+be<=C) load[binB]+=be; else fails++; }
                else fails++;
            }
            int mx = max(max(load[0],load[1]),max(load[2],load[3]));
            scored[ci] = { (long long)fails*1000000 + mx, (int)ci };
        }
        sort(scored.begin(), scored.end());
        vector<pair<int,int>> ordered(cand.size());
        for(size_t i=0;i<cand.size();i++) ordered[i] = cand[scored[i].second];
        cand.swap(ordered);
    }
    for(auto &pr : cand){
        if(checkPair(pr.first, pr.second)){ printf("Yes\n"); return 0; }
    }
    printf("No\n");
    return 0;
}

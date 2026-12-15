#include <bits/stdc++.h>
using namespace std;

int main(){
    int T;
    if(!(cin>>T)) return 0;
    while(T--){
        int n;
        int mBound;
        cin>>n>>mBound;
        vector<int> par(n, -1);
        // build CSR children
        vector<int> cnt(n,0);
        for(int i=1;i<n;i++){
            int p; cin>>p; --p;
            par[i]=p;
            cnt[p]++;
        }
        vector<int> start(n+1,0);
        for(int i=0;i<n;i++) start[i+1]=start[i]+cnt[i];
        vector<int> cur=start;
        vector<int> childList(max(0,n-1));
        for(int i=1;i<n;i++){
            int p=par[i];
            childList[cur[p]++]=i;
        }
        // all arrays 0-index; parent index < child index
        vector<int> depth(n,0);
        int maxDepth=0;
        for(int i=1;i<n;i++){
            depth[i]=depth[par[i]]+1;
            if(depth[i]>maxDepth) maxDepth=depth[i];
        }
        vector<int> sz(n,1), H(n,0), hc(n,-1);
        vector<long long> c0(n,0);
        for(int v=n-1; v>=0; --v){
            int bestH=-1;
            long long bestc=0;
            int sv=1;
            for(int e=start[v]; e<start[v+1]; ++e){
                int c=childList[e];
                sv += sz[c];
                if(H[c] > bestH){ bestH=H[c]; hc[v]=c; }
                long long val=(long long)sz[c] + c0[c];
                if(val>bestc) bestc=val;
            }
            sz[v]=sv;
            H[v]= (bestH>=0 ? bestH+1 : 0);
            c0[v]=bestc; // leaf -> 0
        }
        // static chain buffers for c arrays and E arrays
        vector<int> ptrC(n,-1), ptrE(n,-1);
        int poolCSize=0, poolESize=0;
        for(int v=0; v<n; ++v){
            if(v==0 || hc[par[v]]!=v){
                int Hh=H[v];
                int baseC=poolCSize;
                int baseE=poolESize;
                poolCSize += Hh; // nonleaf nodes on chain
                poolESize += max(0, Hh-1);
                int u=v;
                while(u!=-1){
                    if(H[u]>=1){
                        ptrC[u]=baseC + (Hh - H[u]);
                        ptrE[u]=baseE + (Hh - H[u]);
                    }
                    u=hc[u];
                }
            }
        }
        vector<long long> poolC(poolCSize, 0), poolE(poolESize, 0);
        vector<long long> offE(n, 0), Gprev(n, 0), Gcur(n, 0);
        int startM = maxDepth + 1;
        // G_v(startM) closed form since startM >= H_v for all
        for(int v=0; v<n; ++v){
            Gprev[v] = (long long)sz[v]*startM + c0[v];
        }
        auto queryAc = [&](int c, int M)->long long{
            // returns E_c[M-1] (slack M-1) = D_c(M? p=1?) excess at slack M-1
            if(H[c] > M){
                return poolE[ptrE[c] + (M-1)] + offE[c];
            } else {
                if(H[c] >= 1){
                    int len = min(M, H[c]);
                    if(M-1 < len) return poolC[ptrC[c] + (M-1)];
                }
                return 0LL;
            }
        };
        for(int M=maxDepth; M>=1; --M){
            for(int v=n-1; v>=0; --v){
                bool active = (H[v] > M);
                if(active){
                    long long B=0;
                    long long maxdiff = LLONG_MIN/4;
                    for(int e=start[v]; e<start[v+1]; ++e){
                        int c=childList[e];
                        long long Ac=queryAc(c,M);
                        B += Ac;
                        long long Fc = (long long)sz[c]*M + Ac;
                        long long diff = Gprev[c] - Fc;
                        if(diff>maxdiff) maxdiff=diff;
                    }
                    long long e0 = B + maxdiff;
                    int h=hc[v];
                    // h must exist since H[v]>M>=1 => H[v]>=2
                    if(H[h] > M){
                        // active heavy child
                        long long Ah = queryAc(h,M);
                        long long offv = offE[h] + B - Ah;
                        offE[v] = offv;
                        int pv=ptrE[v];
                        int kmaxBase = M-2;
                        for(int e=start[v]; e<start[v+1]; ++e){
                            int c=childList[e];
                            if(c==h) continue;
                            long long Ac=queryAc(c,M);
                            if(H[c] > M){
                                int pc=ptrE[c];
                                long long offc=offE[c];
                                int kmax=kmaxBase;
                                for(int k=0;k<=kmax;k++){
                                    long long targetActual = B + (poolE[pc+k] + offc) - Ac;
                                    long long targetRaw = targetActual - offv;
                                    int idx=pv+k+1;
                                    if(targetRaw > poolE[idx]) poolE[idx]=targetRaw;
                                }
                            } else {
                                int len_c = min(M, H[c]);
                                int kmax = min(len_c-1, kmaxBase);
                                if(kmax>=0){
                                    int pc=ptrC[c];
                                    for(int k=0;k<=kmax;k++){
                                        long long val=poolC[pc+k];
                                        long long targetRaw = B + val - Ac - offv;
                                        int idx=pv+k+1;
                                        if(targetRaw > poolE[idx]) poolE[idx]=targetRaw;
                                    }
                                }
                            }
                        }
                        poolE[pv] = e0 - offv;
                    } else {
                        // no active child; H[v]==M+1
                        offE[v]=0;
                        int pv=ptrE[v];
                        for(int d=1; d<M; ++d) poolE[pv+d] = B;
                        int kmaxBase = M-2;
                        for(int e=start[v]; e<start[v+1]; ++e){
                            int c=childList[e];
                            long long Ac=queryAc(c,M);
                            int len_c = min(M, H[c]);
                            int kmax = min(len_c-1, kmaxBase);
                            if(kmax>=0){
                                int pc=ptrC[c];
                                for(int k=0;k<=kmax;k++){
                                    long long val=poolC[pc+k];
                                    long long targetRaw = B + val - Ac;
                                    int idx=pv+k+1;
                                    if(targetRaw > poolE[idx]) poolE[idx]=targetRaw;
                                }
                            }
                        }
                        poolE[pv] = e0;
                    }
                    Gcur[v] = (long long)sz[v]*M + e0;
                    // emit c_v array (len = M since H[v]>M)
                    {
                        int len_v = M;
                        int pvC=ptrC[v];
                        poolC[pvC]=c0[v];
                        if(len_v>1){
                            int hc2=hc[v];
                            for(int e=start[v]; e<start[v+1]; ++e){
                                int c=childList[e];
                                if(c==hc2) continue;
                                int len_c=min(M,H[c]);
                                int xmax=min(len_c-1, len_v-2);
                                if(xmax>=0){
                                    int pc=ptrC[c];
                                    for(int x=0;x<=xmax;x++){
                                        long long val=poolC[pc+x];
                                        int idx=pvC+x+1;
                                        if(val>poolC[idx]) poolC[idx]=val;
                                    }
                                }
                            }
                        }
                    }
                } else {
                    // inactive: compute c_v first
                    int len_v = min(M, H[v]);
                    if(len_v>=1){
                        int pvC=ptrC[v];
                        poolC[pvC]=c0[v];
                        if(len_v>1){
                            int hc2=hc[v];
                            for(int e=start[v]; e<start[v+1]; ++e){
                                int c=childList[e];
                                if(c==hc2) continue;
                                int len_c=min(M,H[c]);
                                int xmax=min(len_c-1, len_v-2);
                                if(xmax>=0){
                                    int pc=ptrC[c];
                                    for(int x=0;x<=xmax;x++){
                                        long long val=poolC[pc+x];
                                        int idx=pvC+x+1;
                                        if(val>poolC[idx]) poolC[idx]=val;
                                    }
                                }
                            }
                        }
                    }
                    Gcur[v] = (long long)sz[v]*M + c0[v];
                }
            }
            Gprev.swap(Gcur);
        }
        cout << Gprev[0] << '\n';
    }
    return 0;
}

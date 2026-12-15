#include <bits/stdc++.h>
using namespace std;
static const int MOD = 1000000007;

int main(){
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int T;
    if(!(cin>>T)) return 0;
    struct Query{int A,B,C;};
    vector<Query> qs(T);
    int maxN=0;
    for(int i=0;i<T;i++){
        cin>>qs[i].A>>qs[i].B>>qs[i].C;
        maxN=max({maxN,qs[i].A,qs[i].B,qs[i].C});
    }
    // global sieve up to maxN
    vector<int> spf(maxN+1);
    for(int i=0;i<=maxN;i++) spf[i]=i;
    if(maxN>=1) spf[1]=1;
    for(int i=2;1LL*i*i<=maxN;i++) if(spf[i]==i) for(long long j=1LL*i*i;j<=maxN;j+=i) if(spf[j]==j) spf[j]=i;
    vector<int> mu(maxN+1,0), rad(maxN+1,1);
    vector<int> primes;
    // compute mu, rad via spf
    mu[1]=1; rad[1]=1;
    for(int n=2;n<=maxN;n++){
        int p=spf[n]; int m=n/p;
        if(m%p==0){ mu[n]=0; rad[n]=rad[m]; }
        else { mu[n]=-mu[m]; rad[n]=rad[m]*p; }
    }
    // divisor counts d and D
    vector<int> dv(maxN+1,0);
    for(int i=1;i<=maxN;i++) for(int j=i;j<=maxN;j+=i) dv[j]++;
    vector<int> D(maxN+1,0);
    long long acc=0;
    for(int i=1;i<=maxN;i++){ acc+=dv[i]; D[i]=(int)acc; }
    // prefix of mu mod
    vector<int> prefMu(maxN+1,0);
    for(int i=1;i<=maxN;i++){
        int v=prefMu[i-1]+mu[i];
        if(v<0) v+=MOD; else if(v>=MOD) v-=MOD;
        prefMu[i]=v;
    }
    // squarefree list up to maxN for building v lists? We'll just loop v from 1..Vrad using mu[v]!=0 and gcd check? Better use list.
    vector<int> sqfreeList;
    sqfreeList.reserve(maxN);
    for(int v=1;v<=maxN;v++) if(mu[v]!=0) sqfreeList.push_back(v);

    for(auto &qq:qs){
        int A=qq.A,B=qq.B,C=qq.C;
        // permute so C is minimum (eliminated variable), A,B the other two
        int arr[3]={A,B,C};
        sort(arr,arr+3);
        C=arr[0]; A=arr[2]; B=arr[1]; // A>=B>=C
        int M=max(A,B);
        // quotient structures for A and B
        vector<int> valsA, qidA(A+1);
        {
            int l=1, idx=0;
            while(l<=A){
                int val=A/l;
                int r=A/val;
                valsA.push_back(val);
                for(int d=l;d<=r;d++) qidA[d]=idx;
                idx++; l=r+1;
            }
        }
        vector<int> valsB, qidB(B+1);
        {
            int l=1, idx=0;
            while(l<=B){
                int val=B/l;
                int r=B/val;
                valsB.push_back(val);
                for(int d=l;d<=r;d++) qidB[d]=idx;
                idx++; l=r+1;
            }
        }
        int nA=valsA.size(), nB=valsB.size();
        // grid
        vector<long long> grid((long long)nA*nB, 0);
        // group d1 in [1..A] by radical, only radicals <=C
        vector<int> head(C+1, -1), nxt(A+1, -1);
        for(int d1=1;d1<=A;d1++){
            int r=rad[d1];
            if(r<=C){ nxt[d1]=head[r]; head[r]=d1; }
        }
        // process radicals
        vector<int> vlist;
        vector<int> coefv;
        for(int r=1;r<=C;r++){
            if(head[r]==-1) continue;
            int Vrad=C/r;
            vlist.clear(); coefv.clear();
            // iterate squarefree list up to Vrad with gcd(v,r)==1
            for(int v: sqfreeList){
                if(v>Vrad) break;
                if(std::gcd(v,r)!=1) continue;
                vlist.push_back(v);
                coefv.push_back(mu[v] * D[C/(r*v)]);
            }
            // prime factors of r
            int tmp=r; vector<int> rp;
            while(tmp>1){ int p=spf[tmp]; rp.push_back(p); tmp/=p; }
            int k=rp.size();
            // for each d1 with this radical
            for(int d1=head[r]; d1!=-1; d1=nxt[d1]){
                int qx=qidA[d1];
                // factor d1 exponents
                int exps[10]; int prs[10];
                int tt=d1; int cnt=0;
                for(int p: rp){
                    prs[cnt]=p; int e=0; while(tt%p==0){tt/=p;e++;} exps[cnt]=e; cnt++;
                }
                // iterate all base choices with recursive lambda or iterative arrays
                // use small arrays
                static vector<pair<int,long long>> bases, nbases;
                bases.clear(); bases.push_back({1,1});
                for(int i=0;i<cnt;i++){
                    int p=prs[i], a=exps[i];
                    long long p_a=1; for(int j=0;j<a;j++) p_a*=p; // p^a
                    long long p_am1=p_a/p; // p^(a-1)
                    long long p_ap1=p_a*p; // p^(a+1)
                    nbases.clear();
                    for(auto &pr: bases){
                        long long d0=pr.first, w=pr.second;
                        // b=a
                        long long nd=d0*p_a; if(nd<=B) nbases.push_back({(int)nd, w*2});
                        // b=a-1
                        nd=d0*p_am1; if(nd<=B) nbases.push_back({(int)nd, -w});
                        // b=a+1
                        nd=d0*p_ap1; if(nd<=B) nbases.push_back({(int)nd, -w});
                    }
                    bases.swap(nbases);
                }
                // now for each base iterate vlist
                int vsz=vlist.size();
                for(auto &pr: bases){
                    int d20=pr.first; long long w=pr.second;
                    int Vmax=min(B/d20, Vrad);
                    for(int i=0;i<vsz;i++){
                        int v=vlist[i];
                        if(v>Vmax) break;
                        int d2=d20*v;
                        long long add=w*(long long)coefv[i];
                        grid[(long long)qx*nB + qidB[d2]] += add;
                    }
                }
            }
        }

        // S2 small tables threshold Tth
        int Tth = min(3000, max(A,B));
        // table1: X from 1..min(Tth,A) with Y in valsB
        // We need D and factors of X.
        int TA=min(Tth,A), TB=min(Tth,B);
        vector<int> table1((long long)(TA+1)*nB, 0);
        vector<int> table2((long long)(TB+1)*nA, 0);
        // helper to build table for small coordinate bound and other vals
        auto buildTable = [&](int tmax, const vector<int>& otherVals, int nOther, vector<int>& table){
            vector<long long> gv(nOther);
            vector<int> rowPrev(nOther,0);
            // for each X compute divisors/coeffs
            vector<pair<int,int>> divs;
            for(int X=1; X<=tmax; X++){
                // factor X
                divs.clear(); divs.push_back({1,1});
                int tt=X;
                while(tt>1){
                    int p=spf[tt]; int a=0; while(tt%p==0){tt/=p;a++;}
                    int sz=divs.size();
                    // for each existing divisor, add p factor option
                    vector<pair<int,int>> nd; nd.reserve(sz*2);
                    for(auto &pr: divs){
                        int d=pr.first, c=pr.second;
                        // not include p: coeff *(a+1)
                        nd.push_back({d, c*(a+1)});
                        // include p: coeff *(-a)
                        nd.push_back({d*p, c*(-a)});
                    }
                    divs.swap(nd);
                }
                fill(gv.begin(), gv.end(), 0);
                for(auto &pr: divs){
                    int d=pr.first, c=pr.second;
                    if(c==0) continue;
                    for(int idx=0; idx<nOther; idx++){
                        int Y=otherVals[idx];
                        gv[idx] += (long long)c * D[Y/d];
                    }
                }
                int *row = &table[(long long)X*nOther];
                int *prev = &table[(long long)(X-1)*nOther];
                for(int idx=0; idx<nOther; idx++){
                    long long val = prev[idx] + gv[idx];
                    val %= MOD; if(val<0) val+=MOD;
                    row[idx]=(int)val;
                }
            }
        };
        buildTable(TA, valsB, nB, table1);
        buildTable(TB, valsA, nA, table2);

        auto S2Large = [&](int X, int Y)->int{
            long long res=0;
            int lim=min(X,Y);
            int l=1;
            while(l<=lim){
                int qx=X/l, qy=Y/l;
                int r1=X/qx, r2=Y/qy;
                int rr=min(lim, min(r1,r2));
                int sm = prefMu[rr] - prefMu[l-1];
                if(sm<0) sm+=MOD;
                res += (long long)sm * D[qx] % MOD * D[qy] % MOD;
                if(res>= (long long)MOD*MOD) res%=MOD;
                l=rr+1;
            }
            return (int)(res%MOD);
        };

        long long ans=0;
        for(int qx=0; qx<nA; qx++){
            long long base=(long long)qx*nB;
            int X=valsA[qx];
            for(int qy=0; qy<nB; qy++){
                long long w=grid[base+qy];
                if(w==0) continue;
                int Y=valsB[qy];
                int s2;
                if(X<=TA) s2=table1[(long long)X*nB+qy];
                else if(Y<=TB) s2=table2[(long long)Y*nA+qx];
                else s2=S2Large(X,Y);
                long long wm=w%MOD; if(wm<0) wm+=MOD;
                ans = (ans + wm*s2)%MOD;
            }
        }
        cout<<ans%MOD<<"\n";
    }
    return 0;
}

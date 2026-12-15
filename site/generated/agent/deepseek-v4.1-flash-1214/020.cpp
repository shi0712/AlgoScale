#include <bits/stdc++.h>
using namespace std;
static const int MOD=1000000007;
static const int MAXN=1010;
static const int DIRECT_THRESHOLD=300;

int addm(int a,int b){int s=a+b;if(s>=MOD)s-=MOD;return s;}
int subm(int a,int b){int s=a-b;if(s<0)s+=MOD;return s;}
long long modpow(long long a,long long e){long long r=1;while(e){if(e&1)r=r*a%MOD;a=a*a%MOD;e>>=1;}return r;}

int comb[MAXN][MAXN];
int fact[MAXN], invfact[MAXN];

vector<int> polyNaive(const vector<int>&a,const vector<int>&b){
    if(a.empty()||b.empty()) return {};
    vector<int> c(a.size()+b.size()-1,0);
    for(size_t i=0;i<a.size();++i){
        int ai=a[i]; if(!ai) continue;
        for(size_t j=0;j<b.size();++j){
            c[i+j]=(c[i+j]+(long long)ai*b[j])%MOD;
        }
    }
    return c;
}
void addto(vector<int>&a,const vector<int>&b,int off){
    if(b.empty()) return;
    if(a.size()<b.size()+off) a.resize(b.size()+off,0);
    for(size_t i=0;i<b.size();++i){int v=a[i+off]+b[i];if(v>=MOD)v-=MOD;a[i+off]=v;}
}
void subfrom(vector<int>&a,const vector<int>&b,int off){
    if(b.empty()) return;
    if(a.size()<b.size()+off) a.resize(b.size()+off,0);
    for(size_t i=0;i<b.size();++i){int v=a[i+off]-b[i];if(v<0)v+=MOD;a[i+off]=v;}
}
vector<int> polyMul(const vector<int>&a,const vector<int>&b){
    int n=a.size(),m=b.size();
    if(n==0||m==0) return {};
    if(min(n,m)<=32) return polyNaive(a,b);
    int k=max(n,m)/2;
    vector<int> a0(a.begin(),a.begin()+min(n,k));
    vector<int> a1; if(n>k) a1.assign(a.begin()+k,a.end());
    vector<int> b0(b.begin(),b.begin()+min(m,k));
    vector<int> b1; if(m>k) b1.assign(b.begin()+k,b.end());
    vector<int> z0=polyMul(a0,b0);
    vector<int> z2=polyMul(a1,b1);
    int la=max(a0.size(),a1.size()), lb=max(b0.size(),b1.size());
    vector<int> a01(la,0),b01(lb,0);
    for(size_t i=0;i<a0.size();++i) a01[i]=a0[i];
    for(size_t i=0;i<a1.size();++i) a01[i]=addm(a01[i],a1[i]);
    for(size_t i=0;i<b0.size();++i) b01[i]=b0[i];
    for(size_t i=0;i<b1.size();++i) b01[i]=addm(b01[i],b1[i]);
    vector<int> z1=polyMul(a01,b01);
    subfrom(z1,z0,0); subfrom(z1,z2,0);
    vector<int> ans(n+m-1,0);
    addto(ans,z0,0); addto(ans,z1,k); addto(ans,z2,2*k);
    return ans;
}
vector<int> polyAdd(const vector<int>&a,const vector<int>&b){
    vector<int> r(max(a.size(),b.size()),0);
    for(size_t i=0;i<a.size();++i) r[i]=a[i];
    for(size_t i=0;i<b.size();++i) r[i]=addm(r[i],b[i]);
    return r;
}
struct NodePoly{vector<int> W,G,D;int weight;};
NodePoly combineNP(const NodePoly&a,const NodePoly&b){
    NodePoly r; r.weight=a.weight+b.weight;
    r.W=polyMul(a.W,b.W);
    if(!a.G.empty()) r.G=polyAdd(r.G,polyMul(a.G,b.W));
    if(!b.G.empty()) r.G=polyAdd(r.G,polyMul(a.W,b.G));
    if(!a.D.empty()) r.D=polyAdd(r.D,polyMul(a.D,b.W));
    if(!b.D.empty()) r.D=polyAdd(r.D,polyMul(a.W,b.D));
    return r;
}
NodePoly buildProd(vector<NodePoly>&leaves,int l,int r,const vector<int>&pref){
    if(l==r) return leaves[l];
    int total=pref[r]-pref[l];
    int target=pref[l]+total/2;
    int mid=int(upper_bound(pref.begin()+l+1,pref.begin()+r+1,target)-pref.begin())-1;
    if(mid<l)mid=l; if(mid>=r)mid=r-1;
    NodePoly a=buildProd(leaves,l,mid,pref);
    NodePoly b=buildProd(leaves,mid+1,r,pref);
    return combineNP(a,b);
}
// interpolate values at x0, x0+1, ..., x0+K -> monomial coeff
vector<int> interpolateConsecutive(const vector<int>&vals,int x0){
    int K=(int)vals.size()-1;
    vector<int> cur=vals, a(K+1);
    for(int k=0;k<=K;k++){
        a[k]=cur[0];
        for(int i=0;i<K-k;i++) cur[i]=subm(cur[i+1],cur[i]);
    }
    vector<int> basis(1,1), res(K+1,0);
    for(int k=0;k<=K;k++){
        if(a[k]){
            for(size_t i=0;i<basis.size();i++){
                res[i]=(res[i]+(long long)a[k]*basis[i])%MOD;
            }
        }
        if(k==K) break;
        vector<int> nb(basis.size()+1,0);
        int c0=(x0+k)%MOD;
        for(size_t i=0;i<basis.size();i++){
            nb[i+1]=addm(nb[i+1],basis[i]);
            nb[i]=subm(nb[i],(long long)c0*basis[i]%MOD);
        }
        int invk=(long long)invfact[k+1]*fact[k]%MOD; // 1/(k+1)
        for(int &v:nb) v=(long long)v*invk%MOD;
        basis.swap(nb);
    }
    return res;
}
// build W_r(x;y) for r=0..maxR
void buildWTables(int maxR,int y,vector<vector<int>>& Wtab){
    Wtab.assign(maxR+1,{});
    Wtab[0]={1};
    if(maxR>=1){
        Wtab[1]={1,y};
        for(int r=2;r<=maxR;r++){
            int c1=(1-2LL*y*(r-1))%MOD; if(c1<0)c1+=MOD;
            int c2=(long long)y*(r-1)%MOD*((2-y*1LL*(r-2))%MOD+MOD)%MOD;
            int c3=(long long)y*y%MOD*(r-1LL)%MOD*(r-2LL)%MOD;
            vector<int> poly(r+1,0);
            const auto &P1=Wtab[r-1];
            for(int b=0;b<(int)P1.size();b++){
                poly[b]=(poly[b]+(long long)c1*P1[b])%MOD;
                poly[b+1]=(poly[b+1]+(long long)y*P1[b])%MOD;
            }
            const auto &P2=Wtab[r-2];
            for(int b=0;b<(int)P2.size();b++){
                poly[b]=(poly[b]+(long long)c2*P2[b])%MOD;
            }
            if(r>=3){
                const auto &P3=Wtab[r-3];
                for(int b=0;b<(int)P3.size();b++){
                    poly[b]=(poly[b]+(long long)c3*P3[b])%MOD;
                }
            }
            for(int &v:poly) if(v<0)v+=MOD;
            Wtab[r]=move(poly);
        }
    }
}
// compute g_b(y) coefficients for child size s: gmat[b*(s+1)+n]
void computeGMat(const vector<int>& Ac,int s,vector<int>& gmat){
    int width=s+1;
    int maxb=s-2;
    gmat.assign((maxb+1)*width,0);
    vector<int> B(s+1,0);
    for(int t=2;t<=s;t++) B[t]=(long long)Ac[t]*fact[s-t]%MOD;
    vector<int> prevH(maxb+1,0), curH(maxb+1,0);
    for(int n=0;n<=s;n++){
        fill(curH.begin(),curH.end(),0);
        curH[0]=B[n];
        int lim=min(n,maxb);
        for(int b=1;b<=lim;b++){
            curH[b]=subm(prevH[b-1],prevH[b]);
        }
        for(int b=0;b<=lim;b++){
            if(curH[b]){
                gmat[b*width+n]=(long long)curH[b]*invfact[b]%MOD*invfact[s-n]%MOD;
            }
        }
        prevH.swap(curH);
    }
}
// product over capacities list: returns p[B][m] polynomial in y (degree<=sum)
vector<vector<int>> bivariateProduct(const vector<int>& caps,int sumM){
    int maxCap=0; for(int r:caps) maxCap=max(maxCap,r);
    vector<vector<int>> valsY(sumM+1, vector<int>(sumM+1,0));
    vector<vector<int>> Wtab;
    for(int y=0;y<=sumM;y++){
        buildWTables(maxCap,y,Wtab);
        vector<int> prod(1,1);
        for(int r:caps){
            prod=polyMul(prod,Wtab[r]);
        }
        prod.resize(sumM+1,0);
        for(int B=0;B<=sumM;B++) valsY[B][y]=prod[B];
    }
    vector<vector<int>> p(sumM+1, vector<int>(sumM+1,0));
    for(int B=0;B<=sumM;B++){
        vector<int> vals(sumM+1);
        for(int y=0;y<=sumM;y++) vals[y]=valsY[B][y];
        vector<int> coef=interpolateConsecutive(vals,0);
        for(int m=0;m<=sumM;m++) p[B][m]=coef[m];
    }
    return p;
}

int main(){
    ios::sync_with_stdio(false); cin.tie(nullptr);
    int n; if(!(cin>>n)) return 0;
    vector<vector<int>> adj(n+1);
    for(int i=0;i<n-1;i++){int x,y;cin>>x>>y;adj[x].push_back(y);adj[y].push_back(x);}
    fact[0]=1; for(int i=1;i<=n+4;i++) fact[i]=(long long)fact[i-1]*i%MOD;
    invfact[n+4]=(int)modpow(fact[n+4],MOD-2);
    for(int i=n+4;i>=1;i--) invfact[i-1]=(long long)invfact[i]*i%MOD;
    comb[0][0]=1;
    for(int i=1;i<=n+4;i++){
        comb[i][0]=comb[i][i]=1;
        for(int j=1;j<i;j++) comb[i][j]=addm(comb[i-1][j-1],comb[i-1][j]);
    }
    vector<int> par(n+1,0), order; order.reserve(n);
    vector<int> st{1}; par[1]=-1;
    while(!st.empty()){int u=st.back();st.pop_back();order.push_back(u);for(int v:adj[u])if(v!=par[u]){par[v]=u;st.push_back(v);}}
    vector<vector<int>> children(n+1);
    for(int v=2;v<=n;v++) children[par[v]].push_back(v);
    vector<int> sz(n+1,0);
    vector<vector<int>> A(n+1);

    for(int idx=n-1;idx>=0;--idx){
        int u=order[idx];
        int N=1; int maxS=0; int heavy=-1;
        for(int c:children[u]){
            N+=sz[c];
            if(sz[c]>maxS){maxS=sz[c]; heavy=c;}
        }
        sz[u]=N;
        if(N==1){ A[u]={1,1}; continue; }
        int M=N-maxS;
        bool useDirect = (M<=DIRECT_THRESHOLD);
        if(useDirect){
            int sH=maxS;
            vector<int> res(N+1,0);
            // complement capacities (root + all non-heavy children)
            vector<int> compCaps; compCaps.push_back(1);
            for(int c:children[u]) if(c!=heavy) compCaps.push_back(sz[c]);
            // P_excl_h
            vector<vector<int>> pH=bivariateProduct(compCaps,M);
            // Wsum_d(y) for heavy branch capacity sH, d=0..M
            vector<vector<int>> Wsum(M+1);
            vector<int> fall(min(sH,M+1)+1,0);
            for(int m=0;m<=min(sH,M+1);m++){
                fall[m]=(long long)fact[sH]*invfact[sH-m]%MOD;
            }
            for(int d=0;d<=M;d++){
                int memo=min(sH,d+1);
                Wsum[d].assign(memo+1,0);
                Wsum[d][0]=fact[d];
                for(int m=1;m<=memo;m++){
                    long long S=fact[d];
                    S=S*fact[d+1]%MOD;
                    S=S*invfact[d-m+1]%MOD;
                    S=S*invfact[m]%MOD;
                    Wsum[d][m]=(long long)fall[m]*S%MOD;
                }
            }
            // helper add product p[B]*Wsum[B] to res
            auto addPolyToRes=[&](const vector<int>& P,const vector<int>& Q){
                vector<int> prod=polyMul(P,Q);
                int lim=min((int)prod.size()-1,N);
                for(int i=0;i<=lim;i++){
                    int v=res[i]+prod[i]; if(v>=MOD)v-=MOD; res[i]=v;
                }
            };
            // TypeII(a)
            for(int B=0;B<=M;B++){
                addPolyToRes(pH[B],Wsum[B]);
            }
            // Heavy child TypeII(b)
            if(sH>=2){
                vector<int> gmat;
                computeGMat(A[heavy],sH,gmat);
                int width=sH+1;
                vector<int> R(sH+1);
                for(int B=0;B<=M;B++){
                    fill(R.begin(),R.end(),0);
                    if(B==0){
                        for(int n=0;n<=sH;n++) R[n]=gmat[n];
                    } else {
                        long long w0=fact[B];
                        for(int n=0;n<=sH;n++) R[n]=(long long)w0*gmat[n]%MOD;
                        for(int b=1;b<=sH-2;b++){
                            long long w=(long long)B*fact[B+b-1]%MOD;
                            if(!w) continue;
                            const int *row=&gmat[b*width];
                            for(int n=0;n<=sH;n++){
                                R[n]=(R[n]+w*row[n])%MOD;
                            }
                        }
                    }
                    addPolyToRes(pH[B],R);
                }
            }
            // Small children groups
            map<int, vector<int>> groups;
            for(int c:children[u]){
                if(c==heavy) continue;
                int sc=sz[c];
                if(sc<2) continue;
                auto &v=groups[sc];
                if(v.empty()) v.assign(sc+1,0);
                for(int t=2;t<=sc;t++) v[t]=addm(v[t],A[c][t]);
            }
            if(!groups.empty()){
                int K=2*M+1; // safe degree bound
                vector<int> smallVals(K+1,0);
                int maxCompCap=0;
                for(int r:compCaps) maxCompCap=max(maxCompCap,r);
                int maxCap=max(maxCompCap,M); // M works for all small sizes too
                vector<vector<int>> Wtab;
                vector<int> powY(M+2), WsumVal(M+2);
                for(int y=0;y<=K;y++){
                    int ym=y%MOD;
                    buildWTables(maxCap,ym,Wtab);
                    powY[0]=1; for(int i=1;i<=M+1;i++) powY[i]=(long long)powY[i-1]*ym%MOD;
                    // evaluate Wsum[d](y) for d=0..M
                    for(int d=0;d<=M;d++){
                        long long val=0;
                        const auto &poly=Wsum[d];
                        for(int m=(int)poly.size()-1;m>=0;m--){
                            val=(val*ym+poly[m])%MOD;
                        }
                        WsumVal[d]=(int)val;
                    }
                    // P_all_small = W_1 * prod over small children (all non-heavy children)
                    vector<int> Pall(1,1);
                    // root W1
                    Pall=polyMul(Pall,Wtab[1]);
                    for(int c:children[u]) if(c!=heavy){
                        Pall=polyMul(Pall,Wtab[sz[c]]);
                    }
                    Pall.resize(M+1,0);
                    long long totalVal=0;
                    for(auto &it:groups){
                        int sc=it.first;
                        const vector<int>& ag=it.second;
                        // P_other = Pall / W_sc in x up to degree M-sc
                        const auto &Wsc=Wtab[sc];
                        int degO=M-sc;
                        vector<int> Pother(degO+1,0);
                        for(int d=0;d<=degO;d++){
                            long long val=Pall[d];
                            int lim=min(sc,d);
                            for(int b=1;b<=lim;b++){
                                val -= (long long)Wsc[b]*Pother[d-b]%MOD;
                            }
                            val%=MOD; if(val<0)val+=MOD;
                            Pother[d]=(int)val;
                        }
                        // G_group(x;y)
                        vector<int> G(sc-1,0);
                        for(int t=2;t<=sc;t++){
                            int at=ag[t];
                            if(!at) continue;
                            long long scalar=(long long)at*powY[t]%MOD;
                            const auto &Wr=Wtab[sc-t];
                            int maxb=min((int)Wr.size()-1,sc-2);
                            for(int b=0;b<=maxb;b++){
                                G[b]=(G[b]+scalar*Wr[b])%MOD;
                            }
                        }
                        vector<int> Dg(sc-1,0);
                        for(int b=1;b<=sc-2;b++) Dg[b]=(long long)b*G[b]%MOD;
                        vector<int> Q=polyMul(Pother,G);
                        vector<int> QD=polyMul(Pother,Dg);
                        long long lx=0;
                        for(int d=0;d<(int)Q.size() && d<=M;d++){
                            lx += (long long)Q[d]*WsumVal[d]%MOD;
                        }
                        long long l1=0;
                        for(int d=1;d<(int)QD.size() && d<=M;d++){
                            l1 += (long long)QD[d]*WsumVal[d-1]%MOD;
                        }
                        totalVal += lx - l1;
                    }
                    totalVal%=MOD; if(totalVal<0)totalVal+=MOD;
                    smallVals[y]=(int)totalVal;
                }
                vector<int> smallPoly=interpolateConsecutive(smallVals,0);
                int lim=min((int)smallPoly.size()-1,N);
                for(int i=0;i<=lim;i++){
                    int v=res[i]+smallPoly[i]; if(v>=MOD)v-=MOD; res[i]=v;
                }
            }
            A[u]=move(res);
        } else {
            // Evaluation method
            int d=children[u].size();
            int maxCap=max(1,maxS);
            vector<int> vals(N+1,0);
            vector<vector<int>> Wtab;
            for(int jj=0;jj<=N;jj++){
                int y=jj+2; if(y>=MOD)y-=MOD;
                buildWTables(maxCap,y,Wtab);
                vector<int> powY(N+1); powY[0]=1; for(int i=1;i<=N;i++) powY[i]=(long long)powY[i-1]*y%MOD;
                vector<NodePoly> leaves; leaves.reserve(d+1);
                {
                    NodePoly np; np.weight=1; np.W=Wtab[1]; leaves.push_back(move(np));
                }
                for(int c:children[u]){
                    int s=sz[c];
                    NodePoly np; np.weight=s;
                    np.W=Wtab[s];
                    if(s>=2){
                        vector<int> G(s-1,0),D(s-1,0);
                        for(int t=2;t<=s;t++){
                            long long scalar=(long long)A[c][t]*powY[t]%MOD;
                            if(!scalar) continue;
                            const auto &Wr=Wtab[s-t];
                            int maxb=min((int)Wr.size()-1,s-2);
                            for(int b=0;b<=maxb;b++){
                                G[b]=(G[b]+scalar*Wr[b])%MOD;
                            }
                        }
                        for(int b=1;b<=s-2;b++) D[b]=(long long)b*G[b]%MOD;
                        np.G=move(G); np.D=move(D);
                    }
                    leaves.push_back(move(np));
                }
                vector<int> pref(leaves.size()+1,0);
                for(size_t i=0;i<leaves.size();i++) pref[i+1]=pref[i]+leaves[i].weight;
                NodePoly res=buildProd(leaves,0,(int)leaves.size()-1,pref);
                long long val=0;
                for(size_t B=0;B<res.W.size();B++) val += (long long)res.W[B]*fact[B]%MOD;
                for(size_t B=0;B<res.G.size();B++) val += (long long)res.G[B]*fact[B]%MOD;
                for(size_t B=1;B<res.D.size();B++) val -= (long long)res.D[B]*fact[B-1]%MOD;
                val%=MOD; if(val<0)val+=MOD;
                vals[jj]=(int)val;
            }
            vector<int> poly=interpolateConsecutive(vals,2);
            poly.resize(N+1,0);
            A[u]=move(poly);
        }
    }
    cout << A[1][n] % MOD << '\n';
    return 0;
}

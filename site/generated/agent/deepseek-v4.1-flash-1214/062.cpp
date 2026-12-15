#include <bits/stdc++.h>
#include <wmmintrin.h>
using namespace std;
using u32=uint32_t; using u64=uint64_t;

#pragma GCC target("pclmul,sse2")
static inline u32 fmul(u32 a, u32 b){
    __m128i A=_mm_set_epi64x(0,a), B=_mm_set_epi64x(0,b);
    u64 prod=(u64)_mm_cvtsi128_si64(_mm_clmulepi64_si128(A,B,0));
    u64 hi=prod>>32;
    u64 t=(u32)prod ^ (u64)_mm_cvtsi128_si64(_mm_clmulepi64_si128(_mm_set_epi64x(0,hi),_mm_set_epi64x(0,0x8D),0));
    u64 h=t>>32;
    return (u32)t ^ (u32)_mm_cvtsi128_si64(_mm_clmulepi64_si128(_mm_set_epi64x(0,h),_mm_set_epi64x(0,0x8D),0));
}
static inline u32 fpow(u32 a,u64 e){u32 r=1;while(e){if(e&1)r=fmul(r,a);a=fmul(a,a);e>>=1;}return r;}
static inline u32 finv(u32 a){return fpow(a,4294967294ULL);}

static u64 rngState = (u64)chrono::steady_clock::now().time_since_epoch().count() ^ 0x9e3779b97f4a7c15ULL;
static inline u64 rnd64(){ rngState ^= rngState<<7; rngState ^= rngState>>9; return rngState; }
static inline u32 rndField(){ u32 v=(u32)rnd64(); return v?v:1; }

struct Rep{
    int n,m,d;
    bool dual;
    vector<int> U,V;
    // primal no extra
    // dual tree data
    vector<int> par,pEdge,order,ju,jv;
    vector<char> treeEdgeFlag;
    vector<u32> x;
    void initPrimal(int n_,int m_,const vector<int>&u,const vector<int>&v,const vector<u32>&X){
        n=n_;m=m_;d=n-1;dual=false;U=u;V=v;x=X;
    }
    void initDual(int n_,int m_,const vector<int>&u,const vector<int>&v,const vector<u32>&X){
        n=n_;m=m_;d=m-n+1;dual=true;U=u;V=v;x=X;
        vector<int> dsu(n); iota(dsu.begin(),dsu.end(),0);
        function<int(int)> find=[&](int a){while(dsu[a]!=a){dsu[a]=dsu[dsu[a]];a=dsu[a];}return a;};
        vector<char> inTree(m,0);
        vector<vector<pair<int,int>>> adj(n);
        int cnt=0;
        for(int i=0;i<m && cnt<n-1;i++){
            int a=find(U[i]),b=find(V[i]);
            if(a!=b){dsu[a]=b;inTree[i]=1;adj[U[i]].push_back({V[i],i});adj[V[i]].push_back({U[i],i});cnt++;}
        }
        par.assign(n,-1);pEdge.assign(n,-1);order.clear();order.reserve(n);
        order.push_back(0);par[0]=0;
        for(int qi=0;qi<(int)order.size();qi++){
            int a=order[qi];
            for(auto [b,e]:adj[a]) if(par[b]==-1){par[b]=a;pEdge[b]=e;order.push_back(b);}
        }
        treeEdgeFlag.assign(m,0);ju.clear();jv.clear();
        for(int i=0;i<m;i++){
            if(inTree[i]) treeEdgeFlag[i]=1;
            else {ju.push_back(U[i]);jv.push_back(V[i]);}
        }
    }
    void applyT(const vector<u32>& v, vector<u32>& w, vector<u32>& diff){
        if(!dual){
            int d_=d;
            for(int i=0;i<m;i++){
                int a=U[i],b=V[i];
                u32 va=(a<d_?v[a]:0), vb=(b<d_?v[b]:0);
                w[i]=va^vb;
            }
        } else {
            fill(diff.begin(),diff.end(),0);
            int j=0;
            for(int i=0;i<m;i++){
                if(!treeEdgeFlag[i]){
                    u32 val=v[j];
                    diff[ju[j]]^=val; diff[jv[j]]^=val;
                    w[i]=val;
                    j++;
                }
            }
            for(int idx=n-1;idx>0;idx--){
                int a=order[idx];
                int pe=pEdge[a];
                w[pe]=diff[a];
                diff[par[a]]^=diff[a];
            }
        }
    }
    void apply(const vector<u32>& w, vector<u32>& out, vector<u32>& pref){
        fill(out.begin(),out.end(),0);
        if(!dual){
            int d_=d;
            for(int i=0;i<m;i++){
                int a=U[i],b=V[i];
                u32 val=w[i];
                if(a<d_) out[a]^=val;
                if(b<d_) out[b]^=val;
            }
        } else {
            fill(pref.begin(),pref.end(),0);
            for(int idx=1;idx<n;idx++){
                int a=order[idx];
                pref[a]=pref[par[a]] ^ w[pEdge[a]];
            }
            int j=0;
            for(int i=0;i<m;i++){
                if(!treeEdgeFlag[i]){
                    out[j]=w[i]^pref[ju[j]]^pref[jv[j]];
                    j++;
                }
            }
        }
    }
};

static pair<int,u32> berlekampMassey(const vector<u32>& s){
    vector<u32> C(1,1), B(1,1);
    int L=0, m=1;
    u32 invb=1;
    for(int n=0;n<(int)s.size();n++){
        u32 d=s[n];
        int lim=min(L,(int)C.size()-1);
        for(int i=1;i<=lim;i++) d ^= fmul(C[i], s[n-i]);
        if(d==0){ m++; }
        else {
            vector<u32> T=C;
            u32 coef=fmul(d,invb);
            if((int)C.size() < (int)B.size()+m) C.resize(B.size()+m,0);
            for(int i=0;i<(int)B.size();i++) C[i+m] ^= fmul(coef,B[i]);
            if(2*L <= n){
                L=n+1-L;
                B=T;
                invb=finv(d);
                m=1;
            } else m++;
        }
    }
    if((int)C.size()<L+1) C.resize(L+1,0);
    u32 cst = (L<(int)C.size()? C[L]:0);
    return {L,cst};
}

struct Solver{
    int n,m,d;
    Rep LA, RB;
    vector<u32> x;
    vector<u32> tmp,diff,pref,cur,nxt,out;
    vector<char> umask;
    Solver(int n_,int m_,const vector<int>& au,const vector<int>& av,const vector<int>& bu,const vector<int>& bv,
           const vector<int>& A_missing,const vector<int>& B_missing) // unused params? skip
    {}
};

static u32 detBlackBox(Rep& L, Rep& R, int d, const vector<u32>& x,
                       vector<u32>& cur, vector<u32>& nxt, vector<u32>& tmp,
                       vector<u32>& diff, vector<u32>& pref, vector<u32>& out,
                       vector<u32>& seq, vector<char>& umask){
    int m=L.m;
    L.x=x; R.x=x; // x vector same; applyT uses x in caller not member actually we multiply in loop
    seq.resize(2*d+2);
    auto run=[&](const vector<u32>* dsc, int terms)->pair<int,u32>{
        for(int i=0;i<d;i++) cur[i]=rndField();
        bool any=false; for(int i=0;i<d;i++){ umask[i]=rnd64()&1; any|=(umask[i]!=0); }
        if(!any) umask[rnd64()%d]=1;
        for(int k=0;k<terms;k++){
            u32 dot=0;
            for(int i=0;i<d;i++) if(umask[i]) dot^=cur[i];
            seq[k]=dot;
            if(k+1<terms){
                if(dsc){ for(int i=0;i<d;i++) cur[i]=fmul(cur[i],(*dsc)[i]); }
                R.applyT(cur,tmp,diff);
                for(int i=0;i<m;i++) tmp[i]=fmul(tmp[i], x[i]);
                L.apply(tmp,nxt,pref);
                cur.swap(nxt);
            }
        }
        return berlekampMassey(seq);
    };
    int terms=2*d+2;
    auto res=run(nullptr,terms);
    int deg=res.first; u32 cst=res.second;
    if(cst==0) return 0;
    if(deg>=d) return cst;
    for(int attempt=0; attempt<8; attempt++){
        vector<u32> dsc(d); u32 prod=1;
        for(int i=0;i<d;i++){dsc[i]=rndField(); prod=fmul(prod,dsc[i]);}
        auto r2=run(&dsc,terms);
        if(r2.second==0) return 0;
        if(r2.first>=d) return fmul(r2.second, finv(prod));
    }
    return cst;
}

static u32 detDense(Rep& L, Rep& R, int d, const vector<u32>& x){
    vector<vector<u32>> mat(d, vector<u32>(d));
    vector<u32> e(d),tmp(L.m),diff(L.n),pref(L.n),out(d);
    for(int j=0;j<d;j++){
        fill(e.begin(),e.end(),0); e[j]=1;
        R.applyT(e,tmp,diff);
        for(int i=0;i<L.m;i++) tmp[i]=fmul(tmp[i],x[i]);
        L.apply(tmp,out,pref);
        for(int i=0;i<d;i++) mat[i][j]=out[i];
    }
    u32 det=1;
    for(int col=0;col<d;col++){
        int piv=-1;
        for(int r=col;r<d;r++) if(mat[r][col]){piv=r;break;}
        if(piv==-1) return 0;
        if(piv!=col){swap(mat[piv],mat[col]); }
        u32 inv=finv(mat[col][col]);
        for(int r=col+1;r<d;r++) if(mat[r][col]){
            u32 factor=fmul(mat[r][col],inv);
            for(int c=col;c<d;c++) mat[r][c]^=fmul(factor,mat[col][c]);
        }
        det=fmul(det,mat[col][col]);
    }
    return det;
}

static bool solveCase(int n,int m,const vector<int>& au,const vector<int>& av,const vector<int>& bu,const vector<int>& bv){
    if(m==n-1) return false; // both trees all edges -> NO
    int r=n-1, k=m-n+1;
    vector<u32> x(m);
    Rep LA,RB;
    int d;
    if(r<=k){
        d=r;
        LA.initPrimal(n,m,au,av,x);
        RB.initPrimal(n,m,bu,bv,x);
    } else {
        d=k;
        LA.initDual(n,m,au,av,x);
        RB.initDual(n,m,bu,bv,x);
    }
    vector<u32> cur(d),nxt(d),tmp(m),diff(n),pref(n),out(d),seq; vector<char> umask(d);
    for(int rep=0; rep<2; rep++){
        for(int i=0;i<m;i++) x[i]=rndField();
        u32 det1,det2;
        if(d<=64){ det1=detDense(LA,LA,d,x); det2=detDense(LA,RB,d,x); }
        else { det1=detBlackBox(LA,LA,d,x,cur,nxt,tmp,diff,pref,out,seq,umask); det2=detBlackBox(LA,RB,d,x,cur,nxt,tmp,diff,pref,out,seq,umask); }
        if(det1!=det2) return true;
    }
    return false;
}

int main(){
    ios::sync_with_stdio(false); cin.tie(nullptr);
    int T; cin>>T;
    while(T--){
        int n,m; cin>>n>>m;
        vector<int> au(m),av(m),bu(m),bv(m);
        for(int i=0;i<m;i++){
            int a,b,c,e; cin>>a>>b>>c>>e;
            au[i]=a-1;av[i]=b-1;bu[i]=c-1;bv[i]=e-1;
        }
        cout<<(solveCase(n,m,au,av,bu,bv)?"YES":"NO")<<"\n";
    }
}

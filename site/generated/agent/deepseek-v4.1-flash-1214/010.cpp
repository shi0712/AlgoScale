#include <bits/stdc++.h>
using namespace std;
typedef long long ll;
static const int MOD=998244353, G=3;
#ifndef DESC_CUT
#define DESC_CUT 32
#endif
#ifndef DIRECT_LG2
#define DIRECT_LG2 2
#endif
#ifndef DIRECT_CONST
#define DIRECT_CONST 8
#endif
#ifndef DIRECT_PROD
#define DIRECT_PROD 2048
#endif

int modpow(ll a,ll e){ll r=1;a%=MOD;while(e){if(e&1)r=r*a%MOD;a=a*a%MOD;e>>=1;}return (int)r;}
inline int modinv(int a){return modpow(a,MOD-2);}

// ---------- ACL-style NTT ----------
static int sum_e[30], sum_ie[30];
static bool roots_init=false;
void init_roots(){
    if(roots_init) return;
    roots_init=true;
    int cnt2=__builtin_ctz(MOD-1);
    ll e=modpow(G,(MOD-1)>>cnt2), ie=modinv((int)e);
    ll es[30], ies[30];
    for(int i=cnt2;i>=2;i--){ es[i-2]=e; ies[i-2]=ie; e=e*e%MOD; ie=ie*ie%MOD; }
    ll now=1;
    for(int i=0;i<=cnt2-2;i++){ sum_e[i]=(int)(es[i]*now%MOD); now=now*ies[i]%MOD; }
    now=1;
    for(int i=0;i<=cnt2-2;i++){ sum_ie[i]=(int)(ies[i]*now%MOD); now=now*es[i]%MOD; }
}
void butterfly(vector<int>& a){
    int n=a.size(), h=__builtin_ctz(n);
    for(int ph=1;ph<=h;ph++){
        int w=1<<(ph-1), p=1<<(h-ph);
        ll now=1;
        for(int s=0;s<w;s++){
            int offset=s<<(h-ph+1);
            for(int i=0;i<p;i++){
                int l=a[i+offset];
                int r=(int)(a[i+offset+p]*now%MOD);
                int x=l+r; if(x>=MOD)x-=MOD;
                int y=l-r; if(y<0)y+=MOD;
                a[i+offset]=x; a[i+offset+p]=y;
            }
            now=now*sum_e[__builtin_ctz(~(unsigned)s)]%MOD;
        }
    }
}
void butterfly_inv(vector<int>& a){
    int n=a.size(), h=__builtin_ctz(n);
    for(int ph=h;ph>=1;ph--){
        int w=1<<(ph-1), p=1<<(h-ph);
        ll inow=1;
        for(int s=0;s<w;s++){
            int offset=s<<(h-ph+1);
            for(int i=0;i<p;i++){
                int l=a[i+offset];
                int r=a[i+offset+p];
                int x=l+r; if(x>=MOD)x-=MOD;
                int y=l-r; if(y<0)y+=MOD;
                y=(int)((ll)y*inow%MOD);
                a[i+offset]=x; a[i+offset+p]=y;
            }
            inow=inow*sum_ie[__builtin_ctz(~(unsigned)s)]%MOD;
        }
    }
}
static vector<int> FABUF1, FABUF2;
vector<int> mul(const vector<int>& a,const vector<int>& b){
    if(a.empty()||b.empty()) return {};
    int n1=a.size(),n2=b.size();
    if(n1==1){ vector<int> r(b); for(int&x:r)x=(ll)x*a[0]%MOD; return r; }
    if(n2==1){ vector<int> r(a); for(int&x:r)x=(ll)x*b[0]%MOD; return r; }
    if(min(n1,n2)<=24 || (ll)n1*n2<=1024){
        vector<int> r(n1+n2-1,0);
        for(int i=0;i<n1;i++){
            ll ai=a[i]; if(!ai) continue;
            for(int j=0;j<n2;j++){
                r[i+j]=(r[i+j]+ai*b[j])%MOD;
            }
        }
        return r;
    }
    init_roots();
    int n=1; while(n<n1+n2-1) n<<=1;
    FABUF1.assign(n,0); FABUF2.assign(n,0);
    memcpy(FABUF1.data(),a.data(),n1*sizeof(int));
    memcpy(FABUF2.data(),b.data(),n2*sizeof(int));
    butterfly(FABUF1); butterfly(FABUF2);
    for(int i=0;i<n;i++) FABUF1[i]=(ll)FABUF1[i]*FABUF2[i]%MOD;
    butterfly_inv(FABUF1);
    int invn=modinv(n);
    FABUF1.resize(n1+n2-1);
    for(int&x:FABUF1) x=(ll)x*invn%MOD;
    return FABUF1;
}
vector<int> poly_inv(const vector<int>& a,int n){
    vector<int> res(1,modinv(a[0]));
    int len=1;
    while(len<n){
        int m2=min(2*len,n);
        vector<int> f(m2,0);
        for(int i=0;i<m2&&i<(int)a.size();i++) f[i]=a[i];
        vector<int> fr=mul(f,res);
        fr.resize(m2,0);
        for(int i=0;i<m2;i++) fr[i]=fr[i]?MOD-fr[i]:0;
        fr[0]+=2; if(fr[0]>=MOD) fr[0]-=MOD;
        vector<int> nr=mul(res,fr);
        nr.resize(m2);
        res.swap(nr);
        len=m2;
    }
    return res;
}

struct CaseSolver {
    int n,N,K;
    vector<ll> D;            // 1-based d_i
    vector<int> W, invU, prefU, prefInvU;
    vector<int> base;
    long long sumAns=0;
    vector<vector<int>> ptpoly, invrev, cardpoly;
    vector<vector<int>> nttB, nttInv;
    vector<char> ptdone, invdone, carddone, nttReady;
    static const int NTT_THRESH = 64;

    void buildPt(int v,int l,int r){
        if(ptdone[v]) return;
        if(l==r){
            int c=l%MOD;
            ptpoly[v]={ c? MOD-c : 0, 1 };
        } else {
            int mid=(l+r)>>1;
            buildPt(2*v,l,mid);
            buildPt(2*v+1,mid+1,r);
            ptpoly[v]=mul(ptpoly[2*v],ptpoly[2*v+1]);
        }
        ptdone[v]=1;
    }
    const vector<int>& getCard(int v,int l,int r,int lo,int hi){
        if(carddone[v]) return cardpoly[v];
        if(lo>hi){ cardpoly[v]={1}; }
        else if(l==r){
            cardpoly[v]={ W[lo], MOD-1 };
        } else {
            int mid=(l+r)>>1;
            int hiL=(int)(upper_bound(D.begin()+lo,D.begin()+hi+1,(ll)mid)-D.begin())-1;
            const vector<int>& Lp=getCard(2*v,l,mid,lo,hiL);
            const vector<int>& Rp=getCard(2*v+1,mid+1,r,hiL+1,hi);
            if(Lp.size()==1&&Lp[0]==1) cardpoly[v]=Rp;
            else if(Rp.size()==1&&Rp[0]==1) cardpoly[v]=Lp;
            else cardpoly[v]=mul(Lp,Rp);
        }
        carddone[v]=1;
        return cardpoly[v];
    }
    vector<int> polyModNode(const vector<int>& A,int v){
        const vector<int>& B=ptpoly[v];
        int m=(int)B.size()-1;
        int da=(int)A.size()-1;
        if(da<m) return A;
        int k=(int)A.size()-m;
        if(m < NTT_THRESH){
            if(!invdone[v]){
                vector<int> revB(B.rbegin(),B.rend());
                invrev[v]=poly_inv(revB,m);
                invdone[v]=1;
            }
            vector<int> revA(k);
            for(int i=0;i<k;i++) revA[i]=A[da-i];
            vector<int> invk(invrev[v].begin(),invrev[v].begin()+k);
            vector<int> Qrev=mul(revA,invk);
            Qrev.resize(k);
            reverse(Qrev.begin(),Qrev.end());
            vector<int> QB=mul(Qrev,B);
            vector<int> R(m,0);
            for(int i=0;i<m;i++){
                int av=(i<=da)?A[i]:0;
                int bv=(i<(int)QB.size())?QB[i]:0;
                int x=av-bv; if(x<0)x+=MOD;
                R[i]=x;
            }
            return R;
        }
        int sz=2*m;
        if(!nttReady[v]){
            vector<int> revB(B.rbegin(),B.rend());
            vector<int> rv=poly_inv(revB,m);
            nttInv[v].assign(sz,0);
            memcpy(nttInv[v].data(), rv.data(), m*sizeof(int));
            butterfly(nttInv[v]);
            nttB[v].assign(sz,0);
            memcpy(nttB[v].data(), B.data(), (m+1)*sizeof(int));
            butterfly(nttB[v]);
            nttReady[v]=1;
        }
        int invsz=modinv(sz);
        vector<int> buf(sz,0);
        for(int i=0;i<k;i++) buf[i]=A[da-i];
        butterfly(buf);
        const vector<int>& tI=nttInv[v];
        for(int i=0;i<sz;i++) buf[i]=(ll)buf[i]*tI[i]%MOD;
        butterfly_inv(buf);
        // Qrev = buf[0..k-1]*invsz ; Q = reverse
        vector<int> buf2(sz,0);
        for(int i=0;i<k;i++){
            int val=(ll)buf[k-1-i]*invsz%MOD;
            buf2[i]=val;
        }
        butterfly(buf2);
        const vector<int>& tB=nttB[v];
        for(int i=0;i<sz;i++) buf2[i]=(ll)buf2[i]*tB[i]%MOD;
        butterfly_inv(buf2);
        vector<int> R(m,0);
        for(int i=0;i<m;i++){
            int bv=(i<sz)?(int)((ll)buf2[i]*invsz%MOD):0;
            int av=(i<=da)?A[i]:0;
            int x=av-bv; if(x<0)x+=MOD;
            R[i]=x;
        }
        return R;
    }
    void descend(const vector<int>& rem,int v,int l,int r){
        int sz=r-l+1;
        if(sz<=DESC_CUT){
            int deg=(int)rem.size()-1;
            for(int t=l;t<=r;t++){
                int x=t%MOD; int val=0;
                for(int i=deg;i>=0;i--) val=((ll)val*x+rem[i])%MOD;
                base[t]=(ll)base[t]*val%MOD;
            }
            return;
        }
        if(l==r){
            base[l]=(ll)base[l]*rem[0]%MOD;
            return;
        }
        int mid=(l+r)>>1;
        buildPt(2*v,l,mid);
        buildPt(2*v+1,mid+1,r);
        vector<int> rl=polyModNode(rem,2*v);
        vector<int> rr=polyModNode(rem,2*v+1);
        descend(rl,2*v,l,mid);
        descend(rr,2*v+1,mid+1,r);
    }
    void applyPolyMulti(const vector<int>& polyA,int v,int l,int r){
        int deg=(int)polyA.size()-1;
        int len=r-l+1;
        if(deg==0){
            int c0=polyA[0];
            if(c0!=1) for(int t=l;t<=r;t++) base[t]=(ll)base[t]*c0%MOD;
            return;
        }
        buildPt(v,l,r);
        vector<int> rem;
        if(deg<len) rem=polyA;
        else {
            const vector<int>& B=ptpoly[v];
            int lead=polyA[deg];
            rem.assign(len,0);
            for(int i=0;i<len;i++){
                int av=polyA[i];
                int bv=(int)((ll)lead*B[i]%MOD);
                int x=av-bv; if(x<0)x+=MOD;
                rem[i]=x;
            }
        }
        descend(rem,v,l,r);
    }
    void dfs(int v,int L,int R,int lo,int hi){
        if(L>=n) return;
        if(lo>hi){
            int upto=min(R,n-1);
            ll s=0;
            for(int r=L;r<=upto;r++) s+=base[r];
            sumAns=(sumAns+s)%MOD;
            return;
        }
        if(L==R){
            int c=lo;
            int num=W[c]-L; // positive
            ll val=(ll)base[L]*num%MOD*invU[c]%MOD;
            sumAns=(sumAns+val)%MOD;
            return;
        }
        int mid=(L+R)>>1;
        int hiL=(int)(upper_bound(D.begin()+lo,D.begin()+hi+1,(ll)mid)-D.begin())-1;
        if(hiL>=lo && mid+1<n){
            int deg=hiL-lo+1;
            int len=R-mid;
            int invUr=(ll)prefInvU[hiL]*prefU[lo-1]%MOD;
            int upto=min(R,n-1);
            int lg=31-__builtin_clz(len);
            bool direct = (len<=32 || deg<=DIRECT_LG2*lg*lg+DIRECT_CONST || (ll)deg*len<=DIRECT_PROD);
            if(direct){
                for(int r=mid+1;r<=upto;r++){
                    ll val=1;
                    for(int c=lo;c<=hiL;c++) val=val*(W[c]-r)%MOD;
                    base[r]=(ll)base[r]*((ll)val*invUr%MOD)%MOD;
                }
            } else if(W[lo]==W[hiL]){
                int w=W[lo];
                for(int r=mid+1;r<=upto;r++){
                    int val=modpow(w-r, deg);
                    base[r]=(ll)base[r]*((ll)val*invUr%MOD)%MOD;
                }
            } else {
                const vector<int>& poly=getCard(2*v,L,mid,lo,hiL);
                applyPolyMulti(poly,2*v+1,mid+1,R);
                if(invUr!=1){
                    for(int r=mid+1;r<=upto;r++) base[r]=(ll)base[r]*invUr%MOD;
                }
            }
        }
        dfs(2*v,L,mid,lo,hiL);
        dfs(2*v+1,mid+1,R,hiL+1,hi);
    }
    int solve(int n_,const vector<int>& a,const vector<int>& nxt,const vector<ll>& f){
        n=n_;
        int m=a.size();
        ll A=1+f[0];
        D.clear(); D.push_back(0);
        vector<char> seen(2*n+1,0);
        for(int j=0;j<m;j++){
            if(!seen[a[j]]){
                seen[a[j]]=1;
                ll d=f[0]-f[j];
                if(d<=n-1) D.push_back(d);
                else break;
            }
        }
        K=(int)D.size()-1;
        W.assign(K+1,0); invU.assign(K+1,0);
        prefU.assign(K+1,1); prefInvU.assign(K+1,1);
        for(int i=1;i<=K;i++){
            ll b=D[i]-(i-1);
            ll w=(2LL*n-1+b); // < MOD
            W[i]=(int)w;
            int u=(int)((2LL*n-i+1)%MOD);
            invU[i]=modinv(u);
            prefU[i]=(ll)prefU[i-1]*u%MOD;
            prefInvU[i]=(ll)prefInvU[i-1]*invU[i]%MOD;
        }
        N=1; while(N<n) N<<=1;
        base.assign(N,1);
        ptpoly.assign(2*N,{}); invrev.assign(2*N,{});
        cardpoly.assign(2*N,{});
        nttB.assign(2*N,{}); nttInv.assign(2*N,{});
        ptdone.assign(2*N,0); invdone.assign(2*N,0); carddone.assign(2*N,0); nttReady.assign(2*N,0);
        sumAns=0;
        dfs(1,0,N-1,1,K);
        ll ans=((A%MOD)+n-sumAns)%MOD; if(ans<0) ans+=MOD;
        return (int)ans;
    }
};

int main(){
    int T; if(scanf("%d",&T)!=1) return 0;
    while(T--){
        int n,m; scanf("%d %d",&n,&m);
        vector<int> a(m);
        for(int i=0;i<m;i++) scanf("%d",&a[i]);
        vector<int> nxt(m,-1);
        vector<int> last(2*n+1,-1);
        for(int j=m-1;j>=0;j--){ nxt[j]=last[a[j]]; last[a[j]]=j; }
        vector<ll> f(m+1,0);
        for(int j=m-1;j>=0;j--){
            ll best=0;
            if(j+1<m) best=1+f[j+1];
            if(nxt[j]!=-1) best=max(best,(ll)(n+1)+f[nxt[j]]);
            f[j]=best;
        }
        CaseSolver cs;
        printf("%d\n", cs.solve(n,a,nxt,f));
    }
}

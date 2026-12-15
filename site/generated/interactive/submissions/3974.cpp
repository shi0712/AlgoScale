#include <bits/stdc++.h>
using namespace std;

static const vector<vector<int>> PRE16_5 = {
  {12,2,8,10,0},
  {2,9,4,12,7},
  {9,5,8,6,0},
  {14,10,13,9,15},
  {13,15,12,8,7},
  {14,11,4,8,5},
  {3,1,11,8,9},
  {3,14,13,1,2},
  {4,6,10,0,13},
  {1,15,0,4,3},
  {11,5,6,2,15},
  {7,3,5,10,1},
  {5,11,12,10,13},
  {11,14,7,0,6},
  {1,3,6,12,14},
};
static const vector<vector<int>> PRE16_9 = {
  {1,2,7,10,3,15,0,8,5},
  {6,7,9,13,4,12,2,8,0},
  {11,14,5,8,2,7,0,15,10},
  {12,5,10,6,8,9,15,13,4},
  {6,13,12,1,4,11,3,14,9},
};
static const vector<vector<int>> PRE32_5 = {
  {10,6,30,17,21},
  {16,9,14,21,15},
  {7,14,28,5,22},
  {5,30,25,21,13},
  {28,29,21,0,3},
  {2,30,20,22,15},
  {13,0,1,2,8},
  {9,4,0,17,22},
  {9,12,18,8,30},
  {18,13,31,7,11},
  {17,12,25,26,16},
  {9,29,11,5,19},
  {10,3,20,25,4},
  {17,15,29,19,18},
  {10,2,26,18,4},
  {19,13,0,12,20},
  {5,6,18,20,25},
  {7,17,1,19,3},
  {17,8,23,3,5},
  {7,20,26,9,28},
  {20,8,14,29,16},
  {24,21,12,27,7},
  {11,6,9,1,16},
  {4,30,31,24,29},
  {15,4,8,7,10},
  {18,25,14,24,0},
  {5,19,14,2,12},
  {13,3,15,16,18},
  {1,19,30,28,25},
  {22,23,29,26,13},
  {23,16,0,7,30},
  {2,17,16,31,28},
  {9,13,10,14,17},
  {7,6,29,25,2},
  {30,29,17,19,27},
  {16,27,13,5,4},
  {8,24,28,6,13},
  {23,15,9,31,25},
  {31,22,6,3,12},
  {11,20,23,2,21},
  {25,27,11,22,8},
  {5,15,1,26,24},
  {3,26,14,30,11},
  {4,21,1,22,18},
  {23,1,10,12,29},
  {10,18,23,28,27},
  {6,4,23,14,19},
  {19,10,16,24,22},
  {9,24,27,3,2},
  {11,0,31,10,5},
  {1,20,14,31,27},
  {26,31,19,21,8},
  {11,24,20,23,17},
  {15,6,0,26,27},
  {11,15,4,28,12},
};

static int polyMod(int a, int b){
    int db = 31 - __builtin_clz(b);
    while(a && (31 - __builtin_clz(a)) >= db){
        int da = 31 - __builtin_clz(a);
        a ^= b << (da - db);
    }
    return a;
}
static int irrCache[12];
static int findIrreducible(int d){
    if(irrCache[d]) return irrCache[d];
    if(d==1){ irrCache[d]=3; return 3; }
    for(int poly=(1<<d)|1; poly < (1<<(d+1)); poly+=2){
        bool ok=true;
        for(int deg=1; deg*2<=d && ok; deg++){
            for(int div=(1<<deg)|1; div < (1<<(deg+1)); div+=2){
                if(polyMod(poly, div)==0){ ok=false; break; }
            }
        }
        if(ok){ irrCache[d]=poly; return poly; }
    }
    return 0;
}
static int gfMul(int a, int b, int d, int poly){
    int res=0;
    int mask=(1<<d)-1;
    a &= mask; b &= mask;
    while(b){
        if(b&1) res ^= a;
        b >>= 1;
        a <<= 1;
        if(a & (1<<d)) a ^= poly;
    }
    return res & mask;
}

static vector<vector<int>> greedyCover(int n, int B, int seed){
    mt19937 rng(seed);
    long long total = 1LL*n*(n-1)/2;
    vector<vector<unsigned char>> unc(n, vector<unsigned char>(n,0));
    for(int i=0;i<n;i++) for(int j=i+1;j<n;j++) unc[i][j]=unc[j][i]=1;
    vector<vector<int>> blocks;
    long long covered=0;
    while(covered<total){
        int bestu=-1,bestd=-1;
        for(int i=0;i<n;i++){
            int d=0; for(int j=0;j<n;j++) d+=unc[i][j];
            if(d>bestd || (d==bestd && (rng()&1))){bestd=d;bestu=i;}
        }
        if(bestd<=0) break;
        vector<int> S; S.reserve(B);
        vector<unsigned char> in(n,0);
        S.push_back(bestu); in[bestu]=1;
        vector<int> gain(n,0);
        for(int j=0;j<n;j++) if(!in[j]) gain[j]=unc[bestu][j];
        while((int)S.size()<B){
            int best=-1,bg=-1;
            for(int j=0;j<n;j++) if(!in[j]){
                if(gain[j]>bg || (gain[j]==bg && (rng()&1))){bg=gain[j];best=j;}
            }
            if(best==-1 || bg<=0) break;
            S.push_back(best); in[best]=1;
            for(int j=0;j<n;j++) if(!in[j]) gain[j]+=unc[best][j];
        }
        if((int)S.size()>=2){
            int cur=0;
            for(int i=0;i<(int)S.size();i++) for(int j=i+1;j<(int)S.size();j++) cur+=unc[S[i]][S[j]];
            for(int iter=0; iter<200; iter++){
                int idx=rng()%S.size();
                int outv=S[idx];
                int loss=0; for(int x:S) if(x!=outv) loss+=unc[outv][x];
                int bestv=-1,bestdelta=-1000000000;
                int tries = n<=256 ? n : 64;
                for(int t=0;t<tries;t++){
                    int cand = (n<=256 ? t : (int)(rng()%n));
                    if(in[cand]) continue;
                    int add=0; for(int x:S) if(x!=outv) add+=unc[cand][x];
                    int delta=add-loss;
                    if(delta>bestdelta || (delta==bestdelta && (rng()&1))){bestdelta=delta;bestv=cand;}
                }
                if(bestv!=-1 && bestdelta>0){
                    in[outv]=0; in[bestv]=1; S[idx]=bestv;
                    cur += bestdelta;
                }
            }
        }
        int sc=0;
        for(int i=0;i<(int)S.size();i++) for(int j=i+1;j<(int)S.size();j++) sc+=unc[S[i]][S[j]];
        if(sc==0) break;
        for(int i=0;i<(int)S.size();i++) for(int j=i+1;j<(int)S.size();j++){
            int a=S[i],b=S[j];
            if(unc[a][b]){ unc[a][b]=unc[b][a]=0; covered++; }
        }
        blocks.push_back(S);
    }
    return blocks;
}

static vector<vector<int>> subspaceBlocks(int n, int k){
    int L = __builtin_ctz((unsigned)n);
    int b = __builtin_ctz((unsigned)k);
    int D = L - b;
    int bestd=-1; long long bestP=LLONG_MAX;
    for(int d=1; d<=b; d++){
        if(D % d) continue;
        long long P = ((1LL << (D+d)) - 1) / ((1LL << d) - 1);
        if(P < bestP){ bestP=P; bestd=d; }
    }
    int d=bestd;
    int t=b-d;
    int Lp=D+d;
    int r=Lp/d;
    int q=1<<d;
    int poly=findIrreducible(d);
    int Wsize=1<<Lp;
    vector<vector<int>> blocks;
    for(int code=1; code<Wsize; code++){
        bool found=false, ok=true;
        for(int i=0;i<r;i++){
            int c=(code>>(i*d))&(q-1);
            if(c){ found=true; if(c!=1) ok=false; break; }
        }
        if(!found || !ok) continue;
        vector<int> H;
        H.reserve(k);
        for(int alpha=0; alpha<q; alpha++){
            int wlin=0;
            for(int i=0;i<r;i++){
                int c=(code>>(i*d))&(q-1);
                int prod=gfMul(alpha,c,d,poly);
                wlin |= prod << (i*d);
            }
            int wpart = wlin << t;
            for(int u=0; u<(1<<t); u++){
                H.push_back(u | wpart);
            }
        }
        vector<char> used(n,0);
        for(int x=0;x<n;x++){
            if(used[x]) continue;
            vector<int> blk; blk.reserve(k);
            for(int h:H){
                int y=x ^ h;
                used[y]=1;
                blk.push_back(y);
            }
            sort(blk.begin(), blk.end());
            blocks.push_back(move(blk));
        }
    }
    return blocks;
}

static vector<vector<int>> groupBlocks128_4(){
    int n=128, k=4, m=32;
    vector<vector<int>> blocks;
    for(int g=0;g<m;g++){
        vector<int> b;
        for(int t=0;t<k;t++) b.push_back(g*k+t);
        blocks.push_back(b);
    }
    int poly=findIrreducible(2);
    for(const auto &gb : PRE32_5){
        for(int x=0;x<4;x++){
            for(int y=0;y<4;y++){
                int vals[5];
                vals[0]=y;
                vals[1]=x;
                for(int a=1;a<=3;a++){
                    vals[a+1] = x ^ gfMul(a,y,2,poly);
                }
                vector<int> blk;
                for(int c=0;c<5;c++) blk.push_back(gb[c]*4 + vals[c]);
                sort(blk.begin(), blk.end());
                blocks.push_back(move(blk));
            }
        }
    }
    return blocks;
}

static vector<vector<int>> stsBlocks(int n){
    int v=n-1;
    vector<vector<int>> blocks;
    for(int x=1;x<=v;x++){
        for(int y=x+1;y<=v;y++){
            int z=x^y;
            if(z>y){
                blocks.push_back({x-1, y-1, z-1});
            }
        }
    }
    for(int i=0;i+1<v;i+=2){
        blocks.push_back({i, i+1, v});
    }
    if(v&1){
        blocks.push_back({0, v-1, v});
    }
    return blocks;
}

static vector<vector<int>> buildBlocks(int n, int k){
    if(k==n){
        vector<int> b(n); iota(b.begin(), b.end(), 0);
        return {b};
    }
    if(k==2){
        return stsBlocks(n);
    }
    if(k==4){
        if(n==8) return greedyCover(8,5,1);
        if(n==16) return PRE16_5;
        if(n==32) return PRE32_5;
        if(n==64) return greedyCover(64,5,1);
        if(n==128) return groupBlocks128_4();
    }
    if(k==8){
        if(n==16) return PRE16_9;
        if(n==256) return greedyCover(256,9,1);
    }
    return subspaceBlocks(n,k);
}

#ifdef LOCAL_VERIFY
static void verifyAll(){
    for(int L=1;L<=10;L++){
        int n=1<<L;
        for(int b=1;b<=L;b++){
            int k=1<<b;
            if(n*n > 10000*k) continue;
            if(k==1) continue;
            auto blocks = buildBlocks(n,k);
            vector<vector<unsigned char>> seen(n, vector<unsigned char>(n,0));
            long long queries=0;
            for(auto blk: blocks){
                sort(blk.begin(), blk.end());
                if((int)blk.size() > k+1){
                    cerr<<"TOO BIG "<<n<<" "<<k<<" size "<<blk.size()<<"\n"; abort();
                }
                if(blk.size()==1) continue;
                queries += blk.size();
                for(int i=0;i<(int)blk.size();i++)
                    for(int j=i+1;j<(int)blk.size();j++)
                        seen[blk[i]][blk[j]]=seen[blk[j]][blk[i]]=1;
            }
            int missing=0;
            for(int i=0;i<n;i++) for(int j=i+1;j<n;j++) if(!seen[i][j]) missing++;
            cout<<"VERIFY n="<<n<<" k="<<k<<" blocks="<<blocks.size()<<" queries="<<queries<<" missingPairs="<<missing<<" ratio="<<(double)queries/(1.0*n*n/k)<<"\n";
            if(missing){ cerr<<"Coverage failed\n"; abort(); }
        }
    }
    // verify k=1 Walecki paths
    for(int L=1;L<=6;L++){
        int n=1<<L;
        if(n*n > 10000*1) continue;
        int m=n/2;
        vector<vector<unsigned char>> seen(n, vector<unsigned char>(n,0));
        long long queries=0;
        for(int i=0;i<m;i++){
            vector<int> path;
            path.push_back(i);
            for(int kk=1;kk<=m-1;kk++){
                int a=((i-kk)%n+n)%n;
                int c=(i+kk)%n;
                path.push_back(a);
                path.push_back(c);
            }
            path.push_back((i+m)%n);
            if((int)path.size()!=n){ cerr<<"bad path size\n"; abort();}
            queries += path.size();
            for(int t=1;t<n;t++){
                int u=path[t-1], v=path[t];
                if(u>v) swap(u,v);
                if(seen[u][v]){ cerr<<"dup edge\n"; abort();}
                seen[u][v]=1;
            }
        }
        int missing=0, dup=0;
        for(int u=0;u<n;u++)for(int v=u+1;v<n;v++) if(!seen[u][v]) missing++;
        cout<<"VERIFY k1 n="<<n<<" queries="<<queries<<" missing="<<missing<<"\n";
        if(missing){ cerr<<"k1 coverage failed\n"; abort(); }
    }
}
#endif

int main(){
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
#ifdef LOCAL_VERIFY
    verifyAll();
    return 0;
#else
    int n,k;
    if(!(cin>>n>>k)) return 0;
    if(n==1){
        cout << "! 1" << "\n" << flush;
        return 0;
    }
    if(k==1){
        int m=n/2;
        vector<int> par(n), sz(n,1);
        iota(par.begin(), par.end(), 0);
        function<int(int)> findp = [&](int x){ while(par[x]!=x){ par[x]=par[par[x]]; x=par[x]; } return x; };
        auto unite=[&](int a,int b){
            a=findp(a); b=findp(b);
            if(a==b) return;
            if(sz[a]<sz[b]) swap(a,b);
            par[b]=a; sz[a]+=sz[b];
        };
        auto ask=[&](int idx)->char{
            cout << "? " << (idx+1) << "\n" << flush;
            char c; cin >> c;
            if(!cin || c=='E') exit(0);
            return c;
        };
        for(int i=0;i<m;i++){
            cout << "R\n" << flush;
            vector<int> path;
            path.reserve(n);
            path.push_back(i);
            for(int kk=1;kk<=m-1;kk++){
                int a=((i-kk)%n+n)%n;
                int c=(i+kk)%n;
                path.push_back(a);
                path.push_back(c);
            }
            path.push_back((i+m)%n);
            char prev = ask(path[0]);
            (void)prev;
            for(int t=1;t<n;t++){
                char rc = ask(path[t]);
                if(rc=='Y') unite(path[t-1], path[t]);
            }
        }
        int comps=0;
        for(int i=0;i<n;i++) if(findp(i)==i) comps++;
        cout << "! " << comps << "\n" << flush;
        return 0;
    }
    vector<vector<int>> blocks = buildBlocks(n,k);
    vector<char> old(n,0);
    auto ask=[&](int idx)->char{
        cout << "? " << (idx+1) << "\n" << flush;
        char c; cin >> c;
        if(!cin || c=='E') exit(0);
        return c;
    };
    for(auto &blk : blocks){
        sort(blk.begin(), blk.end());
        if(blk.size()<=1) continue;
        cout << "R\n" << flush;
        for(int pos : blk){
            char rc = ask(pos);
            if(rc=='Y') old[pos]=1;
        }
    }
    int d=0;
    for(int i=0;i<n;i++) if(!old[i]) d++;
    cout << "! " << d << "\n" << flush;
    return 0;
#endif
}

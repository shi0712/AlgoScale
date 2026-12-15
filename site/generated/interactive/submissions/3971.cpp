#include <bits/stdc++.h>
using namespace std;

static int n;
static unordered_map<long long, int> qcache;
static vector<int> idOfResp; // value up to 768 -> id
static long long queryCount = 0;
static vector<int> respVal;
static int fcode_[4][4][4];
static bool isS[4][4];
static int decodeVal[5][5][13];
static vector<pair<int,int>> allowedPairs[5][13];
static pair<int,int> pairTypes[6] = {{1,2},{1,3},{1,4},{2,3},{2,4},{3,4}};
static int pairTypeId[5][5];
static bool compat[6][6][5];
static int decodeBits[6][6][5][13];
static map<int, vector<array<int,3>>> allowedMap;
static vector<array<int,3>> allowedList[16];
static vector<int> allowedVals[16]; // for single? not used

static inline int triArea(int a,int b,int c){
    int x[3]={a,b,c};
    if(x[0]>x[1]) swap(x[0],x[1]);
    if(x[1]>x[2]) swap(x[1],x[2]);
    if(x[0]>x[1]) swap(x[0],x[1]);
    if(x[0]+x[1]<=x[2]) return 0;
    return (x[0]+x[1]+x[2])*(-x[0]+x[1]+x[2])*(x[0]-x[1]+x[2])*(x[0]+x[1]-x[2]);
}

static inline long long key3(int a,int b,int c){
    int x[3]={a,b,c};
    if(x[0]>x[1]) swap(x[0],x[1]);
    if(x[1]>x[2]) swap(x[1],x[2]);
    if(x[0]>x[1]) swap(x[0],x[1]);
    return (((long long)x[0])*n + x[1])*n + x[2];
}

static int askQuery(int i,int j,int k){
    // returns response id
    int x[3]={i,j,k};
    if(x[0]>x[1]) swap(x[0],x[1]);
    if(x[1]>x[2]) swap(x[1],x[2]);
    if(x[0]>x[1]) swap(x[0],x[1]);
    long long key = (((long long)x[0])*n + x[1])*n + x[2];
    auto it = qcache.find(key);
    if(it!=qcache.end()) return idOfResp[it->second];
    cout << "? " << x[0]+1 << ' ' << x[1]+1 << ' ' << x[2]+1 << '\n' << flush;
    int r;
    if(!(cin>>r)) exit(0);
    queryCount++;
    qcache[key]=r;
    return idOfResp[r];
}

static void initTables(){
    idOfResp.assign(2000,-1);
    set<int> vals;
    for(int a=1;a<=4;a++)for(int b=1;b<=4;b++)for(int c=1;c<=4;c++) vals.insert(triArea(a,b,c));
    for(int v: vals){ idOfResp[v]= (int)respVal.size(); respVal.push_back(v); }
    for(int a=0;a<4;a++)for(int b=0;b<4;b++)for(int c=0;c<4;c++){
        int v=triArea(a+1,b+1,c+1);
        int id=idOfResp[v];
        fcode_[a][b][c]=id;
        allowedMap[v].push_back({a,b,c});
    }
    for(auto &[v,vec]: allowedMap){
        int id=idOfResp[v];
        allowedList[id]=vec;
    }
    for(int a=0;a<4;a++)for(int b=0;b<4;b++){
        set<int> s;
        for(int c=0;c<4;c++) s.insert(fcode_[a][b][c]);
        isS[a][b] = (s.size()==4);
    }
    memset(decodeVal,0,sizeof(decodeVal));
    for(int u=1;u<=4;u++)for(int v=1;v<=4;v++){
        if(!isS[u-1][v-1]) continue;
        for(int w=1;w<=4;w++){
            int id=fcode_[u-1][v-1][w-1];
            decodeVal[u][v][id]=w;
        }
    }
    // pair query tables for one anchor value a
    for(int a=1;a<=4;a++){
        for(int rid=0;rid<(int)respVal.size();rid++) allowedPairs[a][rid].clear();
        for(int x=1;x<=4;x++)for(int y=x;y<=4;y++){
            int id=fcode_[x-1][y-1][a-1];
            allowedPairs[a][id].push_back({x,y});
        }
    }
    memset(pairTypeId,0,sizeof(pairTypeId));
    for(int t=0;t<6;t++){ auto [x,y]=pairTypes[t]; pairTypeId[x][y]=pairTypeId[y][x]=t+1; }
    memset(compat,0,sizeof(compat));
    memset(decodeBits,-1,sizeof(decodeBits));
    for(int t1=0;t1<6;t1++)for(int t2=0;t2<6;t2++)for(int a=1;a<=4;a++){
        int x1=pairTypes[t1].first,y1=pairTypes[t1].second;
        int x2=pairTypes[t2].first,y2=pairTypes[t2].second;
        int seen[13]; fill(seen,seen+13,-1);
        bool ok=true;
        for(int b1=0;b1<2;b1++)for(int b2=0;b2<2;b2++){
            int v1=b1?y1:x1;
            int v2=b2?y2:x2;
            int id=fcode_[v1-1][v2-1][a-1];
            int bc=b1*2+b2;
            if(seen[id]!=-1){ ok=false; }
            else seen[id]=bc;
        }
        if(ok){
            compat[t1][t2][a]=true;
            for(int rid=0;rid<(int)respVal.size();rid++) if(seen[rid]!=-1) decodeBits[t1][t2][a][rid]=seen[rid];
        }
    }
}

struct QueryDef {
    int gp[3];
    int pp[3]; // >=0 active pos, -1 means fixed value 1 (code 0)
};

struct LocalSolver {
    vector<int> act;
    vector<uint32_t> cand;
    vector<int> lastCommon; // -1 or code

    LocalSolver(){ cand.push_back(0); }

    int K() const { return (int)act.size(); }

    void addBlock(const int ids[3], int respId){
        int oldK=K();
        act.push_back(ids[0]); act.push_back(ids[1]); act.push_back(ids[2]);
        const auto &lst = allowedList[respId];
        vector<uint32_t> nc;
        nc.reserve(cand.size()*lst.size());
        for(uint32_t c: cand){
            for(auto &t: lst){
                uint32_t code = c | (((uint32_t)t[0] | ((uint32_t)t[1]<<2) | ((uint32_t)t[2]<<4)) << (2*oldK));
                nc.push_back(code);
            }
        }
        cand.swap(nc);
    }

    void addSingle(int id){
        int oldK=K();
        act.push_back(id);
        vector<uint32_t> nc;
        nc.reserve(cand.size()*4);
        for(uint32_t c: cand){
            for(int v=0;v<4;v++){
                uint32_t code = c | ((uint32_t)v << (2*oldK));
                nc.push_back(code);
            }
        }
        cand.swap(nc);
    }

    // compute common values across all candidates; returns vector codes or -1
    void computeCommon(){
        int k=K();
        lastCommon.assign(k, -2);
        if(cand.empty()) return;
        uint32_t c0=cand[0];
        for(int i=0;i<k;i++) lastCommon[i]=(c0>>(2*i))&3;
        for(size_t idx=1; idx<cand.size(); ++idx){
            uint32_t c=cand[idx];
            for(int i=0;i<k;i++){
                if(lastCommon[i]!=-1){
                    int v=(c>>(2*i))&3;
                    if(v!=lastCommon[i]) lastCommon[i]=-1;
                }
            }
        }
    }

    bool findCommonS(int &oi,int &oj){
        computeCommon();
        int k=K();
        for(int i=0;i<k;i++){
            if(lastCommon[i]<0) continue;
            for(int j=i+1;j<k;j++){
                if(lastCommon[j]<0) continue;
                if(isS[lastCommon[i]][lastCommon[j]]){
                    oi=i; oj=j; return true;
                }
            }
        }
        return false;
    }

    // select and apply one query; returns false if no split
    bool doOneQuery(const vector<int>& knownOnes){
        int N=cand.size();
        if(N<=1) return false;
        int k=K();
        vector<QueryDef> qs;
        // active triples
        for(int i=0;i<k;i++)for(int j=i+1;j<k;j++)for(int l=j+1;l<k;l++){
            QueryDef q; q.pp[0]=i; q.pp[1]=j; q.pp[2]=l;
            q.gp[0]=act[i]; q.gp[1]=act[j]; q.gp[2]=act[l];
            qs.push_back(q);
        }
        int ko=knownOnes.size();
        if(ko>=1){
            int fg=knownOnes[0];
            for(int i=0;i<k;i++)for(int j=i+1;j<k;j++){
                QueryDef q; q.pp[0]=-1; q.pp[1]=i; q.pp[2]=j;
                q.gp[0]=fg; q.gp[1]=act[i]; q.gp[2]=act[j];
                qs.push_back(q);
            }
        }
        if(ko>=2){
            int fg0=knownOnes[0], fg1=knownOnes[1];
            for(int i=0;i<k;i++){
                QueryDef q; q.pp[0]=-1; q.pp[1]=-1; q.pp[2]=i;
                q.gp[0]=fg0; q.gp[1]=fg1; q.gp[2]=act[i];
                qs.push_back(q);
            }
        }
        int bestQ=-1;
        int bestMax=N+1;
        long long bestSum=-1;
        for(int qi=0; qi<(int)qs.size(); qi++){
            const QueryDef &q=qs[qi];
            int cnt[13]={0};
            int p0=q.pp[0],p1=q.pp[1],p2=q.pp[2];
            if(p0>=0 && p1>=0 && p2>=0){
                int s0=2*p0,s1=2*p1,s2=2*p2;
                for(uint32_t c: cand){
                    int a=(c>>s0)&3, b=(c>>s1)&3, d=(c>>s2)&3;
                    cnt[fcode_[a][b][d]]++;
                }
            } else if(p0<0 && p1>=0 && p2>=0){
                int s1=2*p1,s2=2*p2;
                for(uint32_t c: cand){
                    int b=(c>>s1)&3, d=(c>>s2)&3;
                    cnt[fcode_[0][b][d]]++;
                }
            } else {
                int s2=2*p2;
                for(uint32_t c: cand){
                    int d=(c>>s2)&3;
                    cnt[fcode_[0][0][d]]++;
                }
            }
            int mx=0; long long sm=0; int groups=0;
            for(int r=0;r<13;r++) if(cnt[r]){
                groups++;
                if(cnt[r]>mx) mx=cnt[r];
                sm += 1LL*cnt[r]*cnt[r];
            }
            if(groups<=1) continue;
            if(mx<bestMax || (mx==bestMax && sm<bestSum)){
                bestMax=mx; bestSum=sm; bestQ=qi;
            }
        }
        if(bestQ<0) return false;
        const QueryDef &q=qs[bestQ];
        int actual = askQuery(q.gp[0],q.gp[1],q.gp[2]);
        // filter cand
        int p0=q.pp[0],p1=q.pp[1],p2=q.pp[2];
        size_t w=0;
        if(p0>=0 && p1>=0 && p2>=0){
            int s0=2*p0,s1=2*p1,s2=2*p2;
            for(uint32_t c: cand){
                int a=(c>>s0)&3,b=(c>>s1)&3,d=(c>>s2)&3;
                if(fcode_[a][b][d]==actual) cand[w++]=c;
            }
        } else if(p0<0 && p1>=0 && p2>=0){
            int s1=2*p1,s2=2*p2;
            for(uint32_t c: cand){
                int b=(c>>s1)&3,d=(c>>s2)&3;
                if(fcode_[0][b][d]==actual) cand[w++]=c;
            }
        } else {
            int s2=2*p2;
            for(uint32_t c: cand){
                int d=(c>>s2)&3;
                if(fcode_[0][0][d]==actual) cand[w++]=c;
            }
        }
        cand.resize(w);
        return true;
    }

    // returns true if common S found; false if no split (complete class, no S)
    bool runAnchorSearch(const vector<int>& knownOnes, int &oi, int &oj){
        while(true){
            if(findCommonS(oi,oj)) return true;
            if(!doOneQuery(knownOnes)) return false;
        }
    }

    bool allAmbiguous() {
        // returns true if every candidate is ambiguous; if N==1 unique, sets onlyVals? handled outside
        int k=K();
        for(uint32_t c: cand){
            int cnt=0;
            int a=-1,b=-1,d=-1;
            for(int i=0;i<k;i++){
                int v=(c>>(2*i))&3;
                if(v>0){
                    if(cnt==0)a=v; else if(cnt==1)b=v; else if(cnt==2)d=v;
                    cnt++;
                }
            }
            bool amb=false;
            if(cnt==1) amb=true;
            else if(cnt==2) amb = (a!=b);
            else if(cnt==3){
                int x=a,y=b,z=d;
                if(x>y) swap(x,y);
                if(y>z) swap(y,z);
                if(x>y) swap(x,y);
                amb = (x==1 && y==2 && z==3);
            } else amb=false;
            if(!amb) return false;
        }
        return true;
    }

    bool isCurrentUniqueVector(vector<int>& valsOut){
        if(cand.size()!=1) return false;
        uint32_t c=cand[0];
        int k=K();
        valsOut.resize(k);
        int cnt=0,a=-1,b=-1,d=-1;
        for(int i=0;i<k;i++){
            int v=(c>>(2*i))&3;
            valsOut[i]=v+1;
            if(v>0){
                if(cnt==0)a=v; else if(cnt==1)b=v; else if(cnt==2)d=v;
                cnt++;
            }
        }
        bool amb=false;
        if(cnt==1) amb=true;
        else if(cnt==2) amb=(a!=b);
        else if(cnt==3){
            int x=a,y=b,z=d;
            if(x>y)swap(x,y); if(y>z)swap(y,z); if(x>y)swap(x,y);
            amb=(x==1&&y==2&&z==3);
        } else amb=false;
        return !amb;
    }
};

static bool ambiguousVector(const vector<int>& val){
    int cnt=0; int v[3]{0,0,0};
    for(int x: val) if(x>1){
        if(cnt<3) v[cnt]=x;
        cnt++;
    }
    if(cnt==1) return true;
    if(cnt==2) return v[0]!=v[1];
    if(cnt==3){
        int x=v[0],y=v[1],z=v[2];
        if(x>y)swap(x,y); if(y>z)swap(y,z); if(x>y)swap(x,y);
        return x==2&&y==3&&z==4;
    }
    return false;
}

int main(){
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    initTables();
    if(!(cin>>n)) return 0;

    if(n==3){
        int id=askQuery(0,1,2);
        int r=respVal[id];
        if(r==3) cout<<"! 1 1 1\n"<<flush;
        else if(r==48) cout<<"! 2 2 2\n"<<flush;
        else if(r==243) cout<<"! 3 3 3\n"<<flush;
        else if(r==768) cout<<"! 4 4 4\n"<<flush;
        else cout<<"! -1\n"<<flush;
        return 0;
    }
    if(n==4){
        vector<array<int,3>> trips={{0,1,2},{0,1,3},{0,2,3},{1,2,3}};
        int ridAll[256][4];
        map<int,int> sigCnt;
        for(int m=0;m<256;m++){
            int x=m; int v[4];
            for(int i=0;i<4;i++){ v[i]=(x&3)+1; x>>=2; }
            int sig=0;
            for(int ti=0;ti<4;ti++){
                auto t=trips[ti];
                int id=fcode_[v[t[0]]-1][v[t[1]]-1][v[t[2]]-1];
                ridAll[m][ti]=id;
                sig=sig*13+id;
            }
            sigCnt[sig]++;
        }
        int label[256];
        for(int m=0;m<256;m++){
            int x=m; int v[4];
            for(int i=0;i<4;i++){ v[i]=(x&3)+1; x>>=2; }
            int sig=0;
            for(int ti=0;ti<4;ti++){
                auto t=trips[ti];
                int id=fcode_[v[t[0]]-1][v[t[1]]-1][v[t[2]]-1];
                sig=sig*13+id;
            }
            label[m]=(sigCnt[sig]==1)?m:-1;
        }
        vector<int> cands(256);
        iota(cands.begin(),cands.end(),0);
        for(int ti=0;ti<4;ti++){
            auto t=trips[ti];
            int id=askQuery(t[0],t[1],t[2]);
            size_t w=0;
            for(int m: cands) if(ridAll[m][ti]==id) cands[w++]=m;
            cands.resize(w);
            bool same=true;
            int lb=label[cands[0]];
            for(int m: cands) if(label[m]!=lb){ same=false; break; }
            if(same){
                if(lb==-1) cout<<"! -1\n"<<flush;
                else {
                    int x=lb; int v[4];
                    for(int i=0;i<4;i++){ v[i]=(x&3)+1; x>>=2; }
                    cout<<"!";
                    for(int i=0;i<4;i++) cout<<' '<<v[i];
                    cout<<'\n'<<flush;
                }
                return 0;
            }
        }
        cout<<"! -1\n"<<flush;
        return 0;
    }

    vector<int> val(n,0);
    vector<int> knownOnes;
    struct PBlock { int ids[3]; int resp; };
    vector<PBlock> processed;
    LocalSolver ls;
    int m=n/3, rem=n%3;

    auto resolveBlockWithAnchors = [&](int ids[3], int rid, int pa,int pb,int ua,int ub){
        const auto &lst=allowedList[rid];
        while(true){
            vector<array<int,3>> cs;
            for(auto &t: lst){
                bool ok=true;
                for(int p=0;p<3;p++){
                    if(val[ids[p]]!=0 && t[p]!=val[ids[p]]-1){ ok=false; break; }
                }
                if(ok) cs.push_back(t);
            }
            if(cs.empty()) break;
            bool assigned=false;
            for(int p=0;p<3;p++){
                if(val[ids[p]]==0){
                    int first=cs[0][p];
                    bool same=true;
                    for(auto &t: cs) if(t[p]!=first){ same=false; break; }
                    if(same){ val[ids[p]]=first+1; assigned=true; }
                }
            }
            if(assigned) continue;
            bool did=false;
            for(int p=0;p<3;p++){
                if(val[ids[p]]==0){
                    int rid2=askQuery(pa,pb,ids[p]);
                    int vv=decodeVal[ua][ub][rid2];
                    val[ids[p]]=vv;
                    did=true;
                    break;
                }
            }
            if(!did) break;
        }
    };

    auto recoverWithAnchors = [&](int pa,int pb,int ua,int ub){
        val[pa]=ua; val[pb]=ub;
        // apply common values from ls.cand
        if(!ls.cand.empty()){
            ls.computeCommon();
            for(int i=0;i<(int)ls.act.size();i++){
                if(ls.lastCommon[i]>=0) val[ls.act[i]]=ls.lastCommon[i]+1;
            }
        }
        // resolve processed blocks
        for(auto &b: processed){
            int ids[3]={b.ids[0],b.ids[1],b.ids[2]};
            bool allKnown=true;
            for(int p=0;p<3;p++) if(val[ids[p]]==0) allKnown=false;
            if(allKnown) continue;
            resolveBlockWithAnchors(ids,b.resp,pa,pb,ua,ub);
        }
        // remaining unknown indices
        vector<int> remIdx;
        remIdx.reserve(n);
        for(int i=0;i<n;i++) if(val[i]==0) remIdx.push_back(i);
        // representative known index for each value
        int repIdx[5]={0,0,0,0,0};
        repIdx[ua]=pa; repIdx[ub]=pb;
        auto updateRep = [&](int idx, int v){
            if(v>=1 && v<=4 && repIdx[v]==0) repIdx[v]=idx;
        };
        for(int i=0;i<n;i++) if(val[i]>0) updateRep(i,val[i]);
        size_t pos=0;
        // Triple grouping: stay while all-equal responses dominate, else switch
        long long tripleNet=0;
        int allEqCount=0;
        while(pos+2 < remIdx.size()){
            int ids[3]={remIdx[pos],remIdx[pos+1],remIdx[pos+2]};
            long long qBefore=queryCount;
            int rid2=askQuery(ids[0],ids[1],ids[2]);
            int r2=respVal[rid2];
            bool allEq = (r2==3 || r2==48 || r2==243 || r2==768);
            if(allEq){
                int vv=(r2==3?1:(r2==48?2:(r2==243?3:4)));
                val[ids[0]]=val[ids[1]]=val[ids[2]]=vv;
                updateRep(ids[0],vv); updateRep(ids[1],vv); updateRep(ids[2],vv);
                allEqCount++;
            } else {
                resolveBlockWithAnchors(ids,rid2,pa,pb,ua,ub);
                for(int p2=0;p2<3;p2++) updateRep(ids[p2],val[ids[p2]]);
            }
            long long blockCost=queryCount-qBefore;
            tripleNet += 3 - blockCost;
            pos+=3;
            if(!allEq){
                if(!(allEqCount>=3 && tripleNet>0)) break;
            }
        }
        // Pair-batching mode for the rest
        struct Pending { int i,j,x,y; };
        vector<Pending> queues[6];
        int prefA[4]={3,2,4,1};
        auto chooseAnchorVal = [&]()->int{
            for(int z=0;z<4;z++){
                int a=prefA[z];
                if(repIdx[a]!=0) return a;
            }
            return 0;
        };
        auto addPending = [&](Pending cur){
            int t=pairTypeId[cur.x][cur.y]-1;
            bool matched=false;
            // try to match with another pending pair
            for(int t2=0;t2<6 && !matched;t2++){
                if(queues[t2].empty()) continue;
                // find available anchor value a compatible
                int useA=0;
                for(int z=0;z<4;z++){
                    int a=prefA[z];
                    if(repIdx[a]==0) continue;
                    if(compat[t][t2][a]){ useA=a; break; }
                }
                if(!useA) continue;
                Pending other=queues[t2].back();
                queues[t2].pop_back();
                int rid2=askQuery(repIdx[useA], cur.i, other.i);
                int bc=decodeBits[t][t2][useA][rid2];
                // bc should be >=0
                int b1=bc/2, b2=bc%2;
                if(b1==0){ val[cur.i]=cur.x; val[cur.j]=cur.y; }
                else { val[cur.i]=cur.y; val[cur.j]=cur.x; }
                if(b2==0){ val[other.i]=other.x; val[other.j]=other.y; }
                else { val[other.i]=other.y; val[other.j]=other.x; }
                updateRep(cur.i,val[cur.i]); updateRep(cur.j,val[cur.j]);
                updateRep(other.i,val[other.i]); updateRep(other.j,val[other.j]);
                matched=true;
            }
            if(!matched){
                queues[t].push_back(cur);
            }
        };
        auto resolvePairAmbiguousFull = [&](int i,int j,int aVal,int rid2){
            const auto &plist=allowedPairs[aVal][rid2];
            int ridi=askQuery(pa,pb,i);
            int vi=decodeVal[ua][ub][ridi];
            int vj=-1; bool multi=false;
            for(auto &pr: plist){
                int cand=-1;
                if(pr.first==vi) cand=pr.second;
                else if(pr.second==vi) cand=pr.first;
                else continue;
                if(vj==-1) vj=cand;
                else if(vj!=cand) multi=true;
            }
            if(!multi && vj!=-1){
                val[i]=vi; val[j]=vj;
                updateRep(i,vi); updateRep(j,vj);
            } else {
                int ridj=askQuery(pa,pb,j);
                int vj2=decodeVal[ua][ub][ridj];
                val[i]=vi; val[j]=vj2;
                updateRep(i,vi); updateRep(j,vj2);
            }
        };
        size_t pairStartPos=pos;
        long long pairStartQ=queryCount;
        bool pairSwitched=false;
        auto pendingTotal=[&](){
            int c=0; for(int t=0;t<6;t++) c+=(int)queues[t].size(); return c;
        };
        auto resolveAllPending=[&](){
            for(int t=0;t<6;t++){
                while(!queues[t].empty()){
                    Pending cur=queues[t].back(); queues[t].pop_back();
                    int ridi=askQuery(pa,pb,cur.i);
                    int vi=decodeVal[ua][ub][ridi];
                    val[cur.i]=vi;
                    val[cur.j]=(vi==cur.x?cur.y:cur.x);
                    updateRep(cur.i,vi); updateRep(cur.j,val[cur.j]);
                }
            }
        };
        while(pos+1 < remIdx.size()){
            long long processed=(long long)(pos-pairStartPos);
            long long cost=queryCount-pairStartQ;
            long long netProj=processed-(cost+pendingTotal());
            if(processed>0 && netProj < -3){
                pairSwitched=true;
                break;
            }
            int i=remIdx[pos], j=remIdx[pos+1];
            pos+=2;
            int aVal=chooseAnchorVal();
            int aidx=repIdx[aVal];
            int rid2=askQuery(aidx,i,j);
            const auto &plist=allowedPairs[aVal][rid2];
            if(plist.size()==1){
                int x=plist[0].first, y=plist[0].second;
                if(x==y){
                    val[i]=val[j]=x;
                    updateRep(i,x); updateRep(j,x);
                } else {
                    addPending({i,j,x,y});
                }
            } else {
                resolvePairAmbiguousFull(i,j,aVal,rid2);
            }
        }
        if(pairSwitched){
            resolveAllPending();
            for(;pos<remIdx.size();pos++){
                int i=remIdx[pos];
                int rid2=askQuery(pa,pb,i);
                int vi=decodeVal[ua][ub][rid2];
                val[i]=vi; updateRep(i,vi);
            }
        } else {
            if(pos < remIdx.size()){
                int i=remIdx[pos];
                int rid2=askQuery(pa,pb,i);
                int vi=decodeVal[ua][ub][rid2];
                val[i]=vi; updateRep(i,vi);
            }
            resolveAllPending();
        }
        if(ambiguousVector(val)){
            cout<<"! -1\n"<<flush;
        } else {
            cout<<"!";
            for(int i=0;i<n;i++) cout<<' '<<val[i];
            cout<<'\n'<<flush;
        }
    };

    auto anchorModeSolve = [&](bool allowAddExtras, int extraStart){
        // active already set. Try find common S.
        int oi=-1,oj=-1;
        if(ls.runAnchorSearch(knownOnes,oi,oj)){
            int pa=ls.act[oi], pb=ls.act[oj];
            ls.computeCommon();
            int ua=ls.lastCommon[oi]+1, ub=ls.lastCommon[oj]+1;
            recoverWithAnchors(pa,pb,ua,ub);
            return true;
        }
        if(allowAddExtras){
            // add extra unknown indices until common S found
            int idx=extraStart;
            while(idx<n){
                if(val[idx]==0){
                    // check if already active? extra indices not in act by construction but guard
                    bool inAct=false;
                    for(int a: ls.act) if(a==idx) inAct=true;
                    if(!inAct){
                        ls.addSingle(idx);
                        if(ls.runAnchorSearch(knownOnes,oi,oj)){
                            int pa=ls.act[oi], pb=ls.act[oj];
                            ls.computeCommon();
                            int ua=ls.lastCommon[oi]+1, ub=ls.lastCommon[oj]+1;
                            recoverWithAnchors(pa,pb,ua,ub);
                            return true;
                        }
                    }
                }
                idx++;
            }
            // try existing known ones? runAnchorSearch already uses them.
            // If still not found, try adding all remaining indices (safety)
            for(int i=0;i<n;i++){
                if(val[i]!=0) continue;
                bool inAct=false;
                for(int a: ls.act) if(a==i) inAct=true;
                if(inAct) continue;
                ls.addSingle(i);
                if(ls.runAnchorSearch(knownOnes,oi,oj)){
                    int pa=ls.act[oi], pb=ls.act[oj];
                    ls.computeCommon();
                    int ua=ls.lastCommon[oi]+1, ub=ls.lastCommon[oj]+1;
                    recoverWithAnchors(pa,pb,ua,ub);
                    return true;
                }
            }
            return false;
        }
        return false;
    };

    bool finished=false;
    for(int b=0;b<m && !finished;b++){
        int ids[3]={3*b,3*b+1,3*b+2};
        int rid=askQuery(ids[0],ids[1],ids[2]);
        int r=respVal[rid];
        processed.push_back({{ids[0],ids[1],ids[2]},rid});
        if(r==3){
            for(int p=0;p<3;p++){ val[ids[p]]=1; knownOnes.push_back(ids[p]); }
            continue;
        }
        if(r!=135 && r>0){
            // witness W'
            ls.addBlock(ids,rid);
            bool done=anchorModeSolve(true, 0);
            if(done){ finished=true; break; }
            // should not happen
            finished=true;
            break;
        }
        // r==0 or r==135
        ls.addBlock(ids,rid);
        int oi,oj;
        if(ls.runAnchorSearch(knownOnes,oi,oj)){
            int pa=ls.act[oi], pb=ls.act[oj];
            ls.computeCommon();
            int ua=ls.lastCommon[oi]+1, ub=ls.lastCommon[oj]+1;
            recoverWithAnchors(pa,pb,ua,ub);
            finished=true;
            break;
        }
        // no S yet; continue scanning if restriction remains ambiguous
    }
    if(finished) return 0;

    // Scanned all full blocks without witness/anchor.
    if(ls.act.empty()){
        // all full blocks were 111
        if(rem==0){
            cout<<"!";
            for(int i=0;i<n;i++) cout<<" 1";
            cout<<'\n'<<flush;
        } else if(rem==1){
            int x=3*m;
            int rid=askQuery(knownOnes[0],knownOnes[1],x);
            if(respVal[rid]==3){
                cout<<"!";
                for(int i=0;i<n;i++) cout<<" 1";
                cout<<'\n'<<flush;
            } else {
                cout<<"! -1\n"<<flush;
            }
        } else { // rem==2
            int x=3*m,y=3*m+1;
            int rid=askQuery(knownOnes[0],x,y);
            int r=respVal[rid];
            if(r==3){
                cout<<"!";
                for(int i=0;i<n;i++) cout<<" 1";
                cout<<'\n'<<flush;
            } else if(r==15 || r==35 || r==63){
                int v = (r==15?2:(r==35?3:4));
                cout<<"!";
                for(int i=0;i<n;i++){
                    if(i==x||i==y) cout<<' '<<v;
                    else cout<<" 1";
                }
                cout<<'\n'<<flush;
            } else {
                cout<<"! -1\n"<<flush;
            }
        }
        return 0;
    }

    // include leftover indices in active universe
    int leftStart=3*m;
    for(int i=leftStart;i<n;i++){
        ls.addSingle(i);
    }

    // classification mode
    while(true){
        // check N==1
        if(ls.cand.size()==1){
            vector<int> av;
            if(ls.isCurrentUniqueVector(av)){
                vector<int> ans(n,1);
                for(int i=0;i<(int)ls.act.size();i++) ans[ls.act[i]]=av[i];
                // could still be ambiguous if? isCurrentUniqueVector already not amb
                cout<<"!";
                for(int i=0;i<n;i++) cout<<' '<<ans[i];
                cout<<'\n'<<flush;
                return 0;
            } else {
                cout<<"! -1\n"<<flush;
                return 0;
            }
        }
        if(ls.allAmbiguous()){
            cout<<"! -1\n"<<flush;
            return 0;
        }
        int oi,oj;
        if(ls.findCommonS(oi,oj)){
            int pa=ls.act[oi], pb=ls.act[oj];
            ls.computeCommon();
            int ua=ls.lastCommon[oi]+1, ub=ls.lastCommon[oj]+1;
            recoverWithAnchors(pa,pb,ua,ub);
            return 0;
        }
        if(!ls.doOneQuery(knownOnes)){
            // fallback: no split left; should be complete class
            // if all ambiguous caught; otherwise if unique singleton caught
            cout<<"! -1\n"<<flush;
            return 0;
        }
    }
}

#include <bits/stdc++.h>
#include <unistd.h>
using namespace std;

// ---------- fast interactive I/O ----------
static char ibuf[1<<16];
static int ipos=0, ilen=0;
static inline int readByte(){
    if (ipos>=ilen){
        ssize_t r = read(0, ibuf, sizeof(ibuf));
        if (r<=0) exit(0);
        ilen=(int)r; ipos=0;
    }
    return ibuf[ipos++];
}
static inline int nextInt(){
    int c;
    do { c=readByte(); } while (c<=32 && c!='-' );
    int sign=1;
    if (c=='-'){ sign=-1; c=readByte(); }
    int x=0;
    while (c>32){ x=x*10+(c-'0'); c=readByte(); }
    return x*sign;
}
static inline void writeStr(const char* s, int len){
    int off=0;
    while(off<len){
        ssize_t w = write(1, s+off, len-off);
        if (w<=0) exit(0);
        off += (int)w;
    }
}
static inline void sendQuery(int d){
    char buf[32];
    int p=0;
    buf[p++]='?'; buf[p++]=' ';
    char tmp[12]; int tl=0;
    if (d==0) tmp[tl++]='0'; else { while(d>0){ tmp[tl++]=char('0'+d%10); d/=10; } }
    while(tl>0) buf[p++]=tmp[--tl];
    buf[p++]='\n';
    writeStr(buf,p);
}

struct HistEnt {
    int v, u;
    bool res;
    int D;
    vector<int> Hset; // sorted vertex labels of known present non-neighbors (only meaningful if res)
};

int n;
vector<HistEnt> hist;
vector<int> posOf; // vertex label -> hist index
vector<int> posInPEarr;

// ---------- Fenwick for present counts ----------
struct Fenwick {
    int n; vector<int> bit;
    Fenwick(){}
    Fenwick(int n):n(n),bit(n+1,0){}
    void init(int n_){n=n_;bit.assign(n+1,0);}
    void add(int i,int val){ for(;i<=n;i+=i&-i) bit[i]+=val; }
    int sum(int i){ int s=0; for(;i>0;i-=i&-i) s+=bit[i]; return s; }
};

// ---------- interactive query ----------
int curPresent = 0;
pair<int,int> queryH(int t) {
    int d = curPresent - 1 - t;
    if (d < 0) d = 0;
    sendQuery(d);
    int v = nextInt();
    int u = nextInt();
    if (v==0 && u==0) return {0,0};
    return {v,u};
}

// ---------- generic path cover for complement of sparse graph ----------
struct DSULocal {
    vector<int> p;
    DSULocal(int n):p(n){ iota(p.begin(),p.end(),0); }
    int find(int x){ while(p[x]!=x){p[x]=p[p[x]]; x=p[x];} return x; }
    void unite(int a,int b){ a=find(a); b=find(b); if(a!=b) p[a]=b; }
};

static inline uint64_t ekey(int a,int b){ if(a>b) swap(a,b); return ((uint64_t)a<<32) | (uint32_t)b; }

// hadj: for each vertex, list of H-neighbors (complement edges) within subset (indices labels)
vector<vector<int>> buildPathCover(const vector<int>& verts, const vector<vector<int>>& hadj) {
    if (verts.empty()) return {};
    int N = n;
    // degree in H within subset
    vector<int> degH(N+1,0);
    for (int v : verts) degH[v] = (int)hadj[v].size();
    vector<int> order = verts;
    sort(order.begin(), order.end(), [&](int a,int b){
        if (degH[a]!=degH[b]) return degH[a] > degH[b];
        return a < b;
    });

    vector<int> pathDeg(N+1,0), nb1(N+1,0), nb2(N+1,0);
    vector<char> inPath(N+1,0);
    unordered_set<uint64_t> edgeSlotSet; // current path edges
    edgeSlotSet.reserve((size_t)order.size()*2+16);
    set<int> endSlots;

    auto addEdge = [&](int a,int b){
        // assumes both inPath, pathDeg<=1 for the slot endpoints
        if (pathDeg[a]==0) nb1[a]=b; else nb2[a]=b;
        if (pathDeg[b]==0) nb1[b]=a; else nb2[b]=a;
        pathDeg[a]++; pathDeg[b]++;
        edgeSlotSet.insert(ekey(a,b));
        if (inPath[a] && pathDeg[a]<=1) endSlots.insert(a); else endSlots.erase(a);
        if (inPath[b] && pathDeg[b]<=1) endSlots.insert(b); else endSlots.erase(b);
    };
    auto removeEdge = [&](int a,int b){
        // remove neighbor b from a and vice versa
        if (nb1[a]==b) { nb1[a]=nb2[a]; nb2[a]=0; }
        else if (nb2[a]==b) nb2[a]=0;
        if (nb1[b]==a) { nb1[b]=nb2[b]; nb2[b]=0; }
        else if (nb2[b]==a) nb2[b]=0;
        pathDeg[a]--; pathDeg[b]--;
        edgeSlotSet.erase(ekey(a,b));
        if (inPath[a] && pathDeg[a]<=1) endSlots.insert(a); else endSlots.erase(a);
        if (inPath[b] && pathDeg[b]<=1) endSlots.insert(b); else endSlots.erase(b);
    };

    vector<int> remEnd;
    vector<uint64_t> remEdge;

    for (int v : order) {
        inPath[v]=1; pathDeg[v]=0; nb1[v]=0; nb2[v]=0;
        remEnd.clear(); remEdge.clear();
        for (int w : hadj[v]) {
            if (!inPath[w] || w==v) continue;
            if (pathDeg[w]<=1 && endSlots.count(w)) {
                endSlots.erase(w);
                remEnd.push_back(w);
            }
            int nu[2] = {nb1[w], nb2[w]};
            for (int k=0;k<2;k++){
                int u = nu[k];
                if (u) {
                    uint64_t key = ekey(u,w);
                    if (edgeSlotSet.count(key)) {
                        edgeSlotSet.erase(key);
                        remEdge.push_back(key);
                    }
                }
            }
        }
        if (!endSlots.empty()) {
            int e = *endSlots.begin();
            addEdge(v,e);
        } else if (!edgeSlotSet.empty()) {
            uint64_t key = *edgeSlotSet.begin();
            int u = (int)(key>>32), w = (int)(key & 0xffffffffu);
            removeEdge(u,w);
            addEdge(u,v);
            addEdge(v,w);
        } else {
            // singleton
            if (pathDeg[v]<=1) endSlots.insert(v);
        }
        for (int w : remEnd) endSlots.insert(w);
        for (uint64_t key : remEdge) edgeSlotSet.insert(key);
    }

    // merge phase using DSU
    DSULocal dsu(N+1);
    for (uint64_t key : edgeSlotSet) {
        int u = (int)(key>>32), w = (int)(key & 0xffffffffu);
        dsu.unite(u,w);
    }
    remEnd.clear();
    while (!endSlots.empty()) {
        int x = *endSlots.begin();
        remEnd.clear();
        // temporarily remove H-neighbor endpoints
        for (int w : hadj[x]) {
            if (w!=x && endSlots.count(w)) {
                endSlots.erase(w);
                remEnd.push_back(w);
            }
        }
        // temporarily remove x
        endSlots.erase(x);
        int y = -1;
        for (auto it = endSlots.begin(); it != endSlots.end(); ++it) {
            if (dsu.find(*it) != dsu.find(x)) { y = *it; break; }
        }
        if (y != -1) {
            // connect
            addEdge(x,y);
            dsu.unite(x,y);
            for (int w : remEnd) endSlots.insert(w);
        } else {
            for (int w : remEnd) endSlots.insert(w);
            // permanently drop x as candidate endpoint (blocked)
        }
    }

    // extract paths
    vector<vector<int>> paths;
    vector<char> vis(N+1,0);
    // first start from vertices with pathDeg<=1
    vector<int> startCand;
    startCand.reserve(verts.size());
    for (int v : verts) if (pathDeg[v]<=1) startCand.push_back(v);
    for (int s : startCand) {
        if (vis[s]) continue;
        vector<int> p; int prev=0, cur=s;
        while (cur) {
            vis[cur]=1; p.push_back(cur);
            int nxt = (nb1[cur]!=prev) ? nb1[cur] : nb2[cur];
            prev=cur; cur=nxt;
        }
        paths.push_back(move(p));
    }
    // safety: any unvisited vertices (cycles shouldn't happen)
    for (int v : verts) if (!vis[v]) {
        vector<int> p; int prev=0, cur=v;
        while (cur && !vis[cur]) {
            vis[cur]=1; p.push_back(cur);
            int nxt = (nb1[cur]!=prev) ? nb1[cur] : nb2[cur];
            prev=cur; cur=nxt;
        }
        paths.push_back(move(p));
    }
    return paths;
}

// ---------- rotation repair to reduce number of paths ----------
// isH(u,v) = true if (u,v) is a non-edge (H-edge) inside the graph
template<class F>
bool isHEdgeF(F &isH, int u, int v) { return isH(u,v); }

template<class F>
vector<vector<int>> reducePaths(vector<vector<int>> paths, F isH) {
    // path vertices are labels
    // remove empty
    vector<vector<int>> ps;
    for (auto &p : paths) if (!p.empty()) ps.push_back(move(p));
    int guard = 0;
    while (ps.size() > 1) {
        bool done=false;
        // simple endpoint merges
        for (size_t i=0;i<ps.size() && !done;i++) {
            for (size_t j=i+1;j<ps.size() && !done;j++) {
                for (int ai=0; ai<2 && !done; ai++){
                    int xi = ai==0 ? ps[i].front() : ps[i].back();
                    for (int bj=0; bj<2 && !done; bj++){
                        int yj = bj==0 ? ps[j].front() : ps[j].back();
                        if (xi==yj) continue;
                        if (!isH(xi,yj)) {
                            // orient i so xi is last, j so yj is first
                            vector<int> A = ps[i];
                            if (ai==0) reverse(A.begin(), A.end()); // xi front -> reverse puts at back
                            vector<int> B = ps[j];
                            if (bj==1) reverse(B.begin(), B.end()); // yj back -> reverse puts at front
                            A.insert(A.end(), B.begin(), B.end());
                            ps[i]=move(A);
                            ps.erase(ps.begin()+j);
                            done=true;
                        }
                    }
                }
            }
        }
        if (done) continue;
        // rotations
        for (size_t i=0;i<ps.size() && !done;i++) {
            if (ps[i].size()<2) continue;
            vector<int> P = ps[i];
            int m = P.size();
            int a = P[m-1];
            for (size_t j=0;j<ps.size() && !done;j++) {
                if (j==i) continue;
                for (int bj=0; bj<2 && !done; bj++){
                    int y = bj==0 ? ps[j].front() : ps[j].back();
                    for (int t=0;t<m-1;t++){
                        if (isH(a, P[t])) continue;
                        int z = P[t+1];
                        if (z==y) continue;
                        if (isH(z,y)) continue;
                        vector<int> NP;
                        NP.reserve(m);
                        for (int k=0;k<=t;k++) NP.push_back(P[k]);
                        for (int k=m-1;k>=t+1;k--) NP.push_back(P[k]);
                        // now endpoints NP.front=P[0], NP.back()=z
                        vector<int> A = NP; // z at back
                        vector<int> B = ps[j];
                        if (bj==1) reverse(B.begin(), B.end()); // y at front
                        A.insert(A.end(), B.begin(), B.end());
                        ps[i]=move(A);
                        ps.erase(ps.begin()+j);
                        done=true;
                        break;
                    }
                }
            }
        }
        if (!done) break;
        if (++guard > 2000000) break;
    }
    return ps;
}

int main(){
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    n = nextInt();
    if (n<=0) return 0;
    hist.reserve(n);
    curPresent = n;
    long long e = n - 2;

    // Fenwick and present set
    Fenwick fw(n);
    for (int i=1;i<=n;i++) fw.add(i,1);
    set<int> presentLabels;
    for (int i=1;i<=n;i++) presentLabels.insert(i);

    struct PendingCycle {
        bool active=false;
        int idx=-1;
        int u0=0;
        vector<int> comp;
        vector<pair<int,int>> edges;
        void reset(){ active=false; idx=-1; u0=0; comp.clear(); edges.clear(); }
    } pending;

    auto finalizePending = [&](){
        if (!pending.active) return;
        // compute degrees in learned edges among comp
        unordered_map<int,int> dg;
        dg.reserve(pending.comp.size()*2+4);
        for (int x : pending.comp) dg[x]=0;
        for (auto [a,b] : pending.edges) {
            if (dg.count(a)) dg[a]++;
            if (dg.count(b)) dg[b]++;
        }
        int w = -1;
        for (int x : pending.comp) {
            if (x!=pending.u0 && dg[x]<=1) { w = x; break; }
        }
        if (w==-1) {
            // fallback: pick any other
            for (int x : pending.comp) if (x!=pending.u0) { w=x; break; }
        }
        hist[pending.idx].res = true;
        hist[pending.idx].Hset = {pending.u0, w};
        sort(hist[pending.idx].Hset.begin(), hist[pending.idx].Hset.end());
        pending.reset();
    };

    auto deleteHistAdd = [&](int v,int u,bool res,int D, vector<int> Hset){
        HistEnt he;
        he.v=v; he.u=u; he.res=res; he.D=D; he.Hset=move(Hset);
        if (res) sort(he.Hset.begin(), he.Hset.end());
        hist.push_back(move(he));
        presentLabels.erase(v);
        fw.add(v,-1);
        curPresent--;
        e -= D;
    };

    // Phase A: extract all global isolates (deg_H=0)
    while (curPresent>0) {
        auto [v,u] = queryH(0);
        if (v==0) break;
        deleteHistAdd(v, 0, true, 0, {});
    }

    // Main loop
    int lb = (curPresent>0 ? 1 : 0); // lower bound on current minimum degree in H
    while (curPresent>0) {
        if (curPresent==1) {
            // No need to query the only remaining vertex: no present non-neighbors.
            int v = *presentLabels.begin();
            deleteHistAdd(v, 0, true, 0, {});
            if (pending.active) pending.comp.push_back(v);
            break;
        }
        if (!pending.active) {
            if (e == 0) {
                // Remaining vertices have no H-edges among themselves: all pairwise G-adjacent.
                vector<int> rem(presentLabels.begin(), presentLabels.end());
                for (int v : rem) deleteHistAdd(v, 0, true, 0, {});
                break;
            }
            long long kk = curPresent;
            if (e == kk*(kk-1)/2) {
                // Remaining induced H is a complete graph: all present non-neighbors known.
                vector<int> rem(presentLabels.begin(), presentLabels.end());
                int k = (int)rem.size();
                for (int j=0;j<k;j++){
                    int v=rem[j];
                    if (j==k-1) deleteHistAdd(v, 0, true, 0, {});
                    else {
                        vector<int> hs(rem.begin()+j+1, rem.end());
                        int u = hs[0];
                        deleteHistAdd(v, u, true, (int)hs.size(), move(hs));
                    }
                }
                break;
            }
        }
        if (lb <= 1) {
            auto [v,u] = queryH(1);
            if (v!=0) {
                int D = (u==0 ? 0 : 1);
                deleteHistAdd(v, u, true, D, (u==0 ? vector<int>{} : vector<int>{u}));
                if (pending.active) {
                    pending.comp.push_back(v);
                    if (u!=0) pending.edges.push_back({v,u});
                }
                lb = 0;
                continue;
            } else {
                if (lb < 2) lb = 2;
            }
        }
        // min degree >= max(2, lb)
        finalizePending();
        if (e == (long long)curPresent) {
            // 2-regular
            auto [v,u] = queryH(2);
            // D=2 exact
            int idx = (int)hist.size();
            deleteHistAdd(v, u, false, 2, {});
            pending.reset();
            pending.active=true; pending.idx=idx; pending.u0=u;
            lb = 1;
            continue;
        }
        // probe min degree
        int startT = max(2, lb);
        int foundT=-1, fv=0, fu=0;
        for (int t=startT;t<=curPresent-1;t++){
            auto [v,u] = queryH(t);
            if (v!=0) { foundT=t; fv=v; fu=u; break; }
        }
        if (foundT==-1){
            // should not happen; as fallback query min degree with d=0
            for (int t=curPresent;t>=0;t--){
                auto [v,u] = queryH(t);
                if (v!=0){ foundT=-1; fv=v; fu=u; break; }
            }
            // We cannot know D; but should not happen.
            if (fv==0) exit(0);
            // treat as ambiguous with D=2 guess? fallback unlikely
            deleteHistAdd(fv,fu,false,2,{});
            continue;
        }
        int D=foundT;
        int cntC = (fw.sum(n) - fw.sum(fu)) - (fv>fu ? 1 : 0);
        if (cntC == D-1) {
            // resolved by count: all present w>fu (w!=fv) are non-neighbors
            vector<int> hs;
            hs.reserve(D);
            hs.push_back(fu);
            auto it = presentLabels.upper_bound(fu);
            for (; it != presentLabels.end(); ++it) {
                if (*it != fv) hs.push_back(*it);
            }
            deleteHistAdd(fv, fu, true, D, move(hs));
        } else {
            deleteHistAdd(fv, fu, false, D, {});
        }
        lb = D - 1;
    }
    finalizePending();

    // ---------- build position map ----------
    posOf.assign(n+1, -1);
    for (int i=0;i<(int)hist.size();i++) posOf[hist[i].v] = i;
    // sanity fill? all vertices should be deleted
    // Build helper: H' edge lists
    // A=first ambiguous index
    int firstA = (int)hist.size();
    for (int i=0;i<(int)hist.size();i++) if (!hist[i].res) { firstA=i; break; }

    vector<int> inc; // mapping vertex -> present
    // oracle adjacency for debugging / rotations on resolved pairs:
    auto isHEdgeKnown = [&](int u,int v)->bool{
        int i=posOf[u], j=posOf[v];
        if (i>j){ swap(i,j); swap(u,v); }
        const auto &he=hist[i];
        if (he.res) return binary_search(he.Hset.begin(), he.Hset.end(), v);
        return false; // unknown pairs shouldn't be queried as H edge
    };

    auto oracleAdj = [&](int u,int v)->bool{ // certified G-edge
        int i=posOf[u], j=posOf[v];
        if (i>j){ swap(i,j); swap(u,v); }
        const auto &he=hist[i];
        if (he.res) return !binary_search(he.Hset.begin(), he.Hset.end(), v);
        return (he.u!=0 && v < he.u);
    };

    auto outputPath = [&](const vector<int>& path){
        string out;
        out.reserve(path.size()*7+4);
        out.push_back('!');
        char tmp[16];
        for (int x : path){
            out.push_back(' ');
            int tl=0; int y=x;
            if(y==0) tmp[tl++]='0'; else { while(y>0){ tmp[tl++]=char('0'+y%10); y/=10; } }
            while(tl>0) out.push_back(tmp[--tl]);
        }
        out.push_back('\n');
        writeStr(out.data(), (int)out.size());
    };

    if (firstA == (int)hist.size()) {
        // all resolved; H' = all actual H edges
        vector<vector<int>> hadj(n+1);
        for (int i=0;i<(int)hist.size();i++){
            if (!hist[i].res) continue;
            int v=hist[i].v;
            for (int w : hist[i].Hset){
                hadj[v].push_back(w);
                hadj[w].push_back(v);
            }
        }
        vector<int> allV;
        for (int i=0;i<n;i++) allV.push_back(hist[i].v);
        auto paths = buildPathCover(allV, hadj);
        if (paths.size()>1) paths = reducePaths(move(paths), [&](int a,int b){ return isHEdgeKnown(a,b); });
        if (paths.size()>1) {
            // fallback: shouldn't happen
        }
        vector<int> ans;
        for (auto &p : paths) for (int x : p) ans.push_back(x);
        outputPath(ans);
        return 0;
    }

    // E: indices [0, firstA)
    vector<int> E;
    for (int i=0;i<firstA;i++) E.push_back(hist[i].v);
    vector<vector<int>> hadjE(n+1);
    for (int i=0;i<firstA;i++){
        if (!hist[i].res) continue;
        int v=hist[i].v;
        for (int w : hist[i].Hset){
            int pw = posOf[w];
            if (pw>=0 && pw<firstA){
                hadjE[v].push_back(w);
                hadjE[w].push_back(v);
            }
        }
    }
    auto Epaths = buildPathCover(E, hadjE);
    if (Epaths.size()>1) Epaths = reducePaths(move(Epaths), [&](int a,int b){ return isHEdgeKnown(a,b); });
    // It must be one path (theorem), but if not, combine anyway by concatenating
    vector<int> PE;
    for (auto &p : Epaths) for (int x : p) PE.push_back(x);
    // if multiple paths remained (shouldn't), we still treat slots along concatenated invalid? assume 1

    // L: resolved vertices with index >= firstA
    vector<int> L;
    vector<char> isE(n+1,0);
    for (int x : E) isE[x]=1;
    for (int i=firstA;i<(int)hist.size();i++) if (hist[i].res) L.push_back(hist[i].v);
    vector<vector<int>> hadjL(n+1);
    for (int i=firstA;i<(int)hist.size();i++){
        if (!hist[i].res) continue;
        int v=hist[i].v;
        for (int w : hist[i].Hset){
            int pw=posOf[w];
            if (pw>=firstA && hist[pw].res){
                hadjL[v].push_back(w);
                hadjL[w].push_back(v);
            }
        }
    }
    auto Lpaths = buildPathCover(L, hadjL);
    // Blocks: L paths + ambiguous singletons
    vector<vector<int>> blocks;
    for (auto &p : Lpaths) blocks.push_back(move(p));
    for (int i=firstA;i<(int)hist.size();i++) if (!hist[i].res) {
        blocks.push_back(vector<int>{hist[i].v});
    }
    int b = (int)blocks.size();
    int Ecount = (int)E.size();
    // If too many blocks, try reduce L paths via rotations
    if (b > Ecount+1) {
        // try to reduce Lpaths (only L paths can be reduced)
        int pL = (int)Lpaths.size();
        auto newL = reducePaths(Lpaths, [&](int a,int c){ return isHEdgeKnown(a,c); });
        // rebuild blocks (the moved vectors may be gone; rebuild)
        blocks.clear();
        for (auto &p : newL) blocks.push_back(p);
        for (int i=firstA;i<(int)hist.size();i++) if (!hist[i].res) blocks.push_back(vector<int>{hist[i].v});
        b=(int)blocks.size();
    }

    // Incompatibility lists between E vertices and non-E vertices
    // incompat[v] = sorted list of E vertices e with v in Hset[e]
    vector<vector<int>> incompat(n+1);
    for (int i=0;i<firstA;i++){
        if (!hist[i].res) continue;
        int e0=hist[i].v;
        for (int w : hist[i].Hset){
            int pw=posOf[w];
            if (pw>=firstA) {
                incompat[w].push_back(e0);
            }
        }
    }
    for (int v=1;v<=n;v++) if (!incompat[v].empty()) sort(incompat[v].begin(), incompat[v].end());

    posInPEarr.assign(n+1,-1);
    for (int i=0;i<Ecount;i++) posInPEarr[PE[i]]=i;

    auto compat = [&](int e0, int v)->bool{
        // e0 in E, v non-E ; compatible if not in incompat[v]
        const auto &vec = incompat[v];
        if (vec.empty()) return true;
        return !binary_search(vec.begin(), vec.end(), e0);
    };

    auto slotCheck = [&](int s, const vector<int>& B)->int{
        int x=B.front(), y=B.back();
        if (s==0){
            if (compat(PE[0], y)) return 0;
            if (compat(PE[0], x)) return 1;
            return -1;
        }
        if (s==Ecount){
            if (compat(PE[Ecount-1], x)) return 0;
            if (compat(PE[Ecount-1], y)) return 1;
            return -1;
        }
        int Le=PE[s-1], Re=PE[s];
        if (compat(Le,x) && compat(Re,y)) return 0;
        if (compat(Le,y) && compat(Re,x)) return 1;
        return -1;
    };

    // compute forbidden slot lists for each block
    vector<vector<int>> forbidden(b);
    {
        vector<int> stamp(Ecount+1, -1);
        vector<int> cand;
        for (int bi=0;bi<b;bi++){
            cand.clear();
            const auto &B=blocks[bi];
            int ends[2] = {B.front(), B.back()};
            for (int ei=0; ei<2; ei++){
                if (ei==1 && ends[1]==ends[0]) continue;
                int v=ends[ei];
                for (int e0 : incompat[v]){
                    int idx = posInPEarr[e0];
                    for (int s = idx; s <= idx+1; s++){
                        if (s<0 || s>Ecount) continue;
                        if (stamp[s]!=bi) { stamp[s]=bi; cand.push_back(s); }
                    }
                }
            }
            for (int s : cand){
                if (slotCheck(s,B)==-1) forbidden[bi].push_back(s);
            }
            sort(forbidden[bi].begin(), forbidden[bi].end());
        }
    }

    // matching
    set<int> freeSlots;
    for (int s=0;s<=Ecount;s++) freeSlots.insert(s);
    vector<int> owner(Ecount+1, -1);
    vector<int> assignedSlot(b, -1);
    vector<int> assignedRev(b, 0);
    vector<int> orderBlocks(b);
    iota(orderBlocks.begin(), orderBlocks.end(), 0);
    sort(orderBlocks.begin(), orderBlocks.end(), [&](int a,int c){
        if (forbidden[a].size()!=forbidden[c].size()) return forbidden[a].size()>forbidden[c].size();
        return a<c;
    });

    vector<int> slotMark(Ecount+1,0);
    int curStamp=0;
    auto isForb = [&](int bi, int s)->bool{
        // binary search
        const auto &f=forbidden[bi];
        return binary_search(f.begin(), f.end(), s);
    };

    auto augment = [&](int start)->bool{
        // BFS over blocks using unvisited slots set
        vector<int> visBlock(b, 0);
        vector<int> parentBlock(b, -1), parentSlot(b, -1);
        set<int> unvis;
        for (int s=0;s<=Ecount;s++) unvis.insert(s);
        vector<int> forbStamp(Ecount+1, 0);
        int stampCur = 1;
        deque<int> q;
        q.push_back(start); visBlock[start]=1;
        int freeFrom=-1, freeSlot=-1;
        while (!q.empty() && freeSlot==-1){
            int cur=q.front(); q.pop_front();
            // mark forbidden[cur]
            stampCur++;
            for (int s : forbidden[cur]) forbStamp[s]=stampCur;
            auto it=unvis.begin();
            while (it!=unvis.end()){
                int s=*it;
                if (forbStamp[s]==stampCur){ ++it; continue; }
                // visit slot s
                it = unvis.erase(it);
                int ow=owner[s];
                if (ow==-1){
                    freeFrom=cur; freeSlot=s;
                    break;
                } else {
                    if (!visBlock[ow]){
                        visBlock[ow]=1;
                        parentBlock[ow]=cur;
                        parentSlot[ow]=s;
                        q.push_back(ow);
                    }
                }
            }
        }
        if (freeSlot==-1) return false;
        // augment along path
        int nextSlot=freeSlot;
        int curBlock=freeFrom;
        while (true){
            owner[nextSlot]=curBlock;
            assignedSlot[curBlock]=nextSlot;
            assignedRev[curBlock]=slotCheck(nextSlot, blocks[curBlock]);
            if (curBlock==start) break;
            int s=parentSlot[curBlock];
            int pb=parentBlock[curBlock];
            curBlock=pb; nextSlot=s;
        }
        freeSlots.erase(freeSlot);
        return true;
    };

    for (int bi : orderBlocks){
        // temporarily erase forbidden slots from freeSlots
        vector<int> rem;
        for (int s : forbidden[bi]){
            auto it=freeSlots.find(s);
            if (it!=freeSlots.end()){ freeSlots.erase(it); rem.push_back(s); }
        }
        if (!freeSlots.empty()){
            int s=*freeSlots.begin();
            freeSlots.erase(s);
            for (int r : rem) freeSlots.insert(r);
            owner[s]=bi; assignedSlot[bi]=s; assignedRev[bi]=slotCheck(s, blocks[bi]);
        } else {
            for (int r : rem) freeSlots.insert(r);
            bool ok=augment(bi);
            if (!ok){
                // last resort: put into any free slot? shouldn't happen
                // try to find a free slot regardless (would be invalid path)
                if (!freeSlots.empty()){
                    int s=*freeSlots.begin(); freeSlots.erase(s);
                    owner[s]=bi; assignedSlot[bi]=s; assignedRev[bi]=slotCheck(s, blocks[bi]);
                }
            }
        }
    }

    // assemble
    vector<int> slotBlock(Ecount+1,-1), slotRev(Ecount+1,0);
    for (int bi=0;bi<b;bi++){
        int s=assignedSlot[bi];
        if (s>=0){ slotBlock[s]=bi; slotRev[s]=assignedRev[bi]; }
    }
    vector<int> ans;
    ans.reserve(n);
    for (int s=0;s<=Ecount;s++){
        if (s>0) ans.push_back(PE[s-1]);
        if (slotBlock[s]!=-1){
            int bi=slotBlock[s];
            const auto &B=blocks[bi];
            if (slotRev[s]==0){
                for (int x : B) ans.push_back(x);
            } else {
                for (int k=(int)B.size()-1;k>=0;k--) ans.push_back(B[k]);
            }
        }
    }
    outputPath(ans);
    return 0;
}

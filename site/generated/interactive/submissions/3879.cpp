#include <bits/stdc++.h>
using namespace std;

static int n;
static int dbg_queries=0, dbg_flips=0, dbg_recon_queries=0, dbg_res_queries=0, dbg_res_flips=0;
static int dbg_hist[20]={0};
static vector<vector<int>> adj;
static vector<pair<int,int>> edges_for_debug;

// IO helpers
static inline void send_line(const string &s) {
    cout << s << '\n' << flush;
}
static inline void send_query1(const vector<int>& c) {
    dbg_queries++;
    // c[v] multiplicities sum <= n
    vector<int> nodes;
    int k = 0;
    for (int i=0;i<n;i++) {
        for (int j=0;j<c[i];j++) nodes.push_back(i+1);
        k += c[i];
    }
    // build string
    string out;
    out.reserve(16 + k*5);
    out += "? 1 ";
    out += to_string(k);
    for (int u: nodes) {
        out += ' ';
        out += to_string(u);
    }
    send_line(out);
}

static inline long long read_long_long() {
    long long x;
    cin >> x;
    if (!cin) exit(0);
    return x;
}
static inline void read_line_tokens(vector<int>& toks) {
    // not used
}

struct PathInfo {
    vector<int> nodes; // top to bottom
    int idx = 0;
};

int main(){
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    cin >> n;
    adj.assign(n, {});
    for (int i=0;i<n-1;i++){
        int u,v; cin>>u>>v; --u;--v;
        adj[u].push_back(v); adj[v].push_back(u);
        edges_for_debug.push_back({u,v});
    }

    int r0 = 0;

    // root tree at r0
    vector<int> parent(n,-1), order;
    order.reserve(n);
    {
        vector<int> st; st.push_back(r0); parent[r0]=r0;
        while(!st.empty()){
            int v=st.back(); st.pop_back(); order.push_back(v);
            for(int to: adj[v]) if(parent[to]==-1){ parent[to]=v; st.push_back(to); }
        }
    }
    vector<vector<int>> children(n);
    for(int v=0;v<n;v++) if(v!=r0) children[parent[v]].push_back(v);

    // subtree sizes and heavy child
    vector<int> sub(n,1), heavy(n,-1);
    for(int i=n-1;i>=0;i--){
        int v=order[i];
        int best=-1, bestsz=-1;
        for(int c: children[v]){
            sub[v]+=sub[c];
            if(sub[c]>bestsz){bestsz=sub[c];best=c;}
        }
        heavy[v]=best;
    }

    // build path decomposition
    vector<int> pathHeadOf(n,-1), pathPos(n,-1);
    vector<PathInfo> paths;
    // path starts: children of r0, and light children (c != heavy[parent])
    // We'll find heads by checking v==r0? v!=r0 and (parent[v]==r0 || heavy[parent[v]]!=v)
    for(int v=0; v<n; v++){
        if(v==r0) continue;
        bool isHead;
        if(parent[v]==r0) isHead=true;
        else isHead = (heavy[parent[v]] != v);
        if(isHead){
            int id = (int)paths.size();
            paths.push_back(PathInfo());
            int u=v;
            while(u!=-1){
                pathHeadOf[u]=id;
                pathPos[u]=(int)paths[id].nodes.size();
                paths[id].nodes.push_back(u);
                u=heavy[u];
            }
        }
    }

    vector<char> known(n,0);
    vector<long long> knownA(n,0); // for non-root: +-1; for r0: f(r0)
    vector<long long> fval(n,0);

    // Query f(r0) directly
    {
        vector<int> c(n,0); c[r0]=1;
        send_query1(c);
        long long val = read_long_long();
        fval[r0]=val;
        knownA[r0]=val;
        known[r0]=1;
    }

    auto is_known = [&](int v){ return known[v]; };

    // Conway-Guy sequence for dissociated weights D_m
    // a[0..11]
    const long long CG[12] = {0,1,2,4,7,13,24,44,84,161,309,594};

    auto build_weights_D = [&](int m)->vector<long long>{
        // m <= 11
        vector<long long> w;
        for(int i=0;i<m;i++) w.push_back(CG[m]-CG[i]); // already descending
        return w;
    };
    auto build_weights_P = [&](int m)->vector<long long>{
        vector<long long> w;
        for(int i=m-1;i>=0;i--) w.push_back(1LL<<i);
        return w;
    };

    // Decode subset sum: weights arbitrary positive, target signed sum = sum a_i w_i
    auto decode_signs = [&](const vector<long long>& weights, long long target)->vector<int>{
        int m = (int)weights.size();
        long long sumW=0; for(auto x:weights) sumW+=x;
        long long val = target + sumW;
        if(val & 1LL){ /* should not happen */ }
        long long Spos = val/2;
        int totalMasks = 1<<m;
        // iterate masks; compute sum
        for(int mask=0; mask<totalMasks; mask++){
            long long s=0;
            int tmp=mask;
            for(int i=0;i<m;i++){
                if(tmp&1) s+=weights[i];
                tmp>>=1;
            }
            if(s==Spos){
                vector<int> res(m);
                for(int i=0;i<m;i++) res[i] = ((mask>>i)&1)? 1 : -1;
                return res;
            }
        }
        // error fallback
        return vector<int>(m,0);
    };

    // Near-injective antichain parameters: kbase injective signs, nearM=kbase+1 signs
    int kbase=0;
    while((1LL<<(kbase+1)) <= (long long)n+1) kbase++;
    long long basePowerSum = (1LL<<kbase)-1;
    long long nearW = (long long)n - basePowerSum;
    int nearM = kbase+1;
    bool nearEnabled = (nearW > 0 && nearM <= 11);
    bool hasPending = false;
    vector<int> pendNodes, pendSignA, pendSignB;

    // Main reconstruction loop
    while(true){
        if(hasPending){
            int diffIdx=-1;
            for(int i=0;i<(int)pendNodes.size();i++){
                if(pendSignA[i]!=pendSignB[i]){ diffIdx=i; break; }
            }
            int xnode = pendNodes[diffIdx];
            // choose up to kbase-1 new frontier nodes, excluding pending nodes
            vector<char> isPend(n,0);
            for(int v: pendNodes) isPend[v]=1;
            vector<int> newNodes;
            int rMax = max(0, kbase-1);
            for(int v=0; v<n && (int)newNodes.size()<rMax; v++){
                if(!known[v] && !isPend[v] && known[parent[v]]) newNodes.push_back(v);
            }
            int r = (int)newNodes.size();
            vector<long long> weights;
            weights.push_back(1); // weight for pending bit node x
            for(int j=0;j<r;j++) weights.push_back(1LL<<(j+1));
            vector<int> selNodes;
            selNodes.push_back(xnode);
            for(int v: newNodes) selNodes.push_back(v);
            vector<int> c(n,0);
            int ksum=0;
            for(int i=0;i<(int)selNodes.size();i++){
                c[selNodes[i]] += (int)weights[i];
                ksum += (int)weights[i];
            }
            dbg_hist[selNodes.size()]++;
            send_query1(c);
            long long R=read_long_long();
            vector<long long> Wsub(n,0);
            for(int v=0;v<n;v++) Wsub[v]=c[v];
            for(int i=n-1;i>0;i--){
                int v=order[i];
                Wsub[parent[v]] += Wsub[v];
            }
            long long constTerm=0;
            for(int v=0;v<n;v++){
                if(known[v] && Wsub[v]!=0) constTerm += knownA[v]*Wsub[v];
            }
            long long target=R-constTerm;
            vector<int> signs=decode_signs(weights,target);
            int sx=signs[0];
            const vector<int>& chosen = (pendSignA[diffIdx]==sx)? pendSignA : pendSignB;
            for(int i=0;i<(int)pendNodes.size();i++){
                known[pendNodes[i]]=1;
                knownA[pendNodes[i]]=chosen[i];
            }
            for(int i=0;i<r;i++){
                known[newNodes[i]]=1;
                knownA[newNodes[i]]=signs[i+1];
            }
            hasPending=false;
            pendNodes.clear(); pendSignA.clear(); pendSignB.clear();
            continue;
        }
        int unknownCnt=0;
        for(int v=0;v<n;v++) if(!known[v]) unknownCnt++;
        if(unknownCnt==0) break;

        struct Active { int pid; int len; int nextNode; };
        vector<Active> act;
        for(int pid=0; pid<(int)paths.size(); pid++){
            auto &P=paths[pid];
            while(P.idx < (int)P.nodes.size() && known[P.nodes[P.idx]]) P.idx++;
            if(P.idx < (int)P.nodes.size()){
                int nxt=P.nodes[P.idx];
                if(P.idx>0 || known[parent[nxt]]){
                    act.push_back({pid, (int)P.nodes.size()-P.idx, nxt});
                }
            }
        }
        sort(act.begin(), act.end(), [](const Active&a,const Active&b){
            return a.len > b.len;
        });

        int maxM = min(11, unknownCnt);
        bool doneBlock=false;
        for(int m=maxM; m>=1 && !doneBlock; m--){
            // greedy segments from longest active paths
            struct Seg { int pid; int s; };
            vector<Seg> segs;
            int rem=m;
            for(auto &a: act){
                if(rem==0) break;
                int take = min(a.len, rem);
                if(take>0){
                    segs.push_back({a.pid, take});
                    rem -= take;
                }
            }
            if(rem>0) continue; // not enough nodes
            // Try connected subtree option with powers P_m (branching allowed)
            {
                int mm=m;
                long long topWeight = (mm<=0?0:(1LL<<(mm-1)));
                if(topWeight<=n){
                    // find frontier component with sub >= mm
                    int chosen=-1;
                    // choose largest sub frontier root
                    int bestsz=-1;
                    for(int v=0;v<n;v++){
                        if(!known[v] && known[parent[v]]){
                            if(sub[v]>=mm && sub[v]>bestsz){
                                bestsz=sub[v]; chosen=v;
                            }
                        }
                    }
                    if(chosen!=-1){
                        // DFS preorder prefix of size mm rooted at chosen
                        vector<int> G; G.reserve(mm);
                        vector<int> st; st.push_back(chosen);
                        while(!st.empty() && (int)G.size()<mm){
                            int v=st.back(); st.pop_back();
                            G.push_back(v);
                            // push children; to go deep/heavy first, push non-heavy then heavy last?
                            // heavy popped first if pushed last
                            for(int c: children[v]){
                                if(c!=heavy[v]) st.push_back(c);
                            }
                            if(heavy[v]!=-1) st.push_back(heavy[v]);
                        }
                        if((int)G.size()==mm){
                            vector<char> inG(n,0);
                            for(int v:G) inG[v]=1;
                            // order G parent before child? DFS preorder popped parent before pushing children => yes parent added before child.
                            vector<long long> w(mm);
                            for(int i=0;i<mm;i++){
                                w[i] = 1LL << (mm-1-i);
                            }
                            vector<long long> cw(n,0);
                            vector<pair<int,long long>> nodeWeights;
                            for(int i=0;i<mm;i++){
                                int v=G[i];
                                nodeWeights.push_back({v,w[i]});
                                long long sumchild=0;
                                for(int ch: children[v]) if(inG[ch]) sumchild += 0; // need weight map
                            }
                            // build weight per node array for lookup
                            vector<long long> wnode(n,0);
                            for(int i=0;i<mm;i++) wnode[G[i]]=w[i];
                            vector<int> c(n,0);
                            bool okcost=true;
                            long long ksum=0;
                            for(int i=0;i<mm;i++){
                                int v=G[i];
                                long long sumchild=0;
                                for(int ch: children[v]) if(inG[ch]) sumchild += wnode[ch];
                                long long cv = wnode[v] - sumchild;
                                if(cv<0){ okcost=false; break; }
                                if(cv>0){ c[v] += (int)cv; ksum += cv; }
                            }
                            if(okcost && ksum>0 && ksum<=n){
                                dbg_hist[mm]++;
                                send_query1(c);
                                long long R=read_long_long();
                                vector<long long> Wsub(n,0);
                                for(int v=0;v<n;v++) Wsub[v]=c[v];
                                for(int i=n-1;i>0;i--){
                                    int v=order[i];
                                    Wsub[parent[v]] += Wsub[v];
                                }
                                long long constTerm=0;
                                for(int v=0;v<n;v++){
                                    if(known[v] && Wsub[v]!=0) constTerm += knownA[v]*Wsub[v];
                                }
                                long long target=R-constTerm;
                                vector<long long> weightsForDecode=w;
                                vector<int> signs=decode_signs(weightsForDecode,target);
                                bool valid=true; for(int x:signs) if(x!=1&&x!=-1) valid=false;
                                if(valid){
                                    for(int i=0;i<mm;i++){
                                        int node=nodeWeights[i].first;
                                        known[node]=1;
                                        knownA[node]=signs[i];
                                    }
                                    doneBlock=true;
                                    break;
                                }
                            }
                        }
                    }
                }
            }
            if(doneBlock) break;


            vector<vector<long long>> candSets;
            candSets.push_back(build_weights_P(m));
            if(m<=11) candSets.push_back(build_weights_D(m));

            for(auto &w : candSets){
                // w descending
                // compute top cost
                long long cost=0;
                int pref=0;
                bool ok=true;
                for(auto &sg: segs){
                    if(pref >= (int)w.size()){ ok=false; break; }
                    cost += w[pref];
                    pref += sg.s;
                }
                if(!ok) continue;
                if(cost > n) continue;
                // ensure all weights positive and valid
                bool pos=true; for(auto x:w) if(x<=0) pos=false;
                if(!pos) continue;

                // Build blocks and c
                int mcur=0;
                vector<pair<int,long long>> nodeWeights; // node,weight
                vector<int> c(n,0);
                int wptr=0;
                for(auto &sg: segs){
                    auto &P=paths[sg.pid];
                    int start=P.idx;
                    // segment weights w[wptr .. wptr+sg.s-1]
                    for(int j=0;j<sg.s;j++){
                        long long Wj = w[wptr+j];
                        long long Wnext = (j+1<sg.s)? w[wptr+j+1] : 0;
                        long long cj = Wj - Wnext;
                        int node = P.nodes[start+j];
                        if(cj>0) c[node] += (int)cj;
                        nodeWeights.push_back({node, Wj});
                    }
                    wptr += sg.s;
                    mcur += sg.s;
                }
                int ksum=0; for(int v=0;v<n;v++) ksum+=c[v];
                if(ksum<=0 || ksum>n) continue;

                dbg_hist[mcur]++;
                // send query
                send_query1(c);
                long long R = read_long_long();

                // compute subtree sums Wsub
                vector<long long> Wsub(n,0);
                for(int v=0;v<n;v++) Wsub[v]=c[v];
                for(int i=n-1;i>0;i--){ // order[0]=r0; skip root at i=0? parent root itself
                    int v=order[i];
                    Wsub[parent[v]] += Wsub[v];
                }
                long long constTerm=0;
                for(int v=0;v<n;v++){
                    if(known[v] && Wsub[v]!=0){
                        constTerm += knownA[v]*Wsub[v];
                    }
                }
                long long target = R - constTerm;

                vector<long long> weightsForDecode;
                weightsForDecode.reserve(mcur);
                for(auto &pr: nodeWeights) weightsForDecode.push_back(pr.second);
                vector<int> signs = decode_signs(weightsForDecode, target);
                bool valid=true;
                for(int x: signs) if(x!=1 && x!=-1) valid=false;
                if(!valid){
                    // should not happen
                    continue;
                }
                for(int i=0;i<mcur;i++){
                    int node=nodeWeights[i].first;
                    known[node]=1;
                    knownA[node]=signs[i];
                }
                // update path idx
                for(auto &sg: segs){
                    paths[sg.pid].idx += sg.s;
                }
                doneBlock=true;
                break;
            }
            // Near-injective antichain block option
            if(!doneBlock && m==nearM && nearEnabled){
                vector<int> frontierNodes;
                for(int v=0;v<n;v++){
                    if(!known[v] && known[parent[v]]) frontierNodes.push_back(v);
                }
                if((int)frontierNodes.size()>=nearM){
                    vector<int> sel(frontierNodes.begin(), frontierNodes.begin()+nearM);
                    vector<long long> weights;
                    for(int i=0;i<kbase;i++) weights.push_back(1LL<<i);
                    weights.push_back(nearW);
                    vector<int> c(n,0);
                    int ksum=0;
                    for(int i=0;i<nearM;i++){
                        c[sel[i]] += (int)weights[i];
                        ksum += (int)weights[i];
                    }
                    if(ksum<=n && ksum>0){
                        dbg_hist[nearM]++;
                        send_query1(c);
                        long long R=read_long_long();
                        vector<long long> Wsub(n,0);
                        for(int v=0;v<n;v++) Wsub[v]=c[v];
                        for(int i=n-1;i>0;i--){
                            int v=order[i];
                            Wsub[parent[v]] += Wsub[v];
                        }
                        long long constTerm=0;
                        for(int v=0;v<n;v++){
                            if(known[v] && Wsub[v]!=0) constTerm += knownA[v]*Wsub[v];
                        }
                        long long target=R-constTerm;
                        long long sumW=0; for(auto ww:weights) sumW+=ww;
                        long long val=target+sumW;
                        vector<int> masks;
                        if((val&1LL)==0){
                            long long Spos=val/2;
                            int totalMasks=1<<nearM;
                            for(int mask=0; mask<totalMasks; mask++){
                                long long s=0;
                                for(int i=0;i<nearM;i++) if(mask>>i&1) s+=weights[i];
                                if(s==Spos) masks.push_back(mask);
                            }
                        }
                        if((int)masks.size()==1){
                            int mask=masks[0];
                            for(int i=0;i<nearM;i++){
                                int node=sel[i];
                                known[node]=1;
                                knownA[node]=((mask>>i)&1)?1:-1;
                            }
                        } else if((int)masks.size()==2){
                            hasPending=true;
                            pendNodes=sel;
                            pendSignA.resize(nearM);
                            pendSignB.resize(nearM);
                            for(int i=0;i<nearM;i++){
                                pendSignA[i]=((masks[0]>>i)&1)?1:-1;
                                pendSignB[i]=((masks[1]>>i)&1)?1:-1;
                            }
                        }
                        doneBlock=true;
                        break;
                    }
                }
            }
        }
        if(!doneBlock){
            // shouldn't happen
            return 0;
        }
    }

    // Compute full f under candidate root r0
    fval[r0]=knownA[r0];
    for(int i=1;i<n;i++){
        int v=order[i];
        fval[v]=fval[parent[v]] + knownA[v];
    }

    int interactions_debug = 0; // not needed

    // Build candidate roots and classes
    // Equivalent classes: components in subgraph induced by f in {0,c}, c=+1/-1
    // DSU for + and -
    struct DSU {
        vector<int> p;
        DSU(int n=0){ init(n); }
        void init(int n){ p.resize(n); iota(p.begin(),p.end(),0); }
        int find(int x){ while(p[x]!=x){ p[x]=p[p[x]]; x=p[x]; } return x; }
        void unite(int a,int b){ a=find(a); b=find(b); if(a!=b) p[b]=a; }
    };

    vector<int> candRoots;
    for(int v=0;v<n;v++) if(llabs(fval[v])==1) candRoots.push_back(v);

    // assign class ids
    vector<int> classOfNode(n,-1);
    // We'll create class representatives by DSU separately for sign+ and sign-
    // For each candidate v with f=+1 or -1, find root in corresponding DSU
    DSU dsuP(n), dsuM(n);
    for(auto [u,v]: edges_for_debug){
        // sign +
        if((fval[u]==0 || fval[u]==1) && (fval[v]==0 || fval[v]==1)) dsuP.unite(u,v);
        if((fval[u]==0 || fval[u]==-1) && (fval[v]==0 || fval[v]==-1)) dsuM.unite(u,v);
    }
    map<pair<int,int>, int> compToClass;
    vector<int> classRepRoot;
    vector<int> classSign;
    int classCount=0;
    for(int r: candRoots){
        int comp;
        int sign = (fval[r]==1)? 1 : -1;
        if(sign==1) comp=dsuP.find(r); else comp=dsuM.find(r);
        auto key=make_pair(sign,comp);
        auto it=compToClass.find(key);
        int cid;
        if(it==compToClass.end()){
            cid=classCount++;
            compToClass[key]=cid;
            classRepRoot.push_back(r);
            classSign.push_back(sign);
        } else cid=it->second;
        classOfNode[r]=cid;
    }

    // Compute value vector for each class using its representative root
    vector<vector<signed char>> classVal(classCount, vector<signed char>(n,0));
    for(int cid=0; cid<classCount; cid++){
        int r = classRepRoot[cid];
        // root tree at r
        vector<int> par(n,-1);
        vector<int> st; st.push_back(r); par[r]=r;
        while(!st.empty()){
            int v=st.back(); st.pop_back();
            for(int to: adj[v]) if(par[to]==-1){ par[to]=v; st.push_back(to); }
        }
        classVal[cid][r] = (signed char)fval[r];
        for(int v=0;v<n;v++){
            if(v==r) continue;
            long long val = fval[v] - fval[par[v]];
            classVal[cid][v] = (signed char)val; // should be +-1
        }
    }

    dbg_recon_queries = dbg_queries;
    // Root resolution
    vector<int> cand = candRoots;
    // flip parity for all nodes (type2 operations)
    vector<char> flipParity(n,0);
    // current common f vector F; initially original fval
    vector<long long> F = fval;

    auto all_same_class = [&](const vector<int>& roots)->bool{
        if(roots.empty()) return true;
        int c0=classOfNode[roots[0]];
        for(int r: roots) if(classOfNode[r]!=c0) return false;
        return true;
    };

    // count cand per node for centroid
    while(!all_same_class(cand)){
        // compute centroid x minimizing max number of cand roots in components
        vector<long long> cntSub(n,0);
        vector<char> isCand(n,0);
        for(int r: cand) isCand[r]=1;
        for(int v=0;v<n;v++) cntSub[v]=isCand[v]?1:0;
        // order currently rooted at r0; parent valid
        for(int i=n-1;i>0;i--){
            int v=order[i];
            cntSub[parent[v]] += cntSub[v];
        }
        long long totalW = (long long)cand.size();
        int bestX=-1;
        long long bestMax=LLONG_MAX;
        int bestDeg=-1;
        for(int x=0;x<n;x++){
            long long mx=0;
            // neighbor components: children in root r0, plus parent side
            for(int c: children[x]){
                mx=max(mx, cntSub[c]);
            }
            if(x!=r0){
                mx=max(mx, totalW - cntSub[x]);
            }
            // if x itself is candidate root, its outcome is singleton and doesn't affect max over neighbor comps
            // tie-break: smaller mx, then fewer active neighbor components? use degree
            if(mx < bestMax || (mx==bestMax && (int)adj[x].size() < bestDeg)){
                bestMax=mx; bestX=x; bestDeg=(int)adj[x].size();
            }
        }
        int x=bestX;
        // Determine outcome (first step from x) for each node: 0..deg-1 neighbor index via DFS, and -1 for x
        vector<int> outcomeOfNode(n,-2);
        outcomeOfNode[x] = -1; // special X
        vector<int> neighborNodes;
        for(int p: adj[x]){
            int idx=(int)neighborNodes.size();
            neighborNodes.push_back(p);
            // DFS component from p avoiding x
            vector<int> st; st.push_back(p);
            outcomeOfNode[p]=idx;
            while(!st.empty()){
                int v=st.back(); st.pop_back();
                for(int to: adj[v]){
                    if(to==x) continue;
                    if(outcomeOfNode[to]==-2){
                        outcomeOfNode[to]=idx;
                        st.push_back(to);
                    }
                }
            }
        }
        int deg=neighborNodes.size();
        // group cand roots by outcome: outcome -1 => X ; >=0 neighbor idx
        // Active outcomes map id: use -1 for X, and neighbor index 0..deg-1
        set<int> activeSet;
        bool Xactive=false;
        for(int r: cand){
            int o = (r==x) ? -1 : outcomeOfNode[r];
            if(o==-1) Xactive=true;
            else activeSet.insert(o);
        }
        // b values before flip, under current flipParity[x]
        long long signFlip = flipParity[x] ? -1 : 1;
        vector<int> bSign(deg);
        for(int di=0; di<deg; di++){
            int p=neighborNodes[di];
            long long orig = fval[x] - fval[p]; // +-1
            bSign[di] = (int)(orig * signFlip);
        }
        long long bX = F[x]; // for root=x, current path sum at x
        // Actually if x is candidate, F[x] should equal fval[x]*signFlip. If x not candidate, Xactive false.
        // Perform flip x
        {
            string line = "? 2 " + to_string(x+1);
            dbg_flips++; dbg_res_flips++;
            send_line(line);
            flipParity[x] ^= 1;
        }

        // Now identify outcome with adaptive queries
        // Active outcome ids: -1 (X) possibly, and neighbor indices activeSet.
        // We'll maintain active set as vector/set of ids. For each query, compute labels for neighbor outcomes.
        set<int> curOut = activeSet;
        bool curX = Xactive;

        // We need actual state lists per outcome for filtering/class check:
        // We'll recompute from cand and outcomeOfNode.
        auto collect_cand_for_outcomes = [&](const set<int>& oset, bool useX)->vector<int>{
            vector<int> res;
            for(int r: cand){
                int o = (r==x)? -1 : outcomeOfNode[r];
                if(o==-1){ if(useX) res.push_back(r); }
                else if(oset.count(o)) res.push_back(r);
            }
            return res;
        };

        while(true){
            // Check if all states in current outcomes share class
            {
                vector<int> stroots = collect_cand_for_outcomes(curOut, curX);
                if(all_same_class(stroots)){
                    cand = stroots;
                    goto resolution_done;
                }
                // If one outcome total:
                if((curX?1:0) + (int)curOut.size() == 1){
                    if(curX){
                        // only state x (if Xactive, state x is the only state? wait X outcome contains only root x)
                        cand = stroots; // {x}
                        goto resolution_done;
                    } else {
                        int outId = *curOut.begin();
                        // identified neighbor outcome outId; update F and cand, start next round
                        cand = stroots;
                        // update F using Δ_out
                        long long b = bSign[outId];
                        // C_p is component containing neighbor p; nodes with outcomeOfNode == outId
                        for(int v=0; v<n; v++){
                            if(outcomeOfNode[v] != outId){
                                F[v] += -2LL * b;
                            }
                        }
                        break; // break query loop -> next round
                    }
                }
            }

            // Choose query to split current outcomes
            // Split neighbor outcomes by sign bSign
            vector<int> plusOuts, minusOuts;
            for(int o: curOut){
                if(bSign[o]==1) plusOuts.push_back(o);
                else minusOuts.push_back(o);
            }
            // state counts per outcome (number of cand roots in outcome)
            map<int,int> outStateCnt;
            for(int r: cand){
                int o = (r==x)? -1 : outcomeOfNode[r];
                if(o==-1){ if(curX) outStateCnt[-1]++; }
                else if(curOut.count(o)) outStateCnt[o]++;
            }

            struct Plan {
                int L; int offset;
                long long cost;
                // labels assignment handled later
                double score;
            };
            auto build_options = [&](const vector<int>& outs, int forcedOffset)->vector<Plan>{
                vector<Plan> opts;
                int d=outs.size();
                if(d==0) return opts;
                for(int L=1; L<=d; L++){
                    for(int off=0; off<=1; off++){
                        if(off < forcedOffset) continue;
                        // balanced assignment counts per label using list scheduling would depend weights;
                        // We'll use counts balanced by sorted state counts later, cost approximate; to be safe calculate after assignment in evaluation.
                        // We'll not use this pre-cost; evaluate options in main loop with actual assignment.
                        opts.push_back({L, off, 0, 0});
                    }
                }
                return opts;
            };
            // Simpler: enumerate options with assignment function and evaluate.
            struct Opt { int L; int off; long long cost; vector<int> labels; int maxCell; };
            auto make_opts = [&](const vector<int>& outs, int forcedOff)->vector<Opt>{
                vector<Opt> res;
                int d=outs.size();
                if(d==0){ res.push_back({1,0,0,{},0}); return res; }
                vector<int> ord=outs;
                sort(ord.begin(), ord.end(), [&](int a,int b){
                    int ca=outStateCnt[a], cb=outStateCnt[b];
                    if(ca!=cb) return ca>cb;
                    return a<b;
                });
                // cap L: balanced assignment cost roughly d*(L-1)/2 + off*d <= n
                int Lcap = min(d, (int)(2LL*n/max(1,d) + 4));
                if(Lcap<1) Lcap=1;
                unordered_map<int,int> posMap;
                posMap.reserve(d*2+1);
                for(int i=0;i<d;i++) posMap[outs[i]]=i;
                for(int L=1; L<=Lcap; L++){
                    for(int off=0; off<=1; off++){
                        if(off<forcedOff) continue;
                        vector<long long> load(L,0);
                        vector<int> labelsForOuts(d,-1);
                        long long cost=0;
                        bool tooMuch=false;
                        for(int idx=0; idx<d; idx++){
                            int o=ord[idx];
                            int bi=idx % L;
                            int lab=off+bi;
                            int pos=posMap[o];
                            labelsForOuts[pos]=lab;
                            load[bi]+=outStateCnt[o];
                            cost += lab;
                            if(cost > n){ tooMuch=true; break; }
                        }
                        if(tooMuch) continue;
                        int mx=0;
                        for(auto xload: load) mx=max<long long>(mx,xload);
                        res.push_back({L,off,cost,labelsForOuts,mx});
                    }
                }
                if(res.empty()){
                    // ensure at least a trivial option (should only if all costs>n, impossible)
                    vector<int> labels(d,0);
                    res.push_back({1,0,0,labels,(int)cand.size()});
                }
                return res;
            };
            int forcedPlus = (curX && bX==1) ? 1 : 0;
            // Careful bX is +-1? For root=x candidate, F[x] = fval[x]*signFlip = +-1. If curX true, bX is +-1.
            int forcedMinus = (curX && bX==-1) ? 1 : 0;
            // Wait forced offset should apply to sign b_sign equal to bX sign:
            // neighbor outcome with bSign[o] == sign(bX) and label 0 would collide with X.
            // bSign signs are +1/-1. So if bX==1 force offset>=1 on plusOuts; if bX==-1 force offset>=1 on minusOuts.
            forcedPlus = (curX && bX==1) ? 1 : 0;
            forcedMinus = (curX && bX==-1) ? 1 : 0;

            auto optsPlus = make_opts(plusOuts, forcedPlus);
            auto optsMinus = make_opts(minusOuts, forcedMinus);

            // choose best combination with total cost <= n and resulting split >1 group (unless? error)
            long long bestScoreMax = LLONG_MAX;
            long long bestScoreSum = LLONG_MAX;
            Opt bestP{1,0,0,{},0}, bestM{1,0,0,{},0};
            bool foundPlan=false;
            int bestCells=0;
            for(auto &op : optsPlus){
                for(auto &om : optsMinus){
                    long long totalCost = op.cost + om.cost;
                    if(totalCost<=0) continue; // K must >0
                    if(totalCost > n) continue;
                    long long mx= curX?1:0;
                    mx=max(mx,(long long)op.maxCell);
                    mx=max(mx,(long long)om.maxCell);
                    int cells = op.L + om.L + (curX?1:0);
                    // need at least 2 cells to make progress? If only 1 cell, query might still be redundant; skip if cells==1 and state count>... but if one cell same all states? already checked classes; skip.
                    if(cells<=1) continue;
                    // score: minimize max cell states, then maximize cells maybe, then lower cost
                    if(!foundPlan || mx<bestScoreMax || (mx==bestScoreMax && cells>bestCells) ||
                       (mx==bestScoreMax && cells==bestCells && totalCost<bestScoreSum)){
                        foundPlan=true; bestScoreMax=mx; bestCells=cells; bestScoreSum=totalCost;
                        bestP=op; bestM=om;
                    }
                }
            }
            if(!foundPlan){
                // fallback: maybe only one neighbor outcome and no X? but then total outcomes=1 handled earlier.
                // If curOut has 1 and curX false handled. If curX false curOut empty impossible.
                // Could happen if totalCost>n for all splits? With d>=2 can assign one label1 cost1<=n.
                break;
            }

            // Build W per outcome
            map<int,long long> Wof;
            for(int i=0;i<(int)plusOuts.size();i++) Wof[plusOuts[i]] = bestP.labels[i];
            for(int i=0;i<(int)minusOuts.size();i++) Wof[minusOuts[i]] = bestM.labels[i];
            long long K=0;
            for(auto &kv: Wof) K += kv.second;
            // K is sum of labels = cost (same as best cost? cost computed sum labels per outcome yes)
            if(K<=0) continue; // shouldn't

            vector<int> c(n,0);
            for(auto &kv: Wof){
                int outId=kv.first;
                int W=(int)kv.second;
                if(W>0){
                    int p=neighborNodes[outId];
                    c[p] += W;
                }
            }
            int ksum=0; for(int v=0;v<n;v++) ksum+=c[v];
            if(ksum<=0 || ksum>n) continue; // shouldn't
            // Send query
            send_query1(c);
            long long R=read_long_long();
            // baseline dot(c, F)
            long long base=0;
            for(int v=0;v<n;v++) if(c[v]) base += (long long)c[v]*F[v];
            long long Dobs = R - base;
            // For each current outcome compute predicted D
            // Neighbor outcome o: -2*bSign[o]*(K - W_o) where W_o = weight assigned to component o (sum c in C_o = Wof[o] if active else0)
            // Note for outcomes not active/current previous queries? We filter cur set.
            long long bXcalc = bX;
            // Determine matching outcomes
            set<int> newOut;
            bool newX=false;
            for(int o: curOut){
                long long W = Wof.count(o)? Wof[o] : 0;
                long long Dp = -2LL * bSign[o] * (K - W);
                if(Dp==Dobs) newOut.insert(o);
            }
            if(curX){
                long long Dp = -2LL * bXcalc * K;
                if(Dp==Dobs) newX=true;
            }
            // There must be at least one; if none due bug, keep old? Better assert in test.
            curOut = newOut;
            curX = newX;
            if(curOut.empty() && !curX){
                // should not happen
            }
        }
        // next round
    }
resolution_done:;

    // final values
    int finalClass = classOfNode[cand[0]];
    string ans = "!";
    for(int v=0;v<n;v++){
        int val = (int)classVal[finalClass][v];
        if(flipParity[v]) val = -val;
        ans += ' ';
        ans += to_string(val);
    }
    send_line(ans);
    return 0;
}

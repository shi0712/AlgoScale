#include <bits/stdc++.h>
using namespace std;

struct Op {
    array<int,4> path;
    array<pair<int,int>,3> edges;
};

struct Tree {
    int n;
    bool adj[105][105];
    int deg[105];

    Tree(int n_=0): n(n_) {
        memset(adj,0,sizeof(adj));
        memset(deg,0,sizeof(deg));
    }
    void addEdge(int a,int b){
        adj[a][b]=adj[b][a]=true;
        deg[a]++; deg[b]++;
    }
    void removeEdge(int a,int b){
        adj[a][b]=adj[b][a]=false;
        deg[a]--; deg[b]--;
    }
    void apply(const array<int,4>& p, const array<pair<int,int>,3>& e){
        removeEdge(p[0],p[1]);
        removeEdge(p[1],p[2]);
        removeEdge(p[2],p[3]);
        for(auto [a,b]: e) addEdge(a,b);
    }
    bool edgeEq(const Tree& o) const {
        for(int i=1;i<=n;i++) for(int j=1;j<=n;j++)
            if(adj[i][j]!=o.adj[i][j]) return false;
        return true;
    }
};

enum LogType { PROM=0, A2=1, A3=2, B=3, B2=4, CADJ=5 };
struct Log {
    int type;
    int a,b,c,d;
};

struct Solver {
    int n;
    vector<Op> ans;

    void rooted(Tree& t, int root, vector<int>& par, vector<int>& dep){
        par.assign(n+1,0);
        dep.assign(n+1,-1);
        queue<int> q;
        dep[root]=0;
        q.push(root);
        while(!q.empty()){
            int u=q.front(); q.pop();
            for(int v=1; v<=n; v++){
                if(t.adj[u][v] && dep[v]==-1){
                    dep[v]=dep[u]+1;
                    par[v]=u;
                    q.push(v);
                }
            }
        }
    }

    // Emit an operation, optionally record structured log.
    void emit(Tree& t, array<int,4> p, array<pair<int,int>,3> e,
              vector<Log>* logs, Log lg, bool recordOutput){
        t.apply(p,e);
        if(recordOutput) ans.push_back({p,e});
        if(logs) logs->push_back(lg);
    }

    // Transform a non-star tree into canonical C:
    // h is connected to all vertices except r; r is connected to x0.
    void transformToCanonical(Tree& t, int h, int r, int x0,
                              vector<Log>* logs, bool recordOutput){
        vector<int> par, dep;

        // If h is a leaf, promote it to degree at least 2.
        if(t.deg[h]==1){
            rooted(t,h,par,dep);
            int b=-1;
            for(int i=1;i<=n;i++) if(dep[i]>=3){ b=i; break; }
            // For a non-star tree such a vertex always exists.
            while(dep[b]>3) b=par[b];
            int a=par[b];
            int v=par[a];
            array<int,4> p={h,v,a,b};
            array<pair<int,int>,3> e={{{h,v},{v,a},{h,b}}};
            emit(t,p,e,logs,Log{PROM,h,v,a,b},recordOutput);
        }

        rooted(t,h,par,dep);

        // First ensure r is not a direct child of h.
        if(par[r]==h){
            int c=-1;
            for(int i=1;i<=n;i++){
                if(i!=h && i!=r && dep[i]==2 && par[i]!=r){ c=i; break; }
            }
            if(c!=-1){
                int x=par[c];
                array<int,4> p={c,x,h,r};
                array<pair<int,int>,3> e={{{c,h},{x,h},{x,r}}};
                emit(t,p,e,logs,Log{B,c,x,r,0},recordOutput);
            } else {
                // All vertices at depth 2 are children of r.
                for(int i=1;i<=n;i++){
                    if(i!=h && i!=r && dep[i]==2 && par[i]==r){ c=i; break; }
                }
                int y=-1;
                for(int i=1;i<=n;i++) if(i!=r && t.adj[h][i]){ y=i; break; }
                array<int,4> p={c,r,h,y};
                array<pair<int,int>,3> e={{{c,h},{r,c},{h,y}}};
                emit(t,p,e,logs,Log{B2,c,r,y,0},recordOutput);
            }
        }

        // Flatten all vertices except h and r directly onto h.
        while(true){
            rooted(t,h,par,dep);
            int c=-1, best=1000000;
            for(int i=1;i<=n;i++){
                if(i==h || i==r) continue;
                if(dep[i]>=2 && dep[i]<best){
                    best=dep[i]; c=i;
                }
            }
            if(c==-1) break;
            if(best==2){
                int v=par[c];
                int u=-1;
                for(int j=1;j<=n;j++){
                    if(j!=v && t.adj[h][j]){ u=j; break; }
                }
                array<int,4> p={c,v,h,u};
                array<pair<int,int>,3> e={{{c,h},{v,h},{h,u}}};
                emit(t,p,e,logs,Log{A2,c,v,0,0},recordOutput);
            } else if(best==3){
                int v=par[c];
                int g=par[v];
                array<int,4> p={c,v,g,h};
                array<pair<int,int>,3> e={{{c,h},{v,g},{g,h}}};
                emit(t,p,e,logs,Log{A3,c,v,g,0},recordOutput);
            } else {
                // Should not occur for chosen shallowest vertex.
                // Fallback: move c to its grandparent if possible.
                int v=par[c];
                int g=par[v];
                int gp=par[g];
                // path c,v,g,gp -> c-g,v-g,g-gp? Keep v-g,g-gp, add c-g.
                array<int,4> p={c,v,g,gp};
                array<pair<int,int>,3> e={{{c,g},{v,g},{g,gp}}};
                emit(t,p,e,logs,Log{A2,c,v,0,0},recordOutput);
            }
        }

        // Adjust parent of r to fixed x0.
        rooted(t,h,par,dep);
        int p=par[r];
        if(p!=x0){
            array<int,4> path={r,p,h,x0};
            array<pair<int,int>,3> e={{{r,x0},{p,h},{h,x0}}};
            emit(t,path,e,logs,Log{CADJ,r,p,x0,0},recordOutput);
        }
    }

    void reversePlan(Tree& t, const vector<Log>& logs, int h, int r, int x0){
        for(int idx=(int)logs.size()-1; idx>=0; idx--){
            const Log& L = logs[idx];
            if(L.type==PROM){
                int hh=L.a, v=L.b, a=L.c, b=L.d;
                array<int,4> p={b,hh,v,a};
                array<pair<int,int>,3> e={{{b,a},{hh,v},{v,a}}};
                t.apply(p,e);
                ans.push_back({p,e});
            } else if(L.type==A2){
                int c=L.a, v=L.b;
                vector<int> nv, nc;
                for(int w=1;w<=n;w++){
                    if(t.adj[v][w] && w!=h) nv.push_back(w);
                    if(t.adj[c][w] && w!=h) nc.push_back(w);
                }
                if(!nv.empty()){
                    int w=nv[0];
                    array<int,4> p={c,h,v,w};
                    array<pair<int,int>,3> e={{{c,v},{h,v},{v,w}}};
                    t.apply(p,e); ans.push_back({p,e});
                } else if(!nc.empty()){
                    int w=nc[0];
                    array<int,4> p={w,c,h,v};
                    array<pair<int,int>,3> e={{{w,c},{c,v},{h,v}}};
                    t.apply(p,e); ans.push_back({p,e});
                } else {
                    // Both c and v are leaves of h. Use an arm h-p-q.
                    int parh=-1, q=-1;
                    for(int pp=1; pp<=n && parh==-1; pp++){
                        if(pp==c || pp==v || !t.adj[h][pp]) continue;
                        for(int qq=1; qq<=n; qq++){
                            if(qq!=h && t.adj[pp][qq]){
                                parh=pp; q=qq; break;
                            }
                        }
                    }
                    int p1=parh;
                    {
                        array<int,4> p={c,h,p1,q};
                        array<pair<int,int>,3> e={{{c,p1},{p1,h},{p1,q}}};
                        t.apply(p,e); ans.push_back({p,e});
                    }
                    {
                        array<int,4> p={c,p1,h,v};
                        array<pair<int,int>,3> e={{{c,v},{p1,h},{h,v}}};
                        t.apply(p,e); ans.push_back({p,e});
                    }
                }
            } else if(L.type==A3){
                int c=L.a, v=L.b, g=L.c;
                array<int,4> p={c,h,g,v};
                array<pair<int,int>,3> e={{{c,v},{h,g},{g,v}}};
                t.apply(p,e); ans.push_back({p,e});
            } else if(L.type==B){
                int c=L.a, x=L.b, rr=L.c;
                array<int,4> p={c,h,x,rr};
                array<pair<int,int>,3> e={{{c,x},{x,h},{h,rr}}};
                t.apply(p,e); ans.push_back({p,e});
            } else if(L.type==B2){
                int c=L.a, rr=L.b, y=L.c;
                array<int,4> p={rr,c,h,y};
                array<pair<int,int>,3> e={{{rr,c},{rr,h},{h,y}}};
                t.apply(p,e); ans.push_back({p,e});
            } else if(L.type==CADJ){
                int rr=L.a, oldp=L.b, xx=L.c;
                array<int,4> p={rr,xx,h,oldp};
                array<pair<int,int>,3> e={{{rr,oldp},{xx,h},{h,oldp}}};
                t.apply(p,e); ans.push_back({p,e});
            }
        }
    }

    // Transform non-star tree t into a star centered at h.
    void transformToStar(Tree& t, int h){
        vector<int> par, dep;
        if(t.deg[h]==1){
            rooted(t,h,par,dep);
            int b=-1;
            for(int i=1;i<=n;i++) if(dep[i]>=3){ b=i; break; }
            while(dep[b]>3) b=par[b];
            int a=par[b];
            int v=par[a];
            array<int,4> p={h,v,a,b};
            array<pair<int,int>,3> e={{{h,v},{v,a},{h,b}}};
            t.apply(p,e);
            ans.push_back({p,e});
        }
        while(true){
            rooted(t,h,par,dep);
            int c=-1, best=1000000;
            for(int i=1;i<=n;i++){
                if(i==h) continue;
                if(dep[i]>=2 && dep[i]<best){
                    best=dep[i]; c=i;
                }
            }
            if(c==-1) break;
            if(best==2){
                int v=par[c];
                int u=-1;
                for(int j=1;j<=n;j++){
                    if(j!=v && t.adj[h][j]){ u=j; break; }
                }
                array<int,4> p={c,v,h,u};
                array<pair<int,int>,3> e={{{c,h},{v,h},{h,u}}};
                t.apply(p,e);
                ans.push_back({p,e});
            } else if(best==3){
                int v=par[c];
                int g=par[v];
                array<int,4> p={c,v,g,h};
                array<pair<int,int>,3> e={{{c,h},{v,g},{g,h}}};
                t.apply(p,e);
                ans.push_back({p,e});
            } else {
                int v=par[c];
                int g=par[v];
                int gp=par[g];
                array<int,4> p={c,v,g,gp};
                array<pair<int,int>,3> e={{{c,g},{v,g},{g,gp}}};
                t.apply(p,e);
                ans.push_back({p,e});
            }
        }
    }
};

int main(){
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if(!(cin>>n)) return 0;
    Tree S(n), T(n);
    for(int i=0;i<n-1;i++){
        int a,b; cin>>a>>b;
        S.addEdge(a,b);
    }
    for(int i=0;i<n-1;i++){
        int a,b; cin>>a>>b;
        T.addEdge(a,b);
    }

    if(S.edgeEq(T)){
        cout<<"YES\n0\n";
        return 0;
    }

    // A tree on >=4 vertices has no 4-vertex path iff it is a star.
    auto isStar=[&](Tree& tr)->bool{
        int mx=0;
        for(int i=1;i<=n;i++) mx=max(mx,tr.deg[i]);
        return mx==n-1;
    };

    if(isStar(S)){
        cout<<"NO\n";
        return 0;
    }

    Solver solver;
    solver.n=n;

    if(isStar(T)){
        // Target is a star centered at its unique high-degree vertex.
        int center=-1;
        for(int i=1;i<=n;i++){
            if(T.deg[i]==n-1){ center=i; break; }
        }
        solver.transformToStar(S, center);
    } else {
        int h=1, r=2, x0=3;
        // Transform S to canonical C.
        solver.transformToCanonical(S, h, r, x0, nullptr, true);

        // Simulate T -> C to obtain a plan, then reverse it on current S (=C).
        Tree Tcopy=T;
        vector<Log> logs;
        solver.transformToCanonical(Tcopy, h, r, x0, &logs, false);

        solver.reversePlan(S, logs, h, r, x0);
    }

    if((int)solver.ans.size() > 400){
        // Should never happen for n <= 100 with this construction.
        cout<<"NO\n";
        return 0;
    }

    cout<<"YES\n";
    cout<<solver.ans.size()<<"\n";
    for(auto &op: solver.ans){
        cout<<op.path[0]<<" "<<op.path[1]<<" "<<op.path[2]<<" "<<op.path[3]<<"\n";
        cout<<op.edges[0].first<<" "<<op.edges[0].second<<" "
            <<op.edges[1].first<<" "<<op.edges[1].second<<" "
            <<op.edges[2].first<<" "<<op.edges[2].second<<"\n";
    }
    return 0;
}

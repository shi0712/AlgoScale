#include <bits/stdc++.h>
using namespace std;

struct Triple {
    int a,b,c;
    bool operator<(const Triple& o) const {
        if (a != o.a) return a < o.a;
        if (b != o.b) return b < o.b;
        return c < o.c;
    }
    bool operator==(const Triple& o) const {
        return a==o.a && b==o.b && c==o.c;
    }
};

struct Action {
    int kind = 0; // 0 done, 1 orient, 2 merge
    int a1=0,b1=0,a2=0,b2=0;
};

struct MiniSolver {
    int Mglob = 10;
    unordered_map<string, pair<int,Action>> memo;
    long long nodes = 0;
    long long nodeLimit = 3000000;
    chrono::steady_clock::time_point deadline;
    bool hasDeadline = false;
    bool aborted = false;

    static void addType(vector<Triple>& v, int a, int b) {
        int x=max(a,b), y=min(a,b);
        for (auto &t : v) if (t.a==x && t.b==y) { t.c++; return; }
        v.push_back({x,y,1});
    }
    static void removeOne(vector<Triple>& v, int idx) {
        v[idx].c--;
        if (v[idx].c==0) v.erase(v.begin()+idx);
    }
    static void sortClean(vector<Triple>& v) {
        vector<Triple> w;
        for (auto &t: v) if (t.c>0) w.push_back(t);
        sort(w.begin(), w.end());
        // merge duplicates just in case
        v.clear();
        for (auto &t: w) {
            if (!v.empty() && v.back().a==t.a && v.back().b==t.b) v.back().c += t.c;
            else v.push_back(t);
        }
    }

    // canonicalize: force non-balanced components with a > remaining target for non-balanced
    bool canon(vector<Triple>& ty, int &T, bool &anch) {
        sortClean(ty);
        while (true) {
            int B = 0;
            for (auto &t: ty) if (t.a==t.b) B += t.a * t.c;
            int R = T - B;
            if (R < 0) return false;
            int found = -1;
            for (int i=0;i<(int)ty.size();++i) {
                auto &t = ty[i];
                if (t.a==t.b) continue;
                if (t.a > R) { found = i; break; }
            }
            if (found == -1) break;
            auto t = ty[found];
            // all c components must choose b
            T -= t.b * t.c;
            anch = true;
            ty.erase(ty.begin()+found);
            int B2=0; for (auto &q: ty) if (q.a==q.b) B2+=q.a*q.c;
            if (T - B2 < 0) return false;
        }
        sortClean(ty);
        return true;
    }

    bool feasible(const vector<Triple>& ty, int T) {
        int B=0;
        for (auto &t: ty) if (t.a==t.b) B += t.a*t.c;
        int R=T-B;
        if (R<0) return false;
        vector<char> can(R+1,0); can[0]=1;
        for (auto &t: ty) {
            if (t.a==t.b) continue;
            vector<char> nc(R+1,0);
            for (int s=0;s<=R;s++) if (can[s]) {
                for (int k=0;k<=t.c;k++) {
                    int add = k*t.a + (t.c-k)*t.b;
                    if (s+add<=R) nc[s+add]=1;
                }
            }
            can.swap(nc);
        }
        return can[R];
    }

    // returns true if exactly one orientation vector and no balanced component
    bool isUnique(const vector<Triple>& ty, int T, bool anch) {
        for (auto &t: ty) if (t.a==t.b) return false;
        int R=T;
        vector<char> ways(R+1,0); ways[0]=1;
        for (auto &t: ty) {
            vector<char> nw(R+1,0);
            for (int s=0;s<=R;s++) if (ways[s]) {
                for (int k=0;k<=t.c;k++) {
                    int add = k*t.a + (t.c-k)*t.b;
                    if (s+add>R) continue;
                    int mult = (k==0 || k==t.c) ? 1 : 2;
                    if (mult>=2) nw[s+add]=2;
                    else {
                        if (nw[s+add]) nw[s+add]=2;
                        else nw[s+add]=1;
                    }
                }
            }
            ways.swap(nw);
        }
        return ways[R]==1;
    }

    string keyOf(const vector<Triple>& ty, int T, bool anch) {
        string s;
        s.reserve(ty.size()*4+1);
        for (auto &t: ty) {
            s.push_back((char)t.a);
            s.push_back((char)t.b);
            s.push_back((char)(t.c & 255));
            s.push_back((char)((t.c>>8)&255));
        }
        s.push_back((char)((T & 15) | (anch?16:0)));
        return s;
    }

    int V(vector<Triple> ty, int T, bool anch) {
        if (aborted) return 1000000;
        ++nodes;
        if ((nodes & 1023)==0) {
            if (nodes > nodeLimit) { aborted=true; return 1000000; }
            if (hasDeadline && chrono::steady_clock::now() > deadline) { aborted=true; return 1000000; }
        }
        if (!canon(ty, T, anch)) return 1000000;
        if (T < 0) return 1000000;
        if (!feasible(ty, T)) return 1000000;
        string key = keyOf(ty,T,anch);
        auto it = memo.find(key);
        if (it != memo.end()) return it->second.first;
        if (isUnique(ty,T,anch)) {
            Action done; done.kind=0;
            memo[key] = {0, done};
            return 0;
        }
        int best = 1000000;
        Action bestAct;

        // orient action
        if (anch) {
            for (int i=0;i<(int)ty.size();++i) {
                int a=ty[i].a, b=ty[i].b;
                vector<int> vals;
                if (a==b) vals.push_back(a);
                else { vals.push_back(a); vals.push_back(b); }
                int worst = -1;
                bool possible=false;
                for (int val: vals) {
                    if (val > T) continue;
                    vector<Triple> nt = ty;
                    removeOne(nt, i);
                    int nT = T - val;
                    bool nAnch = true;
                    bool ok = canon(nt, nT, nAnch);
                    if (!ok || nT<0) continue;
                    if (!feasible(nt,nT)) continue;
                    int r = 1 + V(nt,nT,nAnch);
                    if (r >= 500000) continue;
                    possible=true;
                    if (r > worst) worst = r;
                }
                if (possible && worst < best) {
                    best = worst;
                    bestAct = {1, a, b, 0, 0};
                }
            }
        }

        // merge actions
        int n = ty.size();
        for (int i=0;i<n;i++) {
            for (int j=i;j<n;j++) {
                if (i==j && ty[i].c<2) continue;
                int a1=ty[i].a, b1=ty[i].b;
                int a2=ty[j].a, b2=ty[j].b;
                vector<Triple> base = ty;
                // remove two
                if (i==j) {
                    base[i].c -= 2;
                    if (base[i].c==0) base.erase(base.begin()+i);
                } else {
                    // erase j first then i
                    base[j].c--;
                    if (base[j].c==0) base.erase(base.begin()+j);
                    base[i].c--;
                    if (base[i].c==0) base.erase(base.begin()+i);
                }
                vector<pair<int,int>> merges;
                auto normpair = [](int x,int y){ if(x<y) swap(x,y); return make_pair(x,y); };
                merges.push_back(normpair(a1+a2, b1+b2));
                auto m2 = normpair(a1+b2, b1+a2);
                if (m2 != merges[0]) merges.push_back(m2);
                int worst = -1;
                bool possible=false;
                for (auto [x,y]: merges) {
                    vector<Triple> nt = base;
                    addType(nt, x, y);
                    int nT = T;
                    bool nAnch = anch;
                    bool ok = canon(nt, nT, nAnch);
                    if (!ok || nT<0) continue;
                    if (!feasible(nt,nT)) continue;
                    int r = 1 + V(nt,nT,nAnch);
                    if (r >= 500000) continue;
                    possible=true;
                    if (r > worst) worst = r;
                    if (worst >= best) break;
                }
                if (possible && worst < best) {
                    best = worst;
                    bestAct = {2, a1, b1, a2, b2};
                }
            }
        }
        if (best >= 1000000) {
            // shouldn't happen for feasible nonunique state
            Action done; done.kind=0;
            memo[key] = {1000000, done};
            return 1000000;
        }
        memo[key] = {best, bestAct};
        return best;
    }

    Action solve(const vector<Triple>& tyIn, int T, bool anch, double seconds) {
        aborted=false;
        nodes=0;
        deadline = chrono::steady_clock::now() + chrono::duration_cast<chrono::steady_clock::duration>(chrono::duration<double>(seconds));
        hasDeadline=true;
        vector<Triple> ty=tyIn;
        int val = V(ty,T,anch);
        if (aborted || val>=500000) {
            Action fail; fail.kind=-1; return fail;
        }
        vector<Triple> c=tyIn; int cT=T; bool cA=anch;
        canon(c,cT,cA);
        string key=keyOf(c,cT,cA);
        auto it=memo.find(key);
        if (it!=memo.end()) return it->second.second;
        Action fail; fail.kind=-1; return fail;
    }
};

struct Solution {
    int N,M;
    vector<int> parent;
    vector<int> xr; // val[x] xor val[parent[x]]
    vector<array<int,2>> cnt; // parity counts at root
    vector<int> rootVal; // -1 unresolved, 0/1 resolved value of root
    vector<char> resolved;
    int T_rem;
    int anchor_coin; // 1-based coin known genuine (val 0), 0 if none
    MiniSolver mini;

    Solution(int n,int m):N(n),M(m) {
        parent.resize(N+1);
        xr.assign(N+1,0);
        cnt.assign(N+1,{0,0});
        rootVal.assign(N+1,-1);
        resolved.assign(N+1,0);
        for (int i=1;i<=N;i++){ parent[i]=i; cnt[i]={1,0}; }
        T_rem=M;
        anchor_coin=0;
    }

    pair<int,int> findp(int x) {
        if (parent[x]==x) return {x,0};
        auto pr = findp(parent[x]);
        int r=pr.first, p=pr.second;
        int np = xr[x] ^ p;
        parent[x]=r; xr[x]=np;
        return {r,np};
    }

    void askQuery(int x,int y,int &out) {
        cout << "? " << x << " " << y << endl;
        if (!(cin >> out)) exit(0);
    }

    void resolveRoot(int r,int rv) {
        if (resolved[r]) return;
        resolved[r]=1;
        rootVal[r]=rv;
        int fakes = (rv==0 ? cnt[r][1] : cnt[r][0]);
        T_rem -= fakes;
        if (anchor_coin==0) {
            // find a coin with value 0: parity == rv relative to r
            for (int i=1;i<=N;i++) {
                auto [ri,pi]=findp(i);
                if (ri==r && pi==rv) { anchor_coin=i; break; }
            }
        }
    }

    void normalize() {
        while (true) {
            int B=0;
            vector<int> roots;
            for (int i=1;i<=N;i++) if (parent[i]==i && !resolved[i]) {
                int c0=cnt[i][0], c1=cnt[i][1];
                if (c0==c1) B += c0;
                roots.push_back(i);
            }
            int R = T_rem - B;
            if (R<0) return;
            bool did=false;
            for (int r: roots) {
                int c0=cnt[r][0], c1=cnt[r][1];
                if (c0==c1) continue;
                int a=max(c0,c1), b=min(c0,c1);
                if (a>R) {
                    // larger class genuine
                    int rv = (c1>c0) ? 1 : 0; // if parity1 is larger/genuine, root value=1
                    resolveRoot(r,rv);
                    did=true;
                    break;
                }
            }
            if (!did) break;
        }
    }

    void addEdge(int x,int y,int rel) {
        auto [rx,px]=findp(x);
        auto [ry,py]=findp(y);
        if (rx==ry) return;
        int relroot = rel ^ px ^ py; // val[rx] xor val[ry]
        // attach smaller component
        int sx=cnt[rx][0]+cnt[rx][1];
        int sy=cnt[ry][0]+cnt[ry][1];
        if (sx < sy) { swap(rx,ry); /* relation symmetric xor */ }
        // attach ry under rx, xr[ry]=val[ry] xor val[rx] = relroot (same)
        parent[ry]=rx;
        xr[ry]=relroot;
        // update counts
        array<int,2> addc;
        // coin in ry parity p to ry => parity p xor relroot to rx
        addc[0] = cnt[ry][relroot];
        addc[1] = cnt[ry][relroot^1];
        cnt[rx][0]+=addc[0];
        cnt[rx][1]+=addc[1];
        // if ry was resolved? should not happen for unresolved merge; handle conservatively
        if (resolved[ry] && !resolved[rx]) {
            // transfer resolution
            resolved[rx]=1; rootVal[rx]=rootVal[ry]^relroot;
        }
        resolved[ry]=0;
    }

    void doMergeQuery(int x,int y) {
        int rel; askQuery(x,y,rel);
        addEdge(x,y,rel);
        normalize();
    }

    void orientWithAnchor(int coin) {
        // anchor_coin is known genuine (value0)
        int r; askQuery(coin, anchor_coin, r); // r = val[coin]
        auto [rc,pc]=findp(coin);
        if (resolved[rc]) return;
        int rv = r ^ pc;
        resolveRoot(rc,rv);
        normalize();
    }

    vector<int> activeRoots() {
        vector<int> v;
        for (int i=1;i<=N;i++) if (parent[i]==i && !resolved[i]) v.push_back(i);
        return v;
    }

    pair<int,int> typeOf(int r) {
        int c0=cnt[r][0], c1=cnt[r][1];
        return {max(c0,c1), min(c0,c1)};
    }

    bool isUniqueNow() {
        normalize();
        int B=0;
        vector<Triple> ty;
        for (int r=1;r<=N;r++) if (parent[r]==r && !resolved[r]) {
            int c0=cnt[r][0], c1=cnt[r][1];
            if (c0==c1) return false;
            int a=max(c0,c1), b=min(c0,c1);
            // aggregate
            bool found=false;
            for (auto &t: ty) if (t.a==a && t.b==b) { t.c++; found=true; break; }
            if (!found) ty.push_back({a,b,1});
        }
        int R=T_rem;
        vector<char> ways(R+1,0); ways[0]=1;
        for (auto &t: ty) {
            vector<char> nw(R+1,0);
            for (int s=0;s<=R;s++) if (ways[s]) {
                for (int k=0;k<=t.c;k++) {
                    int add=k*t.a+(t.c-k)*t.b;
                    if (s+add>R) continue;
                    int mult=(k==0||k==t.c)?1:2;
                    if (mult>=2) nw[s+add]=2;
                    else { if (nw[s+add]) nw[s+add]=2; else nw[s+add]=1; }
                }
            }
            ways.swap(nw);
        }
        return ways[R]==1;
    }

    void resolveUniqueAndOutput() {
        normalize();
        // collect types
        vector<Triple> ty;
        vector<int> roots=activeRoots();
        for (int r: roots) {
            int c0=cnt[r][0], c1=cnt[r][1];
            int a=max(c0,c1), b=min(c0,c1);
            bool found=false;
            for (auto &t: ty) if (t.a==a && t.b==b) { t.c++; found=true; break; }
            if (!found) ty.push_back({a,b,1});
        }
        sort(ty.begin(), ty.end());
        int nt=ty.size();
        // suffix achievable bool (only all-a or all-b choices)
        vector<vector<char>> suf(nt+1, vector<char>(T_rem+1,0));
        suf[nt][0]=1;
        for (int i=nt-1;i>=0;i--) {
            int A=ty[i].c*ty[i].a, Bv=ty[i].c*ty[i].b;
            for (int s=0;s<=T_rem;s++) if (suf[i+1][s]) {
                if (s+A<=T_rem) suf[i][s+A]=1;
                if (s+Bv<=T_rem) suf[i][s+Bv]=1;
            }
            if (suf[i][0]) {} // no-op
        }
        // Above recurrence direction wrong: build suffix from i+1 sums -> i sums is okay:
        // we need suf[i][sumNeeded] achievable using types i..; easier compute backward differently if needed
        // Recompute proper suffix DP: achievable sums using types i..nt-1
        vector<vector<char>> ach(nt+1, vector<char>(T_rem+1,0));
        ach[nt][0]=1;
        for (int i=nt-1;i>=0;i--) {
            int A=ty[i].c*ty[i].a, Bv=ty[i].c*ty[i].b;
            for (int s=0;s<=T_rem;s++) if (ach[i+1][s]) {
                if (s+A<=T_rem) ach[i][s+A]=1;
                if (s+Bv<=T_rem) ach[i][s+Bv]=1;
            }
        }
        int cur=T_rem;
        vector<int> choice(nt,0); // 0 all b (smaller fake), 1 all a (larger fake)
        for (int i=0;i<nt;i++) {
            int A=ty[i].c*ty[i].a, Bv=ty[i].c*ty[i].b;
            if (cur>=Bv && ach[i+1][cur-Bv]) choice[i]=0;
            else if (cur>=A && ach[i+1][cur-A]) choice[i]=1;
            else { // shouldn't happen
                choice[i]=0;
            }
            cur -= (choice[i]==0 ? Bv : A);
        }
        // resolve roots
        for (int r: roots) {
            int c0=cnt[r][0], c1=cnt[r][1];
            int a=max(c0,c1), b=min(c0,c1);
            int idx=-1;
            for (int i=0;i<nt;i++) if (ty[i].a==a && ty[i].b==b) { idx=i; break; }
            int targetFakeClass = (choice[idx]==1 ? a : b);
            int rv;
            if (c0==targetFakeClass) rv=1;
            else rv=0;
            resolveRoot(r,rv);
        }
        normalize();
        outputAnswer();
    }

    void outputAnswer() {
        // ensure all roots resolved
        normalize();
        vector<int> ans;
        for (int i=1;i<=N;i++) {
            auto [r,p]=findp(i);
            if (!resolved[r]) {
                // should not happen if unique; but if it does, try? fallback: should not
                // leave unresolved -> cannot output correctly; abort
            }
            int val = p ^ (resolved[r] ? rootVal[r] : 0);
            if (val==1) ans.push_back(i);
        }
        // If count mismatch, still output first M? Should not happen.
        if ((int)ans.size()!=M) {
            // try to trim/pad not desirable; but keep protocol
            while ((int)ans.size()>M) ans.pop_back();
        }
        cout << "!";
        for (int x: ans) cout << " " << x;
        cout << endl;
        exit(0);
    }

    Action fallbackAction(const vector<int>& roots, bool anchor) {
        if (anchor) {
            // prefer balanced
            for (int r: roots) if (cnt[r][0]==cnt[r][1]) {
                auto [a,b]=typeOf(r);
                return {1,a,b,0,0};
            }
            auto [a,b]=typeOf(roots[0]);
            return {1,a,b,0,0};
        } else {
            // merge two roots
            if (roots.size()>=2) {
                auto [a1,b1]=typeOf(roots[0]);
                auto [a2,b2]=typeOf(roots[1]);
                return {2,a1,b1,a2,b2};
            }
            // only one unresolved and no anchor: if resolved coins exist anchor should be nonzero; 
            // shouldn't happen
            auto [a,b]=typeOf(roots[0]);
            return {1,a,b,0,0};
        }
    }

    void finishResidual() {
        while (true) {
            normalize();
            if (isUniqueNow()) {
                resolveUniqueAndOutput();
                return;
            }
            vector<int> roots=activeRoots();
            if (roots.empty()) {
                // if no unresolved but not unique? T_rem must0
                outputAnswer();
                return;
            }
            vector<Triple> ty;
            for (int r: roots) {
                auto [a,b]=typeOf(r);
                bool found=false;
                for (auto &t: ty) if (t.a==a && t.b==b) { t.c++; found=true; break; }
                if (!found) ty.push_back({a,b,1});
            }
            sort(ty.begin(), ty.end());
            bool anch = (anchor_coin!=0);
            Action act = mini.solve(ty, T_rem, anch, 1.5);
            if (act.kind <= 0) {
                act = fallbackAction(roots, anch);
            }
            if (act.kind==1) {
                // orient a component of type (a1,b1)
                int chosen=-1;
                for (int r: roots) {
                    auto [a,b]=typeOf(r);
                    if (a==act.a1 && b==act.b1) { chosen=r; break; }
                }
                if (chosen==-1) {
                    act=fallbackAction(roots,anch);
                    if (act.kind==1) {
                        chosen=-1;
                        for (int r: roots) {
                            auto [a,b]=typeOf(r);
                            if (a==act.a1 && b==act.b1) { chosen=r; break; }
                        }
                    }
                }
                if (chosen!=-1) {
                    if (anchor_coin==0) {
                        // cannot orient; fallback merge
                        Action fb=fallbackAction(roots,false);
                        if (fb.kind==2) {
                            int r1=-1,r2=-1;
                            for (int r: roots) {
                                auto [a,b]=typeOf(r);
                                if (r1==-1 && a==fb.a1 && b==fb.b1) { r1=r; continue; }
                                if (a==fb.a2 && b==fb.b2 && r!=r1) { r2=r; break; }
                            }
                            if (r1!=-1 && r2!=-1) doMergeQuery(r1,r2);
                            else outputAnswer();
                        } else outputAnswer();
                    } else {
                        orientWithAnchor(chosen);
                    }
                } else outputAnswer();
            } else if (act.kind==2) {
                int r1=-1,r2=-1;
                for (int r: roots) {
                    auto [a,b]=typeOf(r);
                    if (r1==-1 && a==act.a1 && b==act.b1) { r1=r; continue; }
                    if (a==act.a2 && b==act.b2 && r!=r1) { r2=r; break; }
                }
                if (r1==-1 || r2==-1) {
                    Action fb=fallbackAction(roots,anch);
                    if (fb.kind==2) {
                        r1=roots[0]; r2=roots[1];
                    } else {
                        // orient fallback
                        if (anchor_coin!=0) orientWithAnchor(roots[0]);
                        else outputAnswer();
                        continue;
                    }
                }
                if (r1==r2) {
                    // need another
                    for (int r: roots) if (r!=r1) { r2=r; break; }
                }
                if (r1!=r2) doMergeQuery(r1,r2);
                else outputAnswer();
            } else {
                // done but not unique: fallback
                Action fb=fallbackAction(roots,anch);
                if (fb.kind==2 && roots.size()>=2) doMergeQuery(roots[0],roots[1]);
                else if (anchor_coin!=0) orientWithAnchor(roots[0]);
                else outputAnswer();
            }
        }
    }

    void orientAllBalanced() {
        while (true) {
            normalize();
            int target=-1;
            for (int r=1;r<=N;r++) if (parent[r]==r && !resolved[r] && cnt[r][0]==cnt[r][1]) {
                target=r; break;
            }
            if (target==-1) break;
            if (anchor_coin==0) break;
            orientWithAnchor(target);
        }
    }

    // build groups of mixed pairs/singles with target R
    // leave e pairs and s=2e+s=R singles; remaining components grouped into sizes >=R+1
    void buildMixtureGroups(int R, int e, int s) {
        vector<int> pairRoots, singleRoots;
        for (int r=1;r<=N;r++) if (parent[r]==r && !resolved[r]) {
            auto [a,b]=typeOf(r);
            if (a==2 && b==0) pairRoots.push_back(r);
            else if (a==1 && b==0) singleRoots.push_back(r);
        }
        if ((int)pairRoots.size()<e || (int)singleRoots.size()<s) return;
        // leave last e pairs and last s singles
        pairRoots.resize(pairRoots.size()-e);
        singleRoots.resize(singleRoots.size()-s);
        int P_used=pairRoots.size(), S_used=singleRoots.size();
        int covered=2*P_used+S_used;
        int minSize=R+1;
        int G = covered / minSize;
        if (G<=0) return;
        vector<int> sizes(G, minSize);
        int rem = covered - G*minSize;
        sizes[G-1] += rem;
        vector<int> sCnt(G), pCnt(G);
        int minSum=0;
        for (int i=0;i<G;i++){ sCnt[i]=sizes[i]%2; minSum+=sCnt[i]; pCnt[i]=(sizes[i]-sCnt[i])/2; }
        int extra = S_used - minSum;
        if (extra<0 || (extra%2)!=0) return;
        for (int i=0;i<G && extra>0;i++) {
            while (sCnt[i]+2<=sizes[i] && extra>=2) {
                sCnt[i]+=2; pCnt[i]--; extra-=2;
            }
        }
        if (extra!=0) return;
        int pi=0, si=0;
        for (int g=0; g<G; g++) {
            vector<int> coins;
            for (int k=0;k<pCnt[g] && pi<P_used;k++) coins.push_back(pairRoots[pi++]);
            for (int k=0;k<sCnt[g] && si<S_used;k++) coins.push_back(singleRoots[si++]);
            if (coins.empty()) continue;
            int baseCoin=-1;
            for (int c: coins) {
                auto [rc,pc]=findp(c);
                if (resolved[rc]) continue;
                if (baseCoin==-1) { baseCoin=c; continue; }
                auto [rb,pb]=findp(baseCoin);
                if (rb==rc) continue;
                if (resolved[rb]) {
                    if (anchor_coin!=0) orientWithAnchor(c);
                    continue;
                }
                if (resolved[rc]) continue;
                doMergeQuery(baseCoin, c);
            }
            // early check uniqueness? only if no balanced
            bool hasBal=false;
            if (anchor_coin!=0) {
                for (int r=1;r<=N;r++) if (parent[r]==r && !resolved[r] && cnt[r][0]==cnt[r][1]) { hasBal=true; break; }
            } else {
                for (int r=1;r<=N;r++) if (parent[r]==r && !resolved[r] && cnt[r][0]==cnt[r][1]) { hasBal=true; break; }
            }
            if (!hasBal && isUniqueNow()) {
                resolveUniqueAndOutput();
                return;
            }
        }
    }

    // build groups from same-pairs only (Option B), leaving e pairs, target R (even)
    void buildPairGroups(int R, int e) {
        vector<int> pairRoots;
        for (int r=1;r<=N;r++) if (parent[r]==r && !resolved[r]) {
            auto [a,b]=typeOf(r);
            if (a==2 && b==0) pairRoots.push_back(r);
        }
        if ((int)pairRoots.size()<e) return;
        pairRoots.resize(pairRoots.size()-e);
        int P_used=pairRoots.size();
        int k_min = R/2 + 1; // number of pairs per group, 2*k > R
        if (k_min<1) k_min=1;
        int G = P_used / k_min;
        if (G<=0) return;
        vector<int> kcnt(G, k_min);
        int rem = P_used - G*k_min;
        kcnt[G-1] += rem;
        int pi=0;
        for (int g=0; g<G; g++) {
            vector<int> coins;
            for (int k=0;k<kcnt[g] && pi<P_used;k++) coins.push_back(pairRoots[pi++]);
            if (coins.empty()) continue;
            int baseCoin=-1;
            for (int c: coins) {
                auto [rc,pc]=findp(c);
                if (resolved[rc]) continue;
                if (baseCoin==-1) { baseCoin=c; continue; }
                auto [rb,pb]=findp(baseCoin);
                if (rb==rc) continue;
                if (resolved[rb]) {
                    if (anchor_coin!=0) orientWithAnchor(c);
                    continue;
                }
                if (resolved[rc]) continue;
                doMergeQuery(baseCoin, c);
            }
            // if anchor exists, we may leave balanced to residual; check uniqueness false if balanced
            bool hasBal=false;
            for (int r=1;r<=N;r++) if (parent[r]==r && !resolved[r] && cnt[r][0]==cnt[r][1]) { hasBal=true; break; }
            if (!hasBal && isUniqueNow()) {
                resolveUniqueAndOutput();
                return;
            }
        }
    }

    void finishAllMixed() {
        // all fakes should be accounted by balanced mixed pairs; normalize should give anchor
        normalize();
        if (anchor_coin==0) {
            // try to resolve any nonbalanced comp? normalize should have forced if T_rem==sum balanced
            // fallback: find any coin outside balanced? If two coins pair? We can just call residual
            finishResidual();
            return;
        }
        // orient all balanced components (these are mixed pairs)
        while (true) {
            normalize();
            int target=-1;
            for (int r=1;r<=N;r++) if (parent[r]==r && !resolved[r] && cnt[r][0]==cnt[r][1]) { target=r; break; }
            if (target==-1) break;
            orientWithAnchor(target);
        }
        normalize();
        if (isUniqueNow()) resolveUniqueAndOutput();
        else finishResidual();
    }

    void solve() {
        if (M==0) {
            cout << "!"; for(int i=0;i<0;i++){} cout << endl; exit(0);
        }
        if (M==1) {
            // optimal pairing for M=1
            int idx=1;
            while (idx+1<=N) {
                int r; askQuery(idx,idx+1,r);
                if (r==1) {
                    // one of them is fake, all others are genuine
                    int other = -1;
                    if (idx+2<=N) other = idx+2;
                    else if (idx-1>=1) other = idx-1;
                    if (other!=-1) {
                        int r2; askQuery(idx,other,r2);
                        int fake = (r2==1)? idx : idx+1;
                        cout << "! " << fake << endl; exit(0);
                    } else {
                        cout << "! " << idx << endl; exit(0);
                    }
                }
                idx+=2;
            }
            if (idx<=N) { cout << "! " << idx << endl; exit(0); }
            exit(0);
        }
        // Generic constraints N=1000 M=10 path
        int Gopt = (N - M) / (M + 1);
        int Kmax = Gopt * ((M + 1) / 2);
        if (Kmax > N/2) Kmax = N/2;

        int pairsDone=0;
        int m_mixed=0;
        int nextCoin=1;
        // Phase P1: pair until Kmax or m_mixed==M
        while (pairsDone < Kmax && nextCoin+1 <= N) {
            int x=nextCoin, y=nextCoin+1;
            nextCoin += 2;
            int rel; askQuery(x,y,rel);
            addEdge(x,y,rel);
            normalize();
            if (rel==1) m_mixed++;
            pairsDone++;
            if (m_mixed==M) {
                finishAllMixed();
                return;
            }
        }
        bool switchedGrouping=false;
        if (pairsDone >= Kmax && m_mixed == 0) {
            // Option A: mixture grouping with target M
            // choose leftover e=1 pair and s=M-2 singles if feasible, else other
            int R=M;
            // pick e that is feasible and preferred small (1)
            int chosenE=-1, chosenS=-1;
            vector<int> pairRoots, singleRoots;
            for (int r=1;r<=N;r++) if (parent[r]==r && !resolved[r]) {
                auto [a,b]=typeOf(r);
                if (a==2 && b==0) pairRoots.push_back(r);
                else if (a==1 && b==0) singleRoots.push_back(r);
            }
            for (int e=1; e<=R/2; e++) {
                int s=R-2*e;
                if (e<=(int)pairRoots.size() && s<=(int)singleRoots.size()) { chosenE=e; chosenS=s; break; }
            }
            if (chosenE==-1) {
                for (int e=0; e<=R/2; e++) {
                    int s=R-2*e;
                    if (e<=(int)pairRoots.size() && s<=(int)singleRoots.size()) { chosenE=e; chosenS=s; break; }
                }
            }
            if (chosenE==-1) { chosenE=0; chosenS=min(R,(int)singleRoots.size()); }
            buildMixtureGroups(R, chosenE, chosenS);
            // after grouping, either unique output or residual
            if (isUniqueNow()) { resolveUniqueAndOutput(); return; }
            finishResidual();
            return;
        }
        // Phase P2: pair remaining coins
        while (nextCoin+1 <= N) {
            int x=nextCoin, y=nextCoin+1;
            nextCoin += 2;
            int rel; askQuery(x,y,rel);
            addEdge(x,y,rel);
            normalize();
            if (rel==1) m_mixed++;
            pairsDone++;
            if (m_mixed==M) {
                finishAllMixed();
                return;
            }
        }
        // All coins paired, m_mixed < M (must be even)
        int B=0;
        for (int r=1;r<=N;r++) if (parent[r]==r && !resolved[r] && cnt[r][0]==cnt[r][1]) B += cnt[r][0];
        int R = T_rem - B; // remaining target among nonbalanced (same-pairs)
        // Orienting balanced mixed pairs can be left to residual; group same-pairs
        if (R >= 2) {
            int e = R/2;
            buildPairGroups(R, e);
        }
        if (isUniqueNow()) { resolveUniqueAndOutput(); return; }
        finishResidual();
    }
};

int main(){
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int N,M;
    if (!(cin >> N >> M)) return 0;
    Solution sol(N,M);
    sol.solve();
    return 0;
}

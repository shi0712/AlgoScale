#include <bits/stdc++.h>
using namespace std;

static bool blackCell[1001][1001];

// 1D line-game solver for horizon <=5, local window offsets -6..6
static const int OFF=6, WSZ=13;
// memo[loIdx][mask][posIdx][t] ; lo in [-6,0] -> idx lo+6 (0..6)
static int8_t memo[7][1<<WSZ][11][6];
static bool memoInit[7][1<<WSZ][11][6];

static inline int bitoff(int off){ return 1<<(off+OFF); }

bool canWin(int mask, int pos, int t, int lo){
    // lo is lower bound offset for tangent coordinate/marks (clamped to >=-6)
    if (lo < -6) lo = -6;
    int pidx = pos + 5;
    // pos should be in [-5,5]
    if (pidx < 0 || pidx > 10) return false;
    if (memoInit[lo+6][mask][pidx][t]) return memo[lo+6][mask][pidx][t];
    bool ans=false;
    int lo_m = lo;
    const int HI = 100000; // effectively unbounded upper within window
    for (int m=lo_m; m<=6 && !ans; ++m){
        int nm = mask | bitoff(m);
        if (t==1){
            bool ok=true;
            for (int d=pos-1; d<=pos+1; ++d){
                if (d < lo || d > HI) continue; // invalid coordinate cannot be landed on
                if (d < -6 || d > 6){ ok=false; break; }
                if (!(nm & bitoff(d))){ ok=false; break; }
            }
            if (ok) ans=true;
        } else {
            bool ok=true;
            for (int dy=-1; dy<=1; ++dy){
                int np = pos + dy;
                if (np < lo || np > HI) continue;
                if (np < -5 || np > 5){ ok=false; break; }
                if (!canWin(nm, np, t-1, lo)){ ok=false; break; }
            }
            if (ok) ans=true;
        }
    }
    memoInit[lo+6][mask][pidx][t]=true;
    memo[lo+6][mask][pidx][t]=ans?1:0;
    return ans;
}

// choose offset m for current tangent coord 'coord' with horizon t (1..5)
// returns pair<bool,int> offset
pair<bool,int> chooseOffset(int mask, int t, int coord){
    int lo = 1 - coord;
    if (lo < -6) lo = -6;
    // try unmarked offsets first (still must be a winning move)
    const int HI = 100000;
    for (int pass=0; pass<2; ++pass){
        for (int m=lo; m<=6; ++m){
            bool isMarked = (mask & bitoff(m)) != 0;
            if (pass==0 && isMarked) continue;
            if (pass==1 && !isMarked) continue;
            int nm = mask | bitoff(m);
            bool ok=true;
            if (t==1){
                for (int d=-1; d<=1; ++d){
                    int dd = d; // pos=0
                    if (dd < lo || dd > HI) continue;
                    if (!(nm & bitoff(dd))){ ok=false; break; }
                }
            } else {
                for (int dy=-1; dy<=1; ++dy){
                    int np = dy;
                    if (np < lo || np > HI) continue;
                    if (!canWin(nm, np, t-1, lo)){ ok=false; break; }
                }
            }
            if (ok) return {true,m};
        }
    }
    return {false,0};
}

struct CutInfo { int type; int pos; }; // type 0 vertical col, 1 horizontal row; pos 1..w/h
static int dp[45][45];
static CutInfo ci[45][45];

void precomputeDP(){
    memset(dp,0,sizeof(dp));
    for (int w=0; w<=42; ++w) for (int h=0; h<=42; ++h){
        if (w==0 || h==0){ dp[w][h]=0; ci[w][h]={0,0}; }
    }
    for (int w=1; w<=42; ++w){
        for (int h=1; h<=42; ++h){
            if (w==1 && h==1){ dp[w][h]=0; ci[w][h]={0,0}; continue; }
            int best=1e9; CutInfo bc={0,0};
            for (int c=1;c<=w;++c){
                int cost = h + max(dp[c-1][h], dp[w-c][h]);
                if (cost < best || (cost==best && 0)){ best=cost; bc={0,c}; }
            }
            for (int r=1;r<=h;++r){
                int cost = w + max(dp[w][r-1], dp[w][h-r]);
                if (cost < best){ best=cost; bc={1,r}; }
            }
            dp[w][h]=best; ci[w][h]=bc;
        }
    }
}

int main(){
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int sx, sy;
    if (!(cin>>sx>>sy)) return 0;
    int A = sx + 12;
    int B = sy + 12;
    // guard cells: top arm row y=B, x=A-6..A (7 cells)
    vector<pair<int,int>> guard;
    for (int x=A-6; x<=A; ++x) guard.push_back({x,B});
    // ensure 13
    int rx=sx, ry=sy;

    // mode: 0 none, 1 right plan, 2 right maint, 3 top plan, 4 top maint
    int mode=0, rem=0;
    int turn=0;
    precomputeDP();

    auto isOuter = [&](int x,int y)->bool{
        if (y==B && x>=1 && x<=A) return true;
        if (x==A && y>=1 && y<=B-1) return true;
        return false;
    };
    auto outerSealed = [&]()->bool{
        for (int x=1;x<=A;++x) if (!blackCell[x][B]) return false;
        for (int y=1;y<=B-1;++y) if (!blackCell[A][y]) return false;
        return true;
    };
    auto findFreeOuter = [&]()->pair<int,int>{
        for (int x=1;x<=A;++x) if (!blackCell[x][B]) return {x,B};
        for (int y=1;y<=B-1;++y) if (!blackCell[A][y]) return {A,y};
        return {1,1};
    };
    auto localMaskWall = [&](bool rightSide, int coord)->int{
        int mask=0;
        for (int off=-6; off<=6; ++off){
            int c = coord + off;
            bool bl;
            if (rightSide){
                bl = (c>=1 && c<=1000) ? blackCell[A][c] : false;
            } else {
                bl = (c>=1 && c<=1000) ? blackCell[c][B] : false;
            }
            if (bl) mask |= bitoff(off);
        }
        return mask;
    };

    bool sealed=false;
    bool finalWaiting=false;

    // kill phase state
    int xl=1, xr=A-1, yl=1, yr=B-1;
    vector<pair<int,int>> cutCells;
    int cutType=0, cutPos=0;
    bool cutting=false;

    while (true){
        turn++;
        int mx, my;
        if (!sealed){
            // Choose mark
            bool chosen=false;
            if (turn <= (int)guard.size()){
                mx = guard[turn-1].first; my = guard[turn-1].second;
                if (!blackCell[mx][my]) chosen=true;
            }
            if (!chosen){
                int dx = A - rx;
                int dy = B - ry;
                if (dx<=5){
                    if (mode!=1 && mode!=2){ mode=1; rem=dx; }
                    if (mode==1 && rem<=0){ mode=2; }
                    if (mode==1){
                        int mask = localMaskWall(true, ry);
                        auto res = chooseOffset(mask, rem, ry);
                        if (res.first){
                            int ty = ry + res.second;
                            if (ty>=1 && ty<=1000 && !blackCell[A][ty]){
                                mx=A; my=ty; chosen=true;
                            }
                        }
                        rem--;
                        if (rem<=0) mode=2;
                    } else if (mode==2){
                        for (int yy=ry-1; yy<=ry+1; ++yy){
                            if (yy<1 || yy>1000) continue;
                            if (!blackCell[A][yy]){
                                mx=A; my=yy; chosen=true; break;
                            }
                        }
                    }
                } else if (dy<=5){
                    if (mode!=3 && mode!=4){ mode=3; rem=dy; }
                    if (mode==3 && rem<=0){ mode=4; }
                    if (mode==3){
                        int mask = localMaskWall(false, rx);
                        auto res = chooseOffset(mask, rem, rx);
                        if (res.first){
                            int tx = rx + res.second;
                            if (tx>=1 && tx<=1000 && !blackCell[tx][B]){
                                mx=tx; my=B; chosen=true;
                            }
                        }
                        rem--;
                        if (rem<=0) mode=4;
                    } else if (mode==4){
                        for (int xx=rx-1; xx<=rx+1; ++xx){
                            if (xx<1 || xx>1000) continue;
                            if (!blackCell[xx][B]){
                                mx=xx; my=B; chosen=true; break;
                            }
                        }
                    }
                } else {
                    mode=0; rem=0;
                }
            }
            if (!chosen){
                // free mark: outer boundary first
                auto p = findFreeOuter();
                mx=p.first; my=p.second;
            }
            // validate chosen is unmarked? If target already black (e.g. guard?) choose free
            if (blackCell[mx][my]){
                auto p = findFreeOuter();
                mx=p.first; my=p.second;
            }
            blackCell[mx][my]=true;
            cout << mx << ' ' << my << endl;
            // read robot
            int nrx,nry;
            if (!(cin>>nrx>>nry)) return 0;
            if (nrx==0 && nry==0) return 0;
            rx=nrx; ry=nry;
            if (outerSealed()){
                sealed=true;
                xl=1; xr=A-1; yl=1; yr=B-1; cutting=false; cutCells.clear();
            }
        } else {
            // kill phase
            int w = xr-xl+1, h = yr-yl+1;
            if (w<=1 && h<=1){
                // robot trapped at sole cell; mark current cell / any cell
                mx=rx; my=ry;
                if (mx<1||mx>1000||my<1||my>1000){mx=1;my=1;}
                blackCell[mx][my]=true;
                cout << mx << ' ' << my << endl;
                int nrx,nry;
                if (!(cin>>nrx>>nry)) return 0;
                if (nrx==0 && nry==0) return 0;
                rx=nrx; ry=nry;
                continue;
            }
            if (!cutting){
                CutInfo info = ci[w][h];
                cutType=info.type; cutPos=info.pos;
                cutCells.clear();
                if (cutType==0){
                    int col = xl + cutPos - 1;
                    for (int y=yl; y<=yr; ++y) cutCells.push_back({col,y});
                } else {
                    int row = yl + cutPos - 1;
                    for (int x=xl; x<=xr; ++x) cutCells.push_back({x,row});
                }
                cutting=true;
            }
            // output next cut cell
            auto cell = cutCells.back(); cutCells.pop_back();
            mx=cell.first; my=cell.second;
            blackCell[mx][my]=true;
            cout << mx << ' ' << my << endl;
            int nrx,nry;
            if (!(cin>>nrx>>nry)) return 0;
            if (nrx==0 && nry==0) return 0;
            rx=nrx; ry=nry;
            if (cutCells.empty()){
                cutting=false;
                // update rectangle using robot new position
                if (cutType==0){
                    int col = xl + cutPos - 1;
                    if (rx < col){ xr = col-1; }
                    else { xl = col+1; }
                } else {
                    int row = yl + cutPos - 1;
                    if (ry < row){ yr = row-1; }
                    else { yl = row+1; }
                }
            }
        }
    }
    return 0;
}

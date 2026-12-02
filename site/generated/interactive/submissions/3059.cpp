#include <bits/stdc++.h>
using namespace std;
typedef long long ll;
const ll NEG = -(1LL<<60);

ll query(int l, int r) {
    printf("? %d %d\n", l, r);
    fflush(stdout);
    ll x;
    (void)scanf("%lld", &x);
    return x;
}

struct DSU {
    vector<int> parent, rank;
    vector<ll> diff;
    DSU(int n): parent(n), rank(n,0), diff(n,0) {
        iota(parent.begin(), parent.end(), 0);
    }
    pair<int,ll> find(int x) {
        if (parent[x] == x) return {x, 0};
        auto [r, d] = find(parent[x]);
        diff[x] += d;
        parent[x] = r;
        return {parent[x], diff[x]};
    }
    bool unite(int x, int y, ll d) {
        auto [rx, dx] = find(x);
        auto [ry, dy] = find(y);
        if (rx == ry) {
            return (dy - dx == d);
        }
        if (rank[rx] < rank[ry]) {
            parent[rx] = ry;
            diff[rx] = dy - dx - d;
        } else {
            parent[ry] = rx;
            diff[ry] = dx - dy + d;
            if (rank[rx] == rank[ry]) rank[rx]++;
        }
        return true;
    }
};

int main() {
    int n;
    (void)scanf("%d", &n);
    vector<ll> p(n);
    for (int i=0;i<n;i++) {
        p[i] = query(i+1, i+1);
    }
    struct Block { int l, r; ll w; };
    vector<Block> blocks;
    int i=0;
    while (i<n) {
        if (p[i] > 0) {
            int j=i; ll s=0;
            while (j<n && p[j]>0) { s+=p[j]; j++; }
            blocks.push_back({i, j-1, s});
            i=j;
        } else i++;
    }
    int m = blocks.size();
    vector<ll> b(n, 0);
    if (m==0) {
        printf("! ");
        for (int i=0;i<n;i++) printf("%lld ", b[i]);
        printf("\n"); fflush(stdout);
        return 0;
    }
    vector<ll> pref(m+1,0);
    for (int i=0;i<m;i++) pref[i+1]=pref[i]+blocks[i].w;
    vector<ll> F(m*m, -1);
    auto getF = [&](int x, int y) -> ll {
        if (F[x*m+y] != -1) return F[x*m+y];
        ll val = query(blocks[x].l+1, blocks[y].r+1);
        F[x*m+y] = val;
        return val;
    };
    vector<vector<ll>> D(m, vector<ll>(m, 0));
    for (int x=0;x<m;x++) {
        for (int y=x;y<m;y++) {
            ll W = pref[y+1]-pref[x];
            D[x][y] = W - getF(x,y);
        }
    }
    DSU dsu(m);
    for (int x=0;x<m;x++) {
        for (int y=x+1;y<m;y++) {
            ll left = (x+1<=y) ? getF(x+1,y) : -1;
            ll right = (x<=y-1) ? getF(x,y-1) : -1;
            if (getF(x,y) > left && getF(x,y) > right) {
                dsu.unite(x, y, D[x][y]);
            }
        }
    }
    vector<int> comp(m);
    vector<ll> pot(m);
    unordered_map<int,int> root_id;
    int K=0;
    for (int i=0;i<m;i++) {
        auto [r, d] = dsu.find(i);
        if (root_id.find(r) == root_id.end()) root_id[r] = K++;
        comp[i] = root_id[r];
        pot[i] = d;
    }
    vector<vector<ll>> maxW(K, vector<ll>(K, NEG));
    for (int x=0;x<m;x++) {
        for (int y=x+1;y<m;y++) {
            int u = comp[x], v = comp[y];
            ll w = D[x][y] - pot[y] + pot[x];
            if (w > maxW[u][v]) maxW[u][v] = w;
        }
    }
    vector<ll> C(K, 0);
    vector<bool> inq(K, false);
    queue<int> q;
    for (int i=0;i<K;i++) { q.push(i); inq[i]=true; }
    while (!q.empty()) {
        int u = q.front(); q.pop(); inq[u]=false;
        for (int v=0;v<K;v++) {
            if (maxW[u][v] != NEG && C[u] + maxW[u][v] > C[v]) {
                C[v] = C[u] + maxW[u][v];
                if (!inq[v]) { q.push(v); inq[v]=true; }
            }
        }
    }
    ll shift = C[comp[0]];
    for (int i=0;i<K;i++) C[i] -= shift;
    vector<ll> Ct(m);
    for (int i=0;i<m;i++) Ct[i] = C[comp[i]] + pot[i];
    vector<ll> c(m-1);
    for (int t=0;t<m-1;t++) c[t] = Ct[t+1] - Ct[t];
    for (int idx=0; idx<m; idx++) {
        for (int i=blocks[idx].l; i<=blocks[idx].r; i++) b[i] = p[i];
    }
    for (int t=0;t<m-1;t++) {
        if (c[t] != 0) {
            int l = blocks[t].r + 1;
            b[l] = -c[t];
        }
    }
    printf("! ");
    for (int i=0;i<n;i++) printf("%lld ", b[i]);
    printf("\n"); fflush(stdout);
    return 0;
}

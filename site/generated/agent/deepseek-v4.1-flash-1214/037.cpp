#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using ull = unsigned long long;

struct Interval { ll l, r; };

struct Node {
    int l, r;
    ull h;
};

static ull splitmix64(ull x) {
    x += 0x9e3779b97f4a7c15ULL;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
    return x ^ (x >> 31);
}

struct PersistentMultiset {
    vector<Node> tr;
    vector<ull> rnd;

    void init(int M, ull seed) {
        tr.clear();
        tr.push_back({0, 0, 0});
        rnd.resize(M);
        for (int i = 0; i < M; ++i) {
            rnd[i] = splitmix64(seed + (ull)i * 0x9e3779b97f4a7c15ULL);
        }
    }

    void reserveNodes(size_t n) {
        if (tr.capacity() < n) tr.reserve(n);
    }

    int update(int old, int lo, int hi, int pos, ull add) {
        int cur = (int)tr.size();
        Node tmp = tr[old];
        tr.push_back(tmp);
        tr[cur].h += add;
        if (lo == hi) {
            tr[cur].l = tr[old].l + 1;
            return cur;
        }
        int mid = lo + (hi - lo) / 2;
        if (pos <= mid) {
            int child = update(tr[old].l, lo, mid, pos, add);
            tr[cur].l = child;
        } else {
            int child = update(tr[old].r, mid + 1, hi, pos, add);
            tr[cur].r = child;
        }
        return cur;
    }

    // Compares (multiset a + one element at rank ra) with
    //          (multiset b + one element at rank rb).
    // Returns +1 if first is lexicographically larger (sorted descending),
    // -1 if second is larger, 0 if equal.
    int comparePlus(int a, int b, int ra, int rb, int M) const {
        int lo = 0, hi = M - 1;
        while (lo < hi) {
            int mid = lo + (hi - lo) / 2;
            int ar = tr[a].r;
            int br = tr[b].r;
            ull ha = tr[ar].h + (ra > mid ? rnd[ra] : 0ULL);
            ull hb = tr[br].h + (rb > mid ? rnd[rb] : 0ULL);
            if (ha != hb) {
                a = ar;
                b = br;
                if (ra <= mid) ra = -1;
                if (rb <= mid) rb = -1;
                lo = mid + 1;
            } else {
                int al = tr[a].l;
                int bl = tr[b].l;
                a = al;
                b = bl;
                if (ra > mid) ra = -1;
                if (rb > mid) rb = -1;
                hi = mid;
            }
        }
        ll ca = (ll)tr[a].l + (ra == lo ? 1 : 0);
        ll cb = (ll)tr[b].l + (rb == lo ? 1 : 0);
        if (ca > cb) return 1;
        if (ca < cb) return -1;
        return 0;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int T;
    cin >> T;
    ull seed = (ull)chrono::steady_clock::now().time_since_epoch().count();

    vector<ll> answer;
    PersistentMultiset pms; // reused for each path

    for (int tc = 0; tc < T; ++tc) {
        int n, m;
        cin >> n >> m;
        int N = n + m;
        vector<ll> L(N), R(N);
        for (int i = 0; i < n; ++i) {
            ll l, r;
            cin >> l >> r;
            L[i] = l; R[i] = r;
        }
        for (int j = 0; j < m; ++j) {
            ll l, r;
            cin >> l >> r;
            L[n + j] = l; R[n + j] = r;
        }

        vector<char> deleted(N, 0);
        vector<pair<int,int>> crossEdges;
        crossEdges.reserve(N);

        // Enumerate all overlapping pairs of opposite columns.
        int i = 0, j = 0;
        while (i < n && j < m) {
            int ida = i;
            int idb = n + j;
            ll la = L[ida], ra = R[ida];
            ll lb = L[idb], rb = R[idb];
            if (ra < lb) { ++i; continue; }
            if (rb < la) { ++j; continue; }

            // They overlap.
            if (la < lb && ra < rb) {
                crossEdges.push_back({ida, idb});
            } else if (lb < la && rb < ra) {
                crossEdges.push_back({idb, ida});
            } else {
                // Containment (possibly equality).
                if (la <= lb && rb <= ra) {
                    deleted[idb] = 1;
                } else {
                    deleted[ida] = 1;
                }
            }

            if (ra < rb) ++i;
            else if (rb < ra) ++j;
            else { ++i; ++j; }
        }

        // Build active graph (should be a disjoint union of paths).
        vector<array<int,2>> adj(N);
        vector<int> deg(N, 0);
        for (int id = 0; id < N; ++id) adj[id] = {-1, -1};
        for (auto [a, b] : crossEdges) {
            if (deleted[a] || deleted[b]) continue;
            adj[a][deg[a]++] = b;
            adj[b][deg[b]++] = a;
        }

        vector<char> vis(N, 0);
        auto solvePath = [&](const vector<int>& ord) {
            int k = (int)ord.size();
            if (k == 1) {
                int v = ord[0];
                answer.push_back(R[v] - L[v] + 1);
                return;
            }
            vector<ll> w(k - 1);
            for (int t = 0; t < k - 1; ++t) {
                int u = ord[t], v = ord[t + 1];
                ll ol = max(L[u], L[v]);
                ll orr = min(R[u], R[v]);
                w[t] = orr - ol + 1;
            }
            vector<ll> a(k);
            for (int t = 0; t < k; ++t) {
                int v = ord[t];
                ll len = R[v] - L[v] + 1;
                if (t > 0) len -= w[t - 1];
                if (t < k - 1) len -= w[t];
                a[t] = len;
            }

            // Collect all possible load values for coordinate compression.
            vector<ll> vals;
            vals.reserve(4 * k);
            for (int t = 0; t < k; ++t) {
                if (t == 0) {
                    vals.push_back(a[0] + w[0]);
                    vals.push_back(a[0]);
                } else if (t == k - 1) {
                    vals.push_back(a[t] + w[t - 1]);
                    vals.push_back(a[t]);
                } else {
                    vals.push_back(a[t]);
                    vals.push_back(a[t] + w[t - 1]);
                    vals.push_back(a[t] + w[t]);
                    vals.push_back(a[t] + w[t - 1] + w[t]);
                }
            }
            sort(vals.begin(), vals.end());
            vals.erase(unique(vals.begin(), vals.end()), vals.end());
            int M = (int)vals.size();
            auto getRank = [&](ll x) -> int {
                return (int)(lower_bound(vals.begin(), vals.end(), x) - vals.begin());
            };

            int h = 0;
            int sz = 1;
            while (sz < M) { sz <<= 1; ++h; }
            size_t need = (size_t)2 * (k - 1) * (h + 1) + 5;
            pms.tr.clear();
            pms.reserveNodes(need);
            pms.init(M, seed + (ull)tc * 1000003ULL + (ull)k * 7ULL);

            vector<int> roots(2);
            {
                ll load = a[0] + w[0];
                int rk = getRank(load);
                roots[0] = pms.update(0, 0, M - 1, rk, pms.rnd[rk]);
                load = a[0];
                rk = getRank(load);
                roots[1] = pms.update(0, 0, M - 1, rk, pms.rnd[rk]);
            }

            vector<array<unsigned char, 2>> parent(k);
            for (int t = 1; t <= k - 2; ++t) {
                int newRoots[2];
                for (int s = 0; s < 2; ++s) {
                    ll base = a[t] + (s == 0 ? w[t] : 0);
                    ll load0 = base;                 // p = 0
                    ll load1 = base + w[t - 1];      // p = 1
                    int r0 = getRank(load0);
                    int r1 = getRank(load1);
                    int cmp = pms.comparePlus(roots[0], roots[1], r0, r1, M);
                    int bp;
                    ll chosen;
                    if (cmp >= 0) { bp = 0; chosen = load0; }
                    else { bp = 1; chosen = load1; }
                    parent[t][s] = (unsigned char)bp;
                    int rk = getRank(chosen);
                    newRoots[s] = pms.update(roots[bp], 0, M - 1, rk, pms.rnd[rk]);
                }
                roots[0] = newRoots[0];
                roots[1] = newRoots[1];
            }

            // Final vertex k-1.
            ll last0 = a[k - 1];
            ll last1 = a[k - 1] + w[k - 2];
            int rl0 = getRank(last0);
            int rl1 = getRank(last1);
            int cmp = pms.comparePlus(roots[0], roots[1], rl0, rl1, M);
            int s = (cmp >= 0 ? 0 : 1);

            vector<ll> loads(k);
            loads[k - 1] = a[k - 1] + (s == 1 ? w[k - 2] : 0);
            for (int t = k - 2; t >= 1; --t) {
                int p = parent[t][s];
                loads[t] = a[t] + (p == 1 ? w[t - 1] : 0) + (s == 0 ? w[t] : 0);
                s = p;
            }
            loads[0] = a[0] + (s == 0 ? w[0] : 0);
            for (ll x : loads) answer.push_back(x);
        };

        for (int id = 0; id < N; ++id) {
            if (deleted[id] || vis[id]) continue;
            bool hasLeft = false;
            for (int t = 0; t < deg[id]; ++t) {
                int nb = adj[id][t];
                if (L[nb] < L[id]) { hasLeft = true; break; }
            }
            if (hasLeft) continue;
            vector<int> ord;
            int cur = id, prev = -1;
            while (cur != -1) {
                vis[cur] = 1;
                ord.push_back(cur);
                int nxt = -1;
                for (int t = 0; t < deg[cur]; ++t) {
                    int nb = adj[cur][t];
                    if (nb != prev && !vis[nb]) { nxt = nb; break; }
                }
                prev = cur;
                cur = nxt;
            }
            solvePath(ord);
        }

        // Handle any active vertices somehow not visited (should not happen).
        for (int id = 0; id < N; ++id) {
            if (!deleted[id] && !vis[id]) {
                vis[id] = 1;
                solvePath(vector<int>{id});
            }
        }

        sort(answer.begin(), answer.end(), greater<ll>());
        int c = (int)answer.size();
        cout << c << '\n';
        for (int t = 0; t < c; ++t) {
            if (t) cout << ' ';
            cout << answer[t];
        }
        cout << '\n';
        answer.clear();
    }
    return 0;
}

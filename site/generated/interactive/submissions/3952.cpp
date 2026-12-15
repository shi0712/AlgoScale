#include <bits/stdc++.h>
using namespace std;

using ll = long long;

int N;
vector<vector<ll>> cacheDist;
int queryCount = 0;

ll ask(int i, int j) {
    if (i == j) return 0;
    ll &res = cacheDist[i][j];
    if (res != -1) return res;
    cout << "? " << i << " " << j << endl;
    ll d;
    if (!(cin >> d)) exit(0);
    ++queryCount;
    cacheDist[i][j] = cacheDist[j][i] = d;
    return d;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> N)) return 0;
    cacheDist.assign(N, vector<ll>(N, -1));
    for (int i = 0; i < N; ++i) cacheDist[i][i] = 0;

    int s = 0;
    vector<ll> S(N, 0);
    for (int i = 0; i < N; ++i) {
        if (i != s) S[i] = ask(s, i);
    }
    int a = s;
    for (int i = 0; i < N; ++i) {
        if (S[i] > S[a]) a = i;
    }

    vector<ll> A(N, 0);
    A[a] = 0;
    A[s] = S[a];
    for (int i = 0; i < N; ++i) {
        if (i != a && i != s) A[i] = ask(a, i);
    }
    int b = a;
    for (int i = 0; i < N; ++i) {
        if (A[i] > A[b]) b = i;
    }
    ll D = A[b];

    // Projection of s onto diameter a-b
    ll numx = A[s] - S[b] + D;
    ll numh = A[s] + S[b] - D;
    ll x0 = numx / 2;
    ll h0 = numh / 2;
    ll thr = x0 - h0;

    // type: 0 = resolved x < x0 (plus endpoint b if s==b), 1 = at x0 same branch as s
    // type 2 = ambiguous (x >= x0), includes b when b != s
    vector<char> type(N, 0);
    vector<ll> xv(N, -1), hv(N, -1);

    for (int l = 0; l < N; ++l) {
        if (l == a) {
            type[l] = 0; xv[l] = 0; hv[l] = 0;
        } else if (l == s) {
            if (s == b) {
                type[l] = 0; xv[l] = D; hv[l] = 0;
            } else {
                type[l] = 1; xv[l] = x0; hv[l] = h0;
            }
        } else if (l == b) {
            // b != s
            type[l] = 2; xv[l] = D; hv[l] = 0;
        } else {
            ll delta = A[l] - S[l];
            if (delta < thr) {
                ll x = (delta + h0 + x0) / 2;
                type[l] = 0; xv[l] = x; hv[l] = A[l] - x;
            } else if (delta > thr) {
                type[l] = 1; xv[l] = x0; hv[l] = A[l] - x0;
            } else {
                type[l] = 2;
            }
        }
    }

    // Collect known internal vertex positions on diameter path
    vector<ll> pos;
    for (int l = 0; l < N; ++l) {
        if (type[l] == 0 && xv[l] > 0 && xv[l] < D) pos.push_back(xv[l]);
    }
    if (s != b) pos.push_back(x0);
    sort(pos.begin(), pos.end());
    pos.erase(unique(pos.begin(), pos.end()), pos.end());

    ll T = N / 2;

    auto sameBranchAtV = [&](int i, int j, ll v) -> bool {
        // both project to v (v < x0), different branches iff distance == hi+hj
        ll d = ask(i, j);
        return d < hv[i] + hv[j];
    };

    auto sameComponentAmbiguous = [&](int i, int j) -> bool {
        ll d = ask(i, j);
        return d < A[i] + A[j] - 2 * x0;
    };

    auto hasLargeComponent = [&](const vector<int>& elems, const function<bool(int,int)>& same) -> bool {
        struct Discard { int ra, rb, w; };
        struct Item { int type; int w; int a, b; }; // type0 active, type1 discard
        int M = (int)elems.size();
        if (M <= T) return false;
        map<int, int> bucket; // weight -> rep
        vector<Discard> discarded;
        discarded.reserve(M / 2 + 1);
        long long U = M; // upper bound on any component size
        for (int e : elems) {
            int rep = e;
            int w = 1;
            while (true) {
                auto it = bucket.find(w);
                if (it == bucket.end()) {
                    bucket[w] = rep;
                    break;
                }
                int other = it->second;
                bucket.erase(it);
                if (same(rep, other)) {
                    w *= 2;
                    if (w > T) return true;
                    // continue inserting merged block of weight w
                } else {
                    discarded.push_back({rep, other, w});
                    U -= w;
                    if (U <= T) return false;
                    break;
                }
            }
        }
        if (bucket.empty()) return false;
        int Wmax = 0, cand = -1;
        for (auto &kv : bucket) {
            if (kv.first > Wmax) { Wmax = kv.first; cand = kv.second; }
        }
        long long c = Wmax;
        long long rem = U - Wmax;
        if (c > T) return true;
        if (c + rem <= T) return false;

        vector<Item> items;
        items.reserve(bucket.size() + discarded.size());
        for (auto &kv : bucket) {
            if (kv.first == Wmax) continue;
            items.push_back({0, kv.first, kv.second, -1});
        }
        for (auto &d : discarded) {
            items.push_back({1, d.w, d.ra, d.rb});
        }
        sort(items.begin(), items.end(), [](const Item& x, const Item& y) {
            if (x.w != y.w) return x.w > y.w;
            return x.type < y.type;
        });
        for (auto &it : items) {
            if (it.type == 0) {
                if (same(cand, it.a)) c += it.w;
                rem -= it.w;
            } else {
                if (same(cand, it.a)) {
                    c += it.w;
                } else {
                    if (same(cand, it.b)) c += it.w;
                }
                rem -= it.w;
            }
            if (c > T) return true;
            if (c + rem <= T) return false;
        }
        return c > T;
    };

    struct BalCheck {
        ll v;
        int status; // -1 definitely unbalanced, 0 needs grouping test, 1 definitely balanced
        vector<int> elems;
        int kind; // 0: atV (v<x0), 1: ambiguous (v==x0)
    };

    auto prepareBalance = [&](ll v) -> BalCheck {
        BalCheck bc;
        bc.v = v; bc.status = 0; bc.kind = 0;
        if (v < x0) {
            int L = 0, k = 0;
            vector<int> atV;
            for (int l = 0; l < N; ++l) {
                if (type[l] == 0) {
                    if (xv[l] < v) ++L;
                    else if (xv[l] == v) { ++k; atV.push_back(l); }
                }
            }
            int R = N - L - k;
            if (L > T || R > T) { bc.status = -1; return bc; }
            if (k <= T) { bc.status = 1; return bc; }
            bc.status = 0; bc.kind = 0; bc.elems = move(atV);
            return bc;
        } else if (v == x0) {
            int L = 0, Bs = 0;
            vector<int> amb;
            for (int l = 0; l < N; ++l) {
                if (type[l] == 0) {
                    if (xv[l] < x0) ++L;
                } else if (type[l] == 1) {
                    ++Bs;
                } else {
                    amb.push_back(l);
                }
            }
            int U = (int)amb.size();
            if (L > T || Bs > T) { bc.status = -1; return bc; }
            if (U <= T) { bc.status = 1; return bc; }
            bc.status = 0; bc.kind = 1; bc.elems = move(amb);
            return bc;
        } else {
            bc.status = -1;
            return bc;
        }
    };

    // Determine candidate hub positions
    vector<ll> cands;
    ll leftP = LLONG_MIN, rightP = LLONG_MAX;
    for (ll p : pos) {
        if (2 * p <= D) leftP = max(leftP, p);
        if (2 * p >= D) rightP = min(rightP, p);
    }
    if (leftP != LLONG_MIN) cands.push_back(leftP);
    if (rightP != LLONG_MAX && rightP != leftP) cands.push_back(rightP);

    ll bestR = LLONG_MAX;
    for (ll p : cands) bestR = min(bestR, max(p, D - p));

    bool ok = false;
    vector<BalCheck> need;
    for (ll p : cands) {
        if (max(p, D - p) != bestR) continue;
        BalCheck bc = prepareBalance(p);
        if (bc.status == 1) { ok = true; break; }
        if (bc.status == 0) need.push_back(move(bc));
    }
    if (!ok) {
        sort(need.begin(), need.end(), [](const BalCheck& a, const BalCheck& b) {
            return a.elems.size() < b.elems.size();
        });
        for (auto &bc : need) {
            bool large;
            if (bc.kind == 0) {
                ll v = bc.v;
                large = hasLargeComponent(bc.elems, [&](int i, int j) {
                    return sameBranchAtV(i, j, v);
                });
            } else {
                large = hasLargeComponent(bc.elems, [&](int i, int j) {
                    return sameComponentAmbiguous(i, j);
                });
            }
            if (!large) { ok = true; break; }
        }
    }

    ll answer = ok ? bestR : -bestR;
    cout << "! " << answer << endl;
    return 0;
}

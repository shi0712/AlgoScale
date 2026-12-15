#include <bits/stdc++.h>
using namespace std;
using ll = long long;
using i128 = __int128_t;

// ---------- Persistent / copy-on-write segment treap for concave functions ----------
struct Node {
    int l, r;
    int segLen;
    int sz;
    int ref;
    uint32_t pri;
    ll val;
    ll lazy;
    ll sum;
};
static vector<Node> pool;
static vector<int> freeIds;
static uint64_t rngState = 88172645463325252ULL;
static inline uint32_t rng32() {
    rngState ^= rngState << 7;
    rngState ^= rngState >> 9;
    return (uint32_t)rngState;
}

static inline int getsz(int x) { return x ? pool[x].sz : 0; }
static inline ll getsum(int x) { return x ? pool[x].sum : 0; }
static inline void incRef(int x) { if (x) pool[x].ref++; }

static inline int allocNodeRaw() {
    int id;
    if (!freeIds.empty()) { id = freeIds.back(); freeIds.pop_back(); }
    else { id = (int)pool.size(); pool.push_back(Node()); }
    return id;
}
static inline void decRef(int x) {
    if (!x) return;
    if (--pool[x].ref == 0) {
        int l = pool[x].l, r = pool[x].r;
        pool[x].l = pool[x].r = 0;
        freeIds.push_back(x);
        decRef(l);
        decRef(r);
    }
}
static inline int makeNode(int l, int r, int segLen, ll val, uint32_t pri, ll lazy = 0) {
    int id = allocNodeRaw();
    pool[id].l = l; pool[id].r = r;
    pool[id].segLen = segLen;
    pool[id].sz = getsz(l) + segLen + getsz(r);
    pool[id].ref = 1;
    pool[id].pri = pri;
    pool[id].val = val;
    pool[id].lazy = lazy;
    pool[id].sum = getsum(l) + val * (ll)segLen + getsum(r);
    incRef(l); incRef(r);
    return id;
}
static inline int cloneNode(int x) {
    int id = allocNodeRaw();
    pool[id] = pool[x];
    pool[id].ref = 1;
    incRef(pool[id].l);
    incRef(pool[id].r);
    return id;
}
// consume one reference, return unique node owning that reference
static inline int uniqueNode(int x) {
    if (pool[x].ref == 1) return x;
    int y = cloneNode(x);
    decRef(x);
    return y;
}
static inline void pull(int x) {
    pool[x].sz = getsz(pool[x].l) + pool[x].segLen + getsz(pool[x].r);
    pool[x].sum = getsum(pool[x].l) + pool[x].val * (ll)pool[x].segLen + getsum(pool[x].r);
}
static inline int applyAdd(int x, ll d) {
    if (!x || d == 0) return x;
    x = uniqueNode(x);
    pool[x].val += d;
    pool[x].lazy += d;
    pool[x].sum += d * (ll)pool[x].sz;
    return x;
}
static inline void push(int x) {
    ll d = pool[x].lazy;
    if (!d) return;
    pool[x].lazy = 0;
    int oldl = pool[x].l;
    if (oldl) { int nl = applyAdd(oldl, d); pool[x].l = nl; }
    int oldr = pool[x].r;
    if (oldr) { int nr = applyAdd(oldr, d); pool[x].r = nr; }
}

static int mergeTreap(int a, int b);

static pair<int,int> splitTreap(int x, int k) {
    // consumes ref x, returns (first k elements, rest)
    if (!x) return {0, 0};
    if (k <= 0) return {0, x};
    if (k >= getsz(x)) return {x, 0};
    x = uniqueNode(x);
    push(x);
    int l = pool[x].l, r = pool[x].r;
    int ls = getsz(l);
    if (k < ls) {
        auto pr = splitTreap(l, k);
        pool[x].l = pr.second;
        pull(x);
        return {pr.first, x};
    } else if (k == ls) {
        pool[x].l = 0;
        pull(x);
        return {l, x};
    } else if (k < ls + pool[x].segLen) {
        int leftLen = k - ls;
        int rightLen = pool[x].segLen - leftLen;
        ll v = pool[x].val;
        uint32_t pri = pool[x].pri;
        // reuse x as left piece
        pool[x].segLen = leftLen;
        pool[x].r = 0;
        pool[x].l = l;
        pool[x].lazy = 0;
        pull(x);
        // right piece, then merge with old r
        int y = makeNode(0, 0, rightLen, v, rng32());
        int rightTreap = mergeTreap(y, r);
        return {x, rightTreap};
    } else {
        auto pr = splitTreap(r, k - ls - pool[x].segLen);
        pool[x].r = pr.first;
        pull(x);
        return {x, pr.second};
    }
}

static int mergeTreap(int a, int b) {
    // consumes refs a,b
    if (!a) return b;
    if (!b) return a;
    if (pool[a].pri >= pool[b].pri) {
        a = uniqueNode(a);
        push(a);
        int ar = pool[a].r;
        pool[a].r = mergeTreap(ar, b);
        pull(a);
        return a;
    } else {
        b = uniqueNode(b);
        push(b);
        int bl = pool[b].l;
        pool[b].l = mergeTreap(a, bl);
        pull(b);
        return b;
    }
}

// ---------- Function type: f(q) concave nondecreasing, marginals positive prefix ----------
struct Func {
    ll f0;
    int root;
};

static inline Func shareFunc(const Func& f) {
    incRef(f.root);
    return f;
}

// prefix sum of first k marginals (read-only, carries ancestor lazy)
static ll prefixSumMarg(int x, int k, ll acc) {
    if (!x || k <= 0) return 0;
    if (k >= getsz(x)) return pool[x].sum + acc * (ll)pool[x].sz;
    int l = pool[x].l;
    int ls = getsz(l);
    ll childAcc = acc + pool[x].lazy;
    if (k <= ls) return prefixSumMarg(l, k, childAcc);
    ll res = l ? (pool[l].sum + childAcc * (ll)ls) : 0LL;
    int take = min(pool[x].segLen, k - ls);
    ll nodeVal = pool[x].val + acc;
    res += nodeVal * (ll)take;
    if (k > ls + pool[x].segLen) {
        res += prefixSumMarg(pool[x].r, k - ls - pool[x].segLen, childAcc);
    }
    return res;
}
static inline ll evalFunc(const Func& f, ll q) {
    if (q <= 0) return f.f0;
    int len = getsz(f.root);
    int k = (q >= (ll)len) ? len : (int)q;
    return f.f0 + prefixSumMarg(f.root, k, 0);
}

// count number of marginal positions with value > thr (nonincreasing sequence)
static int countGreater(int x, ll acc, ll thr) {
    if (!x) return 0;
    ll nodeEff = pool[x].val + acc;
    int l = pool[x].l;
    int ls = getsz(l);
    ll childAcc = acc + pool[x].lazy;
    if (nodeEff > thr) {
        return ls + pool[x].segLen + countGreater(pool[x].r, childAcc, thr);
    } else {
        return countGreater(l, childAcc, thr);
    }
}

static Func truncateSubtract(Func f, ll p) {
    // consumes f.root ; new marginals = max(0, old - 2p)
    if (!f.root || p == 0) return f;
    ll thr = 2 * p;
    int K = countGreater(f.root, 0, thr);
    if (K == 0) {
        decRef(f.root);
        f.root = 0;
        return f;
    }
    auto pr = splitTreap(f.root, K);
    decRef(pr.second);
    f.root = applyAdd(pr.first, -thr);
    return f;
}

static int addSegment(int root, ll val); // forward? no

static int prefixSlice(int root, int k) {
    if (!root || k <= 0) return 0;
    if (k >= getsz(root)) { incRef(root); return root; }
    int tmp = root; incRef(tmp);
    auto pr = splitTreap(tmp, k);
    decRef(pr.second);
    return pr.first;
}
static int suffixSlice(int root, int drop) {
    if (!root) return 0;
    int len = getsz(root);
    if (drop <= 0) { incRef(root); return root; }
    if (drop >= len) return 0;
    int tmp = root; incRef(tmp);
    auto pr = splitTreap(tmp, drop);
    decRef(pr.first);
    return pr.second;
}

static int makeUnit(ll v) {
    if (v <= 0) return 0;
    return makeNode(0, 0, 1, v, rng32());
}

// Max of two concave functions with same argument q.
static Func maxSame(const Func& F, const Func& G) {
    int lenF = getsz(F.root), lenG = getsz(G.root);
    int maxLen = max(lenF, lenG);
    if (F.f0 >= G.f0) {
        // P(q) = F(q) >= G(q), starts true, may become false
        if (evalFunc(F, maxLen) >= evalFunc(G, maxLen)) {
            return shareFunc(F);
        }
        int lo = 1, hi = maxLen;
        while (lo < hi) {
            int mid = (lo + hi) >> 1;
            if (evalFunc(F, mid) >= evalFunc(G, mid)) lo = mid + 1;
            else hi = mid;
        }
        int q0 = lo;
        ll t = evalFunc(G, q0) - evalFunc(F, q0 - 1);
        int pre = prefixSlice(F.root, q0 - 1);
        int suf = suffixSlice(G.root, q0);
        int tr = makeUnit(t);
        int root = mergeTreap(mergeTreap(pre, tr), suf);
        return Func{F.f0, root};
    } else {
        // P(q)=F(q)>=G(q), starts false, may become true
        if (evalFunc(F, maxLen) < evalFunc(G, maxLen)) {
            return shareFunc(G);
        }
        int lo = 1, hi = maxLen;
        while (lo < hi) {
            int mid = (lo + hi) >> 1;
            if (evalFunc(F, mid) < evalFunc(G, mid)) lo = mid + 1;
            else hi = mid;
        }
        int q0 = lo;
        ll t = evalFunc(F, q0) - evalFunc(G, q0 - 1);
        int pre = prefixSlice(G.root, q0 - 1);
        int suf = suffixSlice(F.root, q0);
        int tr = makeUnit(t);
        int root = mergeTreap(mergeTreap(pre, tr), suf);
        return Func{G.f0, root};
    }
}

// C0(q) = max(A(q), B(q-1)) for q>=1, C0(0)=A(0)
static Func maxShift(const Func& A, const Func& B) {
    int lenA = getsz(A.root), lenB = getsz(B.root);
    int Q = max(lenA, lenB + 1);
    if (Q < 1) Q = 1;
    auto evalA = [&](int q) -> ll { return evalFunc(A, q); };
    auto evalBm1 = [&](int q) -> ll { return evalFunc(B, q - 1); };
    bool p1 = evalA(1) >= evalBm1(1);
    bool pQ = evalA(Q) >= evalBm1(Q);
    if (p1) {
        if (pQ) {
            // A dominates all q>=1 -> C0=A
            return shareFunc(A);
        }
        // find first q>=2 with A(q) < B(q-1)
        int lo = 2, hi = Q;
        while (lo < hi) {
            int mid = (lo + hi) >> 1;
            if (evalA(mid) >= evalBm1(mid)) lo = mid + 1;
            else hi = mid;
        }
        int q0 = lo;
        ll t = evalBm1(q0) - evalA(q0 - 1);
        int preA = prefixSlice(A.root, q0 - 1);
        int sufB = suffixSlice(B.root, q0 - 1);
        int tr = makeUnit(t);
        int root = mergeTreap(mergeTreap(preA, tr), sufB);
        return Func{A.f0, root};
    } else {
        ll d1 = B.f0 - A.f0; // B(0)-A(0) > 0
        int tr1 = makeUnit(d1);
        if (!pQ) {
            // B(q-1) dominates all q>=1
            int bAll = suffixSlice(B.root, 0);
            int root = mergeTreap(tr1, bAll);
            return Func{A.f0, root};
        }
        // find first q>=2 with A(q) >= B(q-1)
        int lo = 2, hi = Q;
        while (lo < hi) {
            int mid = (lo + hi) >> 1;
            if (evalA(mid) < evalBm1(mid)) lo = mid + 1;
            else hi = mid;
        }
        int q0 = lo;
        ll t = evalA(q0) - evalFunc(B, q0 - 2);
        int preB = prefixSlice(B.root, q0 - 2);
        int sufA = suffixSlice(A.root, q0);
        int tr = makeUnit(t);
        int root = mergeTreap(mergeTreap(mergeTreap(tr1, preB), tr), sufA);
        return Func{A.f0, root};
    }
}

// range add d on positions [l,r] (1-based) of marginal treap, consumes root
static int rangeAddTreap(int root, int l, int r, ll d) {
    if (l > r || d == 0) return root;
    if (!root) {
        // base is zero everywhere; add segment starts at position 1 in valid usage
        return makeNode(0, 0, r - l + 1, d, rng32());
    }
    int len = getsz(root);
    if (l > len + 1) {
        // should not happen for valid nonincreasing functions
        // create zero gap? (not expected)
    }
    auto pr1 = splitTreap(root, l - 1);
    int A = pr1.first, BC = pr1.second;
    int segLen = r - l + 1;
    int lenBC = getsz(BC);
    int B, C;
    if (lenBC >= segLen) {
        auto pr2 = splitTreap(BC, segLen);
        B = pr2.first; C = pr2.second;
        B = applyAdd(B, d);
        return mergeTreap(A, mergeTreap(B, C));
    } else {
        int pad = segLen - lenBC;
        B = applyAdd(BC, d);
        int padNode = makeNode(0, 0, pad, d, rng32());
        return mergeTreap(A, mergeTreap(B, padNode));
    }
}

// base += add (pointwise marginals sum and f0 sum); base consumed, add borrowed
static Func addFuncs(Func base, const Func& add) {
    base.f0 += add.f0;
    if (!add.root) return base;
    int pos = 1;
    // iterative inorder traversal with lazy accumulators
    // use recursion expected depth O(log segments)
    struct Frame { int x; ll acc; int state; };
    vector<Frame> st;
    st.reserve(64);
    st.push_back({add.root, 0, 0});
    while (!st.empty()) {
        Frame &fr = st.back();
        int x = fr.x;
        if (x == 0) { st.pop_back(); continue; }
        int l = pool[x].l;
        if (fr.state == 0) {
            fr.state = 1;
            if (l) st.push_back({l, fr.acc + pool[x].lazy, 0});
        } else if (fr.state == 1) {
            fr.state = 2;
            ll val = pool[x].val + fr.acc;
            int len = pool[x].segLen;
            if (val != 0) {
                base.root = rangeAddTreap(base.root, pos, pos + len - 1, val);
            }
            pos += len;
        } else {
            int r = pool[x].r;
            ll childAcc = fr.acc + pool[x].lazy;
            st.pop_back();
            if (r) st.push_back({r, childAcc, 0});
        }
    }
    return base;
}

// fill values f(0..len) from f0 and marginals
static void fillVals(int root, ll f0, vector<ll>& out) {
    out.clear();
    out.push_back(f0);
    ll cur = f0;
    struct Frame { int x; ll acc; int state; };
    vector<Frame> st;
    st.push_back({root, 0, 0});
    while (!st.empty()) {
        Frame &fr = st.back();
        int x = fr.x;
        if (x == 0) { st.pop_back(); continue; }
        if (fr.state == 0) {
            fr.state = 1;
            int l = pool[x].l;
            if (l) st.push_back({l, fr.acc + pool[x].lazy, 0});
        } else if (fr.state == 1) {
            fr.state = 2;
            ll val = pool[x].val + fr.acc;
            int len = pool[x].segLen;
            for (int i = 0; i < len; i++) {
                cur += val;
                out.push_back(cur);
            }
        } else {
            int r = pool[x].r;
            ll childAcc = fr.acc + pool[x].lazy;
            st.pop_back();
            if (r) st.push_back({r, childAcc, 0});
        }
    }
}

// ---------- Segment tree monoid for cycle split optimization ----------
struct SegNode {
    ll sumA, sumB, prefA, suffB, best;
};
static SegNode combineSeg(const SegNode& L, const SegNode& R) {
    SegNode res;
    res.sumA = L.sumA + R.sumA;
    res.sumB = L.sumB + R.sumB;
    res.prefA = max(L.prefA, L.sumA + R.prefA);
    res.suffB = max(R.suffB, R.sumB + L.suffB);
    res.best = max({L.best + R.sumB, L.sumA + R.best, L.prefA + R.suffB});
    return res;
}
static SegNode leafSeg(ll A, ll B) {
    return SegNode{A, B, max(0LL, A), max(0LL, B), max({0LL, A, B})};
}
struct SegTree {
    int n;
    vector<SegNode> tr;
    void init(int n_) { n = n_; tr.assign(4 * n + 4, SegNode{0,0,0,0,0}); }
    void build(int idx, int l, int r, const vector<ll>& A, const vector<ll>& B) {
        if (l == r) { tr[idx] = leafSeg(A[l], B[l]); return; }
        int m = (l + r) >> 1;
        build(idx * 2, l, m, A, B);
        build(idx * 2 + 1, m + 1, r, A, B);
        tr[idx] = combineSeg(tr[idx * 2], tr[idx * 2 + 1]);
    }
    void update(int idx, int l, int r, int pos, ll A, ll B) {
        if (l == r) { tr[idx] = leafSeg(A, B); return; }
        int m = (l + r) >> 1;
        if (pos <= m) update(idx * 2, l, m, pos, A, B);
        else update(idx * 2 + 1, m + 1, r, pos, A, B);
        tr[idx] = combineSeg(tr[idx * 2], tr[idx * 2 + 1]);
    }
    void update(int pos, ll A, ll B) { update(1, 1, n, pos, A, B); }
    ll best() const { return tr[1].best; }
};

static void print128(i128 x) {
    if (x == 0) { cout << "0\n"; return; }
    if (x < 0) { cout << '-'; x = -x; }
    string s;
    while (x > 0) { s.push_back(char('0' + x % 10)); x /= 10; }
    reverse(s.begin(), s.end());
    cout << s << '\n';
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    int n, s;
    if (!(cin >> n >> s)) return 0;
    --s;
    vector<ll> w(n), p(n);
    vector<int> a(n);
    for (int i = 0; i < n; i++) cin >> w[i];
    for (int i = 0; i < n; i++) cin >> p[i];
    for (int i = 0; i < n; i++) { cin >> a[i]; --a[i]; }

    pool.reserve(2000000);
    pool.push_back(Node()); // index 0 dummy

    vector<vector<int>> rev(n);
    for (int i = 0; i < n; i++) rev[a[i]].push_back(i);

    // detect if s is on cycle and extract cycle order
    bool onCycle = false;
    {
        int x = s;
        for (int step = 0; step < n; step++) {
            x = a[x];
            if (x == s) { onCycle = true; break; }
        }
    }
    vector<int> cyc;
    vector<char> isCyc(n, 0);
    if (onCycle) {
        int cur = s;
        do {
            cyc.push_back(cur);
            isCyc[cur] = 1;
            cur = a[cur];
        } while (cur != s);
    }

    // collect non-cycle tree nodes in preorder from cycle roots (or from s if not on cycle)
    vector<int> treeOrder;
    if (onCycle) {
        vector<int> st;
        for (int r : cyc) {
            for (int u : rev[r]) if (!isCyc[u]) {
                st.push_back(u);
                while (!st.empty()) {
                    int v = st.back(); st.pop_back();
                    treeOrder.push_back(v);
                    for (int c : rev[v]) st.push_back(c);
                }
            }
        }
    } else {
        vector<int> st;
        for (int u : rev[s]) st.push_back(u);
        while (!st.empty()) {
            int v = st.back(); st.pop_back();
            treeOrder.push_back(v);
            for (int c : rev[v]) st.push_back(c);
        }
    }

    // subtree sizes for heavy child selection
    vector<int> subSize(n, 0);
    for (int idx = (int)treeOrder.size() - 1; idx >= 0; idx--) {
        int v = treeOrder[idx];
        int sz = 1;
        for (int c : rev[v]) sz += subSize[c];
        subSize[v] = sz;
    }

    vector<Func> FA(n, Func{0, 0}), FB(n, Func{0, 0});

    // Bottom-up DP for tree nodes (all b=0)
    for (int idx = (int)treeOrder.size() - 1; idx >= 0; idx--) {
        int v = treeOrder[idx];
        const auto& ch = rev[v];
        Func sumC0{0, 0}, sumD{0, 0};
        if (!ch.empty()) {
            int heavy = ch[0];
            for (int u : ch) if (subSize[u] > subSize[heavy]) heavy = u;
            Func c0 = maxShift(FA[heavy], FB[heavy]);
            Func dd = maxSame(FA[heavy], FB[heavy]);
            decRef(FA[heavy].root); FA[heavy].root = 0;
            decRef(FB[heavy].root); FB[heavy].root = 0;
            sumC0 = c0;
            sumD = dd;
            for (int u : ch) if (u != heavy) {
                Func cu0 = maxShift(FA[u], FB[u]);
                Func du = maxSame(FA[u], FB[u]);
                decRef(FA[u].root); FA[u].root = 0;
                decRef(FB[u].root); FB[u].root = 0;
                sumC0 = addFuncs(sumC0, cu0);
                decRef(cu0.root);
                sumD = addFuncs(sumD, du);
                decRef(du.root);
            }
        }
        Func Av = truncateSubtract(sumC0, p[v]);
        sumD.f0 += w[v] - p[v];
        Func Bv = truncateSubtract(sumD, p[v]);
        FA[v] = Av;
        FB[v] = Bv;
    }

    i128 answer = -((i128)1 << 120);

    if (!onCycle) {
        ll opt0 = w[s];
        ll opt1 = -p[s];
        for (int u : rev[s]) {
            ll A0 = evalFunc(FA[u], 0);
            ll B0 = evalFunc(FB[u], 0);
            ll A1 = evalFunc(FA[u], 1);
            opt0 += max(A0, B0);
            opt1 += max(A1, B0);
        }
        answer = max<i128>(opt0, opt1);
        print128(answer);
        return 0;
    }

    // On cycle: build S arrays for each cycle node from its attached tree children.
    int L = (int)cyc.size();
    vector<vector<ll>> S(L);
    vector<int> H(L, 0);
    for (int j = 0; j < L; j++) {
        int r = cyc[j];
        vector<vector<ll>> childArrs;
        int maxH = 0;
        for (int u : rev[r]) if (!isCyc[u]) {
            Func c0 = maxShift(FA[u], FB[u]);
            Func dd = maxSame(FA[u], FB[u]);
            decRef(FA[u].root); FA[u].root = 0;
            decRef(FB[u].root); FB[u].root = 0;
            int lenC = getsz(c0.root);
            int lenD = getsz(dd.root);
            vector<ll> vc, vd;
            fillVals(c0.root, c0.f0, vc);
            fillVals(dd.root, dd.f0, vd);
            ll tail = vc.back();
            // if somehow differs, prefer max tail
            if (vd.back() > tail) tail = vd.back();
            int hu = max(2 * lenC, 2 * lenD + 1);
            vector<ll> arr(hu + 1);
            arr[0] = vc[0];
            for (int c = 1; c <= hu; c++) {
                if (c & 1) {
                    int q = (c - 1) / 2;
                    arr[c] = (q <= lenD ? vd[q] : tail);
                } else {
                    int q = c / 2;
                    arr[c] = (q <= lenC ? vc[q] : tail);
                }
            }
            maxH = max(maxH, hu);
            childArrs.push_back(move(arr));
            decRef(c0.root);
            decRef(dd.root);
        }
        H[j] = maxH;
        S[j].assign(maxH + 1, 0);
        vector<ll> diff(maxH + 2, 0);
        for (auto& arr : childArrs) {
            int hu = (int)arr.size() - 1;
            for (int c = 0; c <= hu; c++) S[j][c] += arr[c];
            if (hu + 1 <= maxH) {
                diff[hu + 1] += arr[hu];
                diff[maxH + 1] -= arr[hu];
            }
        }
        ll run = 0;
        for (int c = 0; c <= maxH; c++) {
            run += diff[c];
            S[j][c] += run;
        }
    }

    auto getS = [&](int j, ll c) -> ll {
        if (c < 0) c = 0;
        int hj = H[j];
        if (c >= hj) return S[j][hj];
        return S[j][(int)c];
    };

    if (L == 2) {
        int t = cyc[1];
        i128 optA = (i128)w[s] + getS(0, 1) + getS(1, 0);
        i128 optB = (i128)(-p[s]) + getS(0, 2) + getS(1, 0);
        i128 optC = (i128)w[s] + w[t] - p[t] + getS(0, 1) + getS(1, 1);
        answer = max({optA, optB, optC});
        print128(answer);
        return 0;
    }

    // L >= 3 general cycle optimization
    int N = L - 1; // indices 1..N for non-s cycle nodes
    int maxH = 0;
    for (int j = 0; j < L; j++) maxH = max(maxH, H[j]);
    int Kmax = maxH + 5;

    vector<ll> wc(L), pc(L), C(L);
    ll sumP = 0, sumWnonS = 0;
    ll sumC = 0;
    for (int j = 0; j < L; j++) {
        int v = cyc[j];
        wc[j] = w[v]; pc[j] = p[v];
        C[j] = S[j].back();
        sumP += pc[j];
        sumC += C[j];
        if (j >= 1) sumWnonS += wc[j];
    }
    ll constW[2];
    constW[0] = wc[0]; // k even -> s final 1
    constW[1] = 0 + sumWnonS; // k odd -> s final 0; other nodes final 1

    // k = 0 case by scan
    {
        i128 G0 = (i128)wc[0] + getS(0, 1);
        i128 sumGi0 = 0;
        ll run = 0, bestSuf = 0;
        // compute D_i = G_i(1)-G_i(0) and sum Gi0
        // iterate i=N..1 for best suffix
        for (int i = 1; i <= N; i++) {
            ll Gi0 = getS(i, 0);
            sumGi0 += Gi0;
        }
        for (int i = N; i >= 1; i--) {
            ll Gi0 = getS(i, 0);
            ll Gi1 = wc[i] - pc[i] + getS(i, 1);
            ll D = Gi1 - Gi0;
            run += D;
            if (run > bestSuf) bestSuf = run;
        }
        i128 obj0 = G0 + sumGi0 + bestSuf;
        answer = max(answer, obj0);
    }

    // event buckets per parity
    vector<vector<int>> ev[2], rest[2];
    for (int pty = 0; pty < 2; pty++) {
        ev[pty].assign(Kmax + 2, {});
        rest[pty].assign(Kmax + 2, {});
    }
    for (int i = 1; i <= N; i++) {
        int hi = H[i];
        if (hi <= 0) continue;
        for (int k = 1; k <= hi; k++) {
            ev[k & 1][k].push_back(i);
        }
        for (int pty = 0; pty < 2; pty++) {
            int k = hi + 1;
            if ((k & 1) != pty) k++;
            if (k <= Kmax) rest[pty][k].push_back(i);
        }
    }

    for (int pty = 0; pty < 2; pty++) {
        vector<ll> baseA(N + 1), baseB(N + 1);
        ll sign = (pty == 0 ? 1 : -1);
        for (int i = 1; i <= N; i++) {
            ll wi = wc[i], pi = pc[i];
            baseA[i] = sign * wi + pi;
            baseB[i] = sign * wi - pi;
        }
        SegTree seg;
        seg.init(N);
        seg.build(1, 1, N, baseA, baseB);
        vector<ll> curDelta(N + 1, 0);
        ll deltaSum = 0;

        int startK = (pty == 0 ? 2 : 1);
        for (int k = startK; k <= Kmax; k += 2) {
            for (int i : rest[pty][k]) {
                ll A = baseA[i], B = baseB[i];
                seg.update(i, A, B);
                deltaSum -= curDelta[i];
                curDelta[i] = 0;
            }
            for (int i : ev[pty][k]) {
                int hi = H[i];
                auto Gact = [&](int t) -> ll {
                    ll own = ((t & 1) ? wc[i] : 0LL) - pc[i] * (ll)t;
                    ll sv = (t < hi ? S[i][t] : C[i]);
                    return own + sv;
                };
                ll Gkm1 = Gact(k - 1);
                ll Gk = Gact(k);
                ll Gkp1 = Gact(k + 1);
                seg.update(i, Gkm1 - Gk, Gkp1 - Gk);
                ll newDiff = (k < hi ? S[i][k] : C[i]) - C[i];
                deltaSum += newDiff - curDelta[i];
                curDelta[i] = newDiff;
            }
            // baseline total all cycle at k
            // own0(k): if k even (pty=0) final s=1 -> w0; if odd ->0
            i128 baseTotal = (i128)constW[pty] - (i128)k * sumP + (i128)sumC;
            // diff for G0: arg = k+1, delta0 = 1
            ll c0arg = k + 1;
            ll S0v = (c0arg < H[0] ? S[0][c0arg] : C[0]);
            ll diff0 = S0v - C[0];
            i128 obj = baseTotal + (i128)diff0 + (i128)deltaSum + (i128)seg.best();
            if (obj > answer) answer = obj;
        }
    }

    print128(answer);
    return 0;
}

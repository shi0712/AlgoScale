#include <bits/stdc++.h>
using namespace std;

using ll = long long;

static const ll LIM = 1000000000LL;
static const ll NEG = -(1LL << 60);

struct Item {
    ll w, r;
    int idx; // 0-based original index
    // type: 0 = F (both known), 1 = V (w known, r unknown), 2 = U (w unknown, r known)
    int type;
};

struct Slot {
    ll val;
    int idx;
    int type; // 0=F, 1=U, 2=Vtop, 3=Vbottom
    int item;
    int rank; // for fixed-weight items, 1..m
    ll w;
};

struct SegTree {
    int n;
    vector<ll> mx, lazy;

    void init(int sz) {
        n = 1;
        while (n < sz) n <<= 1;
        mx.assign(2 * n, NEG);
        lazy.assign(2 * n, 0);
    }

    void build(const vector<ll>& a) {
        for (int i = 0; i < (int)a.size(); i++) mx[n + i] = a[i];
        for (int i = (int)a.size(); i < n; i++) mx[n + i] = NEG;
        for (int i = n - 1; i >= 1; i--) mx[i] = max(mx[2 * i], mx[2 * i + 1]);
    }

    void apply(int p, ll v) {
        mx[p] += v;
        lazy[p] += v;
    }

    void push(int p) {
        if (lazy[p] != 0) {
            apply(2 * p, lazy[p]);
            apply(2 * p + 1, lazy[p]);
            lazy[p] = 0;
        }
    }

    void rangeAdd(int l, int r, ll v) {
        if (l > r) return;
        rangeAdd(1, 0, n - 1, l, r, v);
    }

    void rangeAdd(int p, int tl, int tr, int l, int r, ll v) {
        if (l <= tl && tr <= r) {
            apply(p, v);
            return;
        }
        push(p);
        int tm = (tl + tr) >> 1;
        if (l <= tm) rangeAdd(2 * p, tl, tm, l, r, v);
        if (r > tm) rangeAdd(2 * p + 1, tm + 1, tr, l, r, v);
        mx[p] = max(mx[2 * p], mx[2 * p + 1]);
    }

    void pointSet(int pos, ll v) {
        pointSet(1, 0, n - 1, pos, v);
    }

    void pointSet(int p, int tl, int tr, int pos, ll v) {
        if (tl == tr) {
            mx[p] = v;
            lazy[p] = 0;
            return;
        }
        push(p);
        int tm = (tl + tr) >> 1;
        if (pos <= tm) pointSet(2 * p, tl, tm, pos, v);
        else pointSet(2 * p + 1, tm + 1, tr, pos, v);
        mx[p] = max(mx[2 * p], mx[2 * p + 1]);
    }

    ll getMax() const { return mx[1]; }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int T;
    cin >> T;
    while (T--) {
        int n;
        ll W;
        cin >> n >> W;
        vector<ll> win(n), rin(n);
        for (int i = 0; i < n; i++) cin >> win[i];
        for (int i = 0; i < n; i++) cin >> rin[i];

        vector<Item> items(n);
        for (int i = 0; i < n; i++) {
            items[i].w = win[i];
            items[i].r = rin[i];
            items[i].idx = i;
            if (win[i] > 0 && rin[i] > 0) items[i].type = 0;
            else if (win[i] > 0) items[i].type = 1;
            else items[i].type = 2;
        }

        // Special 1: select everything.
        bool allSel = true;
        ll sumMin = 0;
        for (int i = 0; i < n; i++) {
            ll w = (items[i].type == 2 ? 1 : items[i].w);
            sumMin += w;
            if (sumMin > W) { allSel = false; break; }
        }
        if (allSel && sumMin <= W) {
            vector<ll> wout = win, rout = rin;
            for (int i = 0; i < n; i++) {
                if (items[i].type == 2) wout[i] = 1;
                if (items[i].type == 1) rout[i] = 1;
            }
            cout << "Yes\n";
            for (int i = 0; i < n; i++) cout << wout[i] << (i + 1 == n ? '\n' : ' ');
            for (int i = 0; i < n; i++) cout << rout[i] << (i + 1 == n ? '\n' : ' ');
            continue;
        }

        // Special 2: select nothing.
        if (W < LIM) {
            bool emptyOk = true;
            for (int i = 0; i < n; i++) {
                if (items[i].w > 0 && items[i].w <= W) { emptyOk = false; break; }
            }
            if (emptyOk) {
                vector<ll> wout = win, rout = rin;
                for (int i = 0; i < n; i++) {
                    if (items[i].type == 2) wout[i] = LIM;
                    if (items[i].type == 1) rout[i] = 1;
                }
                cout << "Yes\n";
                for (int i = 0; i < n; i++) cout << wout[i] << (i + 1 == n ? '\n' : ' ');
                for (int i = 0; i < n; i++) cout << rout[i] << (i + 1 == n ? '\n' : ' ');
                continue;
            }
        }

        // Special 3: singleton of weight 1e9, only when W == 1e9.
        if (W == LIM) {
            bool allFixedMax = true;
            for (int i = 0; i < n; i++) {
                if (items[i].w > 0 && items[i].w != LIM) { allFixedMax = false; break; }
            }
            if (allFixedMax) {
                bool ok = false;
                bool item1CanFirst = true;
                int i0 = 0;
                if (items[i0].type == 2) {
                    // item 0 unknown weight, fixed value
                    ll r0 = items[i0].r;
                    for (int j = 1; j < n; j++) {
                        if (items[j].r > 0 && items[j].r > r0) { item1CanFirst = false; break; }
                        // V values can be set to 1 <= r0
                    }
                    if (item1CanFirst) ok = true;
                } else if (items[i0].w == LIM) {
                    if (items[i0].r > 0) {
                        ll r0 = items[i0].r;
                        for (int j = 1; j < n; j++) {
                            if (items[j].r > 0 && items[j].r > r0) { item1CanFirst = false; break; }
                        }
                        if (item1CanFirst) ok = true;
                    } else {
                        // item 0 is V with weight 1e9, can set its value to 1e9
                        ok = true;
                    }
                }
                if (ok) {
                    vector<ll> wout = win, rout = rin;
                    for (int i = 0; i < n; i++) {
                        if (items[i].type == 2) wout[i] = LIM;
                        if (items[i].type == 1) rout[i] = (i == 0 ? LIM : 1);
                    }
                    cout << "Yes\n";
                    for (int i = 0; i < n; i++) cout << wout[i] << (i + 1 == n ? '\n' : ' ');
                    for (int i = 0; i < n; i++) cout << rout[i] << (i + 1 == n ? '\n' : ' ');
                    continue;
                }
            }
        }

        // Build fixed-weight items K (F and V), sorted by (w, idx).
        vector<int> K;
        K.reserve(n);
        for (int i = 0; i < n; i++) {
            if (items[i].type != 2) K.push_back(i);
        }
        sort(K.begin(), K.end(), [&](int a, int b) {
            if (items[a].w != items[b].w) return items[a].w < items[b].w;
            return a < b;
        });
        int m = (int)K.size();
        vector<int> rankOf(n, 0);
        for (int i = 0; i < m; i++) rankOf[K[i]] = i + 1;
        vector<ll> pref(m + 1, 0);
        for (int i = 0; i < m; i++) pref[i + 1] = pref[i] + items[K[i]].w;
        int kmax = 0;
        while (kmax < m && pref[kmax + 1] <= W) kmax++;

        ll capMax = (W == LIM ? LIM - 1 : W);

        // Build static Bob order slots.
        vector<Slot> slots;
        slots.reserve(n + (n - m));
        for (int i = 0; i < n; i++) {
            if (items[i].type == 0) {
                Slot s;
                s.val = items[i].r;
                s.idx = i;
                s.type = 0;
                s.item = i;
                s.rank = rankOf[i];
                s.w = items[i].w;
                slots.push_back(s);
            } else if (items[i].type == 1) {
                Slot st;
                st.val = LIM;
                st.idx = i;
                st.type = 2;
                st.item = i;
                st.rank = rankOf[i];
                st.w = items[i].w;
                slots.push_back(st);
                Slot sb;
                sb.val = 1;
                sb.idx = i;
                sb.type = 3;
                sb.item = i;
                sb.rank = rankOf[i];
                sb.w = items[i].w;
                slots.push_back(sb);
            } else {
                Slot s;
                s.val = items[i].r;
                s.idx = i;
                s.type = 1;
                s.item = i;
                s.rank = 0;
                s.w = 0;
                slots.push_back(s);
            }
        }
        sort(slots.begin(), slots.end(), [](const Slot& a, const Slot& b) {
            if (a.val != b.val) return a.val > b.val;
            return a.idx < b.idx;
        });
        int L = (int)slots.size();

        vector<int> reqPos(n, -1), selPos(n, -1);
        for (int p = 0; p < L; p++) {
            Slot& s = slots[p];
            if (s.type == 0) {
                reqPos[s.item] = p;
                selPos[s.item] = p;
            } else if (s.type == 2) {
                selPos[s.item] = p;
            } else if (s.type == 3) {
                reqPos[s.item] = p;
            }
        }

        auto getCap = [&](int itemIdx, int k) -> ll {
            if (k == m) return capMax;
            int q = K[k]; // next unselected fixed item
            ll u = items[q].w;
            if (u > capMax) return capMax;
            if (itemIdx < q) return u;
            return u - 1;
        };

        auto good = [&](int k) -> bool {
            ll P_before = 0;
            ll sumcap = 0;
            for (int p = 0; p < L; p++) {
                const Slot& s = slots[p];
                if (s.type == 2) { // V top
                    if (s.rank <= k) P_before += s.w;
                } else if (s.type == 0) { // F
                    if (s.rank <= k) P_before += s.w;
                    else {
                        ll req = W - s.w + 1;
                        if (req > 0 && P_before + sumcap < req) return false;
                    }
                } else if (s.type == 3) { // V bottom
                    if (s.rank > k) {
                        ll req = W - s.w + 1;
                        if (req > 0 && P_before + sumcap < req) return false;
                    }
                } else { // U
                    sumcap += getCap(s.item, k);
                }
            }
            ll P = pref[k];
            if (k < m) {
                ll u = items[K[k]].w;
                ll Tmin = W - u + 1;
                if (P + sumcap < Tmin) return false;
            }
            if (P == 0 && sumcap < 1) return false;
            return true;
        };

        int lo = -1;
        if (kmax >= 0) {
            if (good(kmax)) {
                int l = 0, r = kmax;
                while (l <= r) {
                    int mid = (l + r) >> 1;
                    if (good(mid)) {
                        lo = mid;
                        r = mid - 1;
                    } else l = mid + 1;
                }
            }
        }

        bool solved = false;
        vector<ll> ansW, ansR;

        if (lo != -1) {
            vector<ll> init(L, NEG);
            for (int i = 0; i < m; i++) {
                int it = K[i];
                init[reqPos[it]] = 1 - items[it].w;
            }
            SegTree seg;
            seg.init(L);
            seg.build(init);

            // minActive position for W == 1e9 (first active slot in Bob order)
            int minPos = L;
            if (W == LIM) {
                for (int p = 0; p < L; p++) {
                    if (slots[p].type != 2) { minPos = p; break; }
                }
            }

            for (int k = 0; k <= kmax && !solved; k++) {
                if (k >= lo) {
                    bool ok = true;
                    if (seg.getMax() > 0) ok = false;
                    if (ok && W == LIM) {
                        // selected fixed item of weight 1e9 must be item 0 (index 0)
                        if (k >= 1) {
                            // K[0] is selected; if its weight is 1e9 and idx != 0, reject.
                            if (items[K[0]].w == LIM && K[0] != 0) ok = false;
                        }
                    }
                    if (ok && W == LIM) {
                        // D check
                        if (minPos == L) ok = false;
                        else {
                            const Slot& s = slots[minPos];
                            if (s.type == 1) { // U first active
                                ll cap = getCap(s.item, k);
                                ll Ccap = W - pref[k];
                                if (cap < 1 || Ccap < 1) ok = false;
                            } else if (s.type == 0) { // F
                                if (s.rank > k) ok = false;
                            } else if (s.type == 3) { // V bottom
                                if (s.rank > k) ok = false;
                            }
                        }
                    }
                    if (ok) {
                        // Construct answer for this k.
                        ansW = win;
                        ansR = rin;
                        ll rem = W - pref[k];
                        for (int p = 0; p < L; p++) {
                            const Slot& s = slots[p];
                            if (s.type == 1) {
                                ll cap = getCap(s.item, k);
                                ll x = min(cap, rem);
                                rem -= x;
                                if (x > 0) ansW[s.item] = x;
                                else ansW[s.item] = LIM;
                            } else if (s.type == 2) {
                                if (s.rank <= k) ansR[s.item] = LIM;
                            } else if (s.type == 3) {
                                if (s.rank > k) ansR[s.item] = 1;
                            }
                        }
                        // Any V item should have been assigned either top or bottom.
                        solved = true;
                        break;
                    }
                }
                if (k < kmax) {
                    int q = K[k];
                    seg.pointSet(reqPos[q], NEG);
                    int ps = selPos[q];
                    if (ps > 0) seg.rangeAdd(0, ps - 1, items[q].w);
                    if (W == LIM && items[q].type == 1) {
                        // V selected -> top slot activates
                        minPos = min(minPos, selPos[q]);
                    }
                }
            }
        }

        if (solved) {
            cout << "Yes\n";
            for (int i = 0; i < n; i++) cout << ansW[i] << (i + 1 == n ? '\n' : ' ');
            for (int i = 0; i < n; i++) cout << ansR[i] << (i + 1 == n ? '\n' : ' ');
        } else {
            cout << "No\n";
        }
    }
    return 0;
}

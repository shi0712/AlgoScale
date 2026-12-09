#include <algorithm>
#include <iostream>
#include <numeric>
#include <utility>
#include <vector>

using namespace std;

constexpr int MAXV = 1'000'000'000;
constexpr long long INF = 1'000'000'000'000'000'000LL;

struct SegTree {
    int n;
    vector<long long> mn, lazy;

    explicit SegTree(const vector<long long>& init)
        : n(static_cast<int>(init.size())), mn(4 * n), lazy(4 * n, 0) {
        build(1, 0, n - 1, init);
    }

    void build(int node, int l, int r, const vector<long long>& init) {
        if (l == r) {
            mn[node] = init[l];
            return;
        }
        int mid = (l + r) >> 1;
        build(node << 1, l, mid, init);
        build(node << 1 | 1, mid + 1, r, init);
        mn[node] = min(mn[node << 1], mn[node << 1 | 1]);
    }

    void push(int node) {
        if (lazy[node] != 0) {
            long long v = lazy[node];
            mn[node << 1] += v;
            lazy[node << 1] += v;
            mn[node << 1 | 1] += v;
            lazy[node << 1 | 1] += v;
            lazy[node] = 0;
        }
    }

    void range_add(int node, int l, int r, int ql, int qr, long long val) {
        if (ql <= l && r <= qr) {
            mn[node] += val;
            lazy[node] += val;
            return;
        }
        push(node);
        int mid = (l + r) >> 1;
        if (ql <= mid) range_add(node << 1, l, mid, ql, qr, val);
        if (qr > mid) range_add(node << 1 | 1, mid + 1, r, ql, qr, val);
        mn[node] = min(mn[node << 1], mn[node << 1 | 1]);
    }

    void point_set(int node, int l, int r, int pos, long long val) {
        if (l == r) {
            mn[node] = val;
            lazy[node] = 0;
            return;
        }
        push(node);
        int mid = (l + r) >> 1;
        if (pos <= mid) point_set(node << 1, l, mid, pos, val);
        else point_set(node << 1 | 1, mid + 1, r, pos, val);
        mn[node] = min(mn[node << 1], mn[node << 1 | 1]);
    }

    long long query_min() const {
        return mn[1];
    }
};

void print_ans(const vector<int>& cw, const vector<int>& cr) {
    cout << "Yes\n";
    int n = static_cast<int>(cw.size());
    for (int i = 0; i < n; ++i) {
        if (i) cout << ' ';
        cout << cw[i];
    }
    cout << '\n';
    for (int i = 0; i < n; ++i) {
        if (i) cout << ' ';
        cout << cr[i];
    }
    cout << '\n';
}

bool verify_solution(int n, long long W, const vector<int>& cw, const vector<int>& cr) {
    vector<int> ord(n);
    iota(ord.begin(), ord.end(), 0);

    sort(ord.begin(), ord.end(), [&](int i, int j) {
        if (cw[i] != cw[j]) return cw[i] < cw[j];
        return i < j;
    });
    vector<char> inA(n, 0);
    long long rem = W;
    for (int idx : ord) {
        if (cw[idx] <= rem) {
            rem -= cw[idx];
            inA[idx] = 1;
        } else {
            break;
        }
    }

    sort(ord.begin(), ord.end(), [&](int i, int j) {
        if (cr[i] != cr[j]) return cr[i] > cr[j];
        return i < j;
    });
    vector<char> inB(n, 0);
    rem = W;
    for (int idx : ord) {
        if (cw[idx] <= rem) {
            rem -= cw[idx];
            inB[idx] = 1;
        }
    }

    return inA == inB;
}

void solve() {
    int n;
    long long W;
    cin >> n >> W;
    vector<int> w(n), r(n);
    for (int i = 0; i < n; ++i) cin >> w[i];
    for (int i = 0; i < n; ++i) cin >> r[i];

    // Case 0: S = {0, ..., n - 1} (take all items)
    {
        long long min_sum = 0;
        for (int i = 0; i < n; ++i) min_sum += (w[i] == 0 ? 1 : w[i]);
        if (min_sum <= W) {
            vector<int> cw = w, cr = r;
            for (int i = 0; i < n; ++i) {
                if (cw[i] == 0) cw[i] = 1;
                if (cr[i] == 0) cr[i] = 1;
            }
            print_ans(cw, cr);
            return;
        }
    }

    // Case S = empty set (take no items)
    {
        bool ok = true;
        for (int i = 0; i < n; ++i) {
            if (w[i] == 0) {
                if (W >= MAXV) ok = false;
            } else if (w[i] <= W) {
                ok = false;
            }
        }
        if (ok) {
            vector<int> cw = w, cr = r;
            for (int i = 0; i < n; ++i) {
                if (cw[i] == 0) cw[i] = MAXV;
                if (cr[i] == 0) cr[i] = 1;
            }
            print_ans(cw, cr);
            return;
        }
    }

    // Case 1: S = {0} with w[0] = W = 10^9
    if (W == MAXV) {
        bool ok = (w[0] == 0 || w[0] == MAXV);
        int r0 = (r[0] == 0 ? MAXV : r[0]);
        for (int i = 1; i < n && ok; ++i) {
            if (w[i] != 0 && w[i] != MAXV) ok = false;
            int ri = (r[i] == 0 ? 1 : r[i]);
            if (r0 < ri) ok = false;
        }
        if (ok) {
            vector<int> cw = w, cr = r;
            for (int i = 0; i < n; ++i) {
                if (cw[i] == 0) cw[i] = MAXV;
            }
            cr[0] = r0;
            for (int i = 1; i < n; ++i) {
                if (cr[i] == 0) cr[i] = 1;
            }
            print_ans(cw, cr);
            return;
        }
    }

    // Separate fixed-weight items (F U R) and missing-weight items (Type W)
    vector<int> a, w_items;
    a.reserve(n);
    w_items.reserve(n);
    for (int i = 0; i < n; ++i) {
        if (w[i] > 0) a.push_back(i);
        else w_items.push_back(i);
    }

    int M = static_cast<int>(a.size());
    if (M == 0) {
        cout << "No\n";
        return;
    }

    // Sort F U R by Alice's order: (w_i, i) ascending
    sort(a.begin(), a.end(), [&](int i, int j) {
        if (w[i] != w[j]) return w[i] < w[j];
        return i < j;
    });

    // Sort Type W items by Bob's order: (-r_i, i) ascending
    sort(w_items.begin(), w_items.end(), [&](int i, int j) {
        if (r[i] != r[j]) return r[i] > r[j];
        return i < j;
    });

    // Sort F U R by Q-keys (-r_Q(j), j) ascending
    vector<int> q_order = a;
    auto key_Q = [&](int idx) -> pair<int, int> {
        return {r[idx] == 0 ? -1 : -r[idx], idx};
    };
    auto key_P = [&](int idx) -> pair<int, int> {
        return {r[idx] == 0 ? -MAXV : -r[idx], idx};
    };
    sort(q_order.begin(), q_order.end(), [&](int i, int j) {
        return key_Q(i) < key_Q(j);
    });

    vector<int> q_pos(n, -1);
    vector<pair<int, int>> q_keys(M);
    vector<long long> init_vals(M);
    for (int pos = 0; pos < M; ++pos) {
        int idx = q_order[pos];
        q_pos[idx] = pos;
        q_keys[pos] = key_Q(idx);
        init_vals[pos] = w[idx];
    }

    SegTree seg(init_vals);

    int v1 = w_items.empty() ? -1 : w_items[0];
    pair<int, int> v1_key = w_items.empty() ? make_pair(1, 0) : make_pair(-r[v1], v1);
    pair<int, int> p_min = {1, 0}; // strictly greater than any valid Bob key

    int best_m = -1;
    long long w_sum = 0;
    bool has_maxv = false;

    for (int m = 0; m <= M; ++m) {
        if (m > 0) {
            int x = a[m - 1];
            w_sum += w[x];
            if (w[x] == MAXV) has_maxv = true;
            if (w_sum > W || has_maxv) break;

            pair<int, int> bP = key_P(x);
            if (bP < p_min) p_min = bP;

            seg.point_set(1, 0, M - 1, q_pos[x], INF);
            int cnt = static_cast<int>(lower_bound(q_keys.begin(), q_keys.end(), bP) - q_keys.begin());
            if (cnt > 0) {
                seg.range_add(1, 0, M - 1, 0, cnt - 1, -w[x]);
            }
        }

        long long B_cap = W - w_sum;
        bool ok1 = (m == M) || (seg.query_min() > 0);
        bool ok3 = true;
        if (W == MAXV && !w_items.empty() && v1_key < p_min) {
            long long u_v1;
            if (m == M || w[a[m]] == MAXV) u_v1 = MAXV - 1;
            else u_v1 = w[a[m]] - (v1 > a[m] ? 1 : 0);
            if (B_cap < 1 || u_v1 < 1) ok3 = false;
        }

        if (ok1 && ok3) {
            best_m = m;
        }
    }

    if (best_m == -1) {
        cout << "No\n";
        return;
    }

    // Reconstruct the canonical optimal completion for best_m
    vector<int> cw = w, cr = r;
    long long rem_cap = W;
    for (int k = 0; k < best_m; ++k) {
        int i = a[k];
        rem_cap -= cw[i];
        if (cr[i] == 0) cr[i] = MAXV;
    }
    for (int k = best_m; k < M; ++k) {
        int j = a[k];
        if (cr[j] == 0) cr[j] = 1;
    }
    for (int i : w_items) {
        long long u_i;
        if (best_m == M || w[a[best_m]] == MAXV) u_i = MAXV - 1;
        else u_i = w[a[best_m]] - (i > a[best_m] ? 1 : 0);
        long long take = min(u_i, rem_cap);
        rem_cap -= take;
        if (take > 0) cw[i] = static_cast<int>(take);
        else cw[i] = MAXV;
    }

    if (verify_solution(n, W, cw, cr)) {
        print_ans(cw, cr);
    } else {
        cout << "No\n";
    }
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int T;
    if (cin >> T) {
        while (T--) {
            solve();
        }
    }
    return 0;
}

#include <algorithm>
#include <iostream>
#include <vector>

using namespace std;

struct Mat {
    int a00, a01, a10, a11;
};

void solve() {
    int n, m;
    cin >> n >> m;
    vector<int> raw(n);
    for (int i = 0; i < n; ++i) {
        cin >> raw[i];
    }

    // Compress consecutive equal elements (1-indexed)
    vector<int> a;
    a.reserve(n + 1);
    a.push_back(0);
    for (int x : raw) {
        if (a.size() == 1 || a.back() != x) {
            a.push_back(x);
        }
    }
    n = static_cast<int>(a.size()) - 1;

    if (n <= m) {
        cout << 0 << '\n';
        return;
    }

    int mn = *min_element(a.begin() + 1, a.end());
    int mx = *max_element(a.begin() + 1, a.end());
    int V = mx - mn;
    if (V == 0) {
        cout << 0 << '\n';
        return;
    }
    for (int i = 1; i <= n; ++i) {
        a[i] -= mn;
    }

    vector<int> p(n + 2, 0), q(n + 2, 0);
    int sum_p = 0;
    for (int i = 2; i <= n; ++i) {
        if (a[i - 1] > a[i]) {
            p[i] = a[i - 1] - a[i];
            sum_p += p[i];
        } else {
            q[i] = a[i] - a[i - 1];
        }
    }

    int base_const = -a[1] + sum_p;
    int ans = base_const + V;  // Exact for m = 1, and D = 0 for m = 2

    if (m == 1) {
        cout << ans << '\n';
        return;
    }

    // Counting sort indices 1..n by value a[i]
    vector<int> cnt(V + 1, 0);
    for (int i = 1; i <= n; ++i) {
        cnt[a[i]]++;
    }

    vector<int> prefix_cnt(V + 1, 0);
    prefix_cnt[0] = cnt[0];
    for (int v = 1; v <= V; ++v) {
        prefix_cnt[v] = prefix_cnt[v - 1] + cnt[v];
    }

    vector<int> ord(n);
    vector<int> pos(V + 1, 0);
    for (int v = 1; v <= V; ++v) {
        pos[v] = prefix_cnt[v - 1];
    }
    for (int i = 1; i <= n; ++i) {
        ord[pos[a[i]]++] = i;
    }

    vector<int> grp_val, grp_end;
    grp_val.reserve(n);
    grp_end.reserve(n);
    for (int v = 0; v <= V; ++v) {
        if (cnt[v] > 0) {
            grp_val.push_back(v);
            grp_end.push_back(prefix_cnt[v]);
        }
    }
    int num_grps = static_cast<int>(grp_val.size());

    vector<int> first_grp_gt(V + 1, 0);
    for (int v = 0, g = 0; v <= V; ++v) {
        while (g < num_grps && grp_val[g] <= v) {
            ++g;
        }
        first_grp_gt[v] = g;
    }

    // Only breakpoint values of D need to be checked
    vector<char> cand(V + 1, 0);
    cand[V] = 1;
    for (int i = 1; i <= n; ++i) {
        cand[V - a[i]] = 1;
    }
    for (int i = 2; i <= n; ++i) {
        cand[p[i]] = 1;
        cand[q[i]] = 1;
    }

    vector<Mat> mat(n + 1);
    vector<int> prv(n + 2), nxt(n + 2);

    auto unlock = [&](int x, int &cur_delta) {
        int L = prv[x], R = nxt[x];
        const Mat &A = mat[L];
        const Mat &B = mat[x];
        cur_delta -= A.a11 + B.a11;
        Mat C;
        C.a00 = min(A.a00 + B.a00, A.a01 + B.a10);
        C.a01 = min(A.a00 + B.a01, A.a01 + B.a11);
        C.a10 = min(A.a10 + B.a00, A.a11 + B.a10);
        C.a11 = min(A.a10 + B.a01, A.a11 + B.a11);
        mat[L] = C;
        cur_delta += C.a11;
        nxt[L] = R;
        prv[R] = L;
    };

    for (int D = 1; D <= V; ++D) {
        if (!cand[D]) continue;

        mat[0] = {0, D, 0, D};
        nxt[0] = 1;
        prv[1] = 0;
        for (int i = 1; i < n; ++i) {
            int pi = p[i + 1];
            int qi = q[i + 1];
            mat[i] = {0, D - (D < qi ? D : qi), -(D < pi ? D : pi), 0};
            nxt[i] = i + 1;
            prv[i + 1] = i;
        }
        mat[n] = {0, 0, 0, 0};
        nxt[n] = n + 1;
        prv[n + 1] = n;

        int cur_delta = D;
        int lim = V - D;
        int k = 0;
        int end0 = prefix_cnt[lim];
        for (; k < end0; ++k) {
            unlock(ord[k], cur_delta);
        }
        int cost = base_const + lim + cur_delta;
        if (cost < ans) ans = cost;

        for (int g = first_grp_gt[lim]; g < num_grps; ++g) {
            int end_g = grp_end[g];
            for (; k < end_g; ++k) {
                unlock(ord[k], cur_delta);
            }
            cost = base_const + grp_val[g] + cur_delta;
            if (cost < ans) ans = cost;
        }
    }

    cout << ans << '\n';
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

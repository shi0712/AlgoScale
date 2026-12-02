#include <bits/stdc++.h>
using namespace std;

int n;
vector<vector<int>> child;
vector<int> parent_, depth_, sub_, heavy_, pathId_;
vector<vector<int>> paths_;
int maxDepth_ = 0;

int ask(int u, int k) {
    cout << "? " << u << ' ' << k << '\n' << flush;
    int o;
    cin >> o;
    if (!cin) exit(0);
    return o;
}

void report(int u) {
    cout << "! " << u << '\n' << flush;
    exit(0);
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cin >> n;
    parent_.assign(n + 1, 0);
    child.assign(n + 1, {});
    for (int i = 2; i <= n; ++i) {
        int p;
        cin >> p;
        parent_[i] = p;
        child[p].push_back(i);
    }

    depth_.assign(n + 1, 0);
    vector<int> order;
    order.reserve(n);
    order.push_back(1);
    for (int idx = 0; idx < (int)order.size(); ++idx) {
        int v = order[idx];
        for (int c : child[v]) {
            depth_[c] = depth_[v] + 1;
            maxDepth_ = max(maxDepth_, depth_[c]);
            order.push_back(c);
        }
    }

    sub_.assign(n + 1, 1);
    heavy_.assign(n + 1, 0);
    for (int idx = n - 1; idx >= 0; --idx) {
        int v = order[idx];
        int best = 0;
        for (int c : child[v]) {
            sub_[v] += sub_[c];
            if (sub_[c] > best) {
                best = sub_[c];
                heavy_[v] = c;
            }
        }
    }

    pathId_.assign(n + 1, -1);
    for (int v = 1; v <= n; ++v) {
        if (v == 1 || heavy_[parent_[v]] != v) {
            int pid = (int)paths_.size();
            vector<int> arr;
            int cur = v;
            while (cur != 0) {
                pathId_[cur] = pid;
                arr.push_back(cur);
                cur = heavy_[cur];
            }
            paths_.push_back(move(arr));
        }
    }

    vector<vector<int>> byDepth(maxDepth_ + 1);
    for (int v = 1; v <= n; ++v) byDepth[depth_[v]].push_back(v);

    int lo = 0, hi = maxDepth_;
    while (lo < hi) {
        int mid = (lo + hi) / 2;
        if (ask(1, mid)) hi = mid;
        else lo = mid + 1;
    }
    int d = lo;

    int m = (int)byDepth[d].size();
    if (m == 1) {
        report(byDepth[d][0]);
    }

    if (m <= 64) {
        for (int i = 0; i < m - 1; ++i) {
            if (ask(byDepth[d][i], 0)) {
                report(byDepth[d][i]);
            }
        }
        report(byDepth[d][m - 1]);
    }

    auto inSubtree = [&](int v) -> bool {
        return ask(v, d - depth_[v]) == 1;
    };

    int a = 1;
    while (true) {
        if (depth_[a] == d) {
            report(a);
        }

        int pid = pathId_[a];
        const vector<int>& arr = paths_[pid];
        int lim = min((int)arr.size() - 1, d - depth_[a]);

        int l = 0, r = lim, ans = 0;
        while (l <= r) {
            int mid = (l + r) / 2;
            int v = arr[mid];
            if (inSubtree(v)) {
                ans = mid;
                l = mid + 1;
            } else {
                r = mid - 1;
            }
        }

        int v = arr[ans];
        if (depth_[v] == d) {
            report(v);
        }

        int hc = heavy_[v];
        int lc = 0;
        for (int c : child[v]) {
            if (c != hc) {
                lc = c;
                break;
            }
        }
        a = (lc == 0 ? hc : lc);
    }

    return 0;
}

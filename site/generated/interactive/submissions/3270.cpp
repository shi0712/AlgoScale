#include <bits/stdc++.h>
using namespace std;

static int n;
static vector<vector<int>> adj;
static vector<vector<int>> sz;

long long askAll() {
    cout << "? 1 " << n;
    for (int i = 1; i <= n; ++i) cout << ' ' << i;
    cout << '\n' << flush;
    long long res;
    if (!(cin >> res)) exit(0);
    return res;
}

long long askOne(int v) {
    cout << "? 1 1 " << v << '\n' << flush;
    long long res;
    if (!(cin >> res)) exit(0);
    return res;
}

void toggleNode(int v) {
    cout << "? 2 " << v << '\n' << flush;
}

void outputValues(const vector<int>& a) {
    cout << '!';
    for (int i = 1; i <= n; ++i) cout << ' ' << a[i];
    cout << '\n' << flush;
}

bool solveMask(const vector<int>& nodes, int root, long long target, int& maskOut) {
    int m = (int)nodes.size();
    if (m > 20) return false;

    int lim = 1 << m;
    vector<long long> sums(lim);
    long long total = 0;
    for (int v : nodes) total += sz[root][v];

    sums[0] = -total;
    for (int mask = 1; mask < lim; ++mask) {
        int b = __builtin_ctz((unsigned)mask);
        int prev = mask & (mask - 1);
        sums[mask] = sums[prev] + 2LL * sz[root][nodes[b]];
    }

    vector<pair<long long, int>> a;
    a.reserve(lim);
    for (int mask = 0; mask < lim; ++mask) a.push_back({sums[mask], mask});
    sort(a.begin(), a.end());

    for (int i = 1; i < lim; ++i) {
        if (a[i].first == a[i - 1].first) return false;
    }

    auto it = lower_bound(a.begin(), a.end(), make_pair(target, -1));
    if (it == a.end() || it->first != target) return false;
    maskOut = it->second;
    return true;
}

bool validU(const vector<int>& U) {
    int t = (int)U.size();
    if (t > 6) return false;

    int lim = 1 << t;
    vector<char> inU(n + 1, false);
    for (int v : U) inU[v] = true;

    array<long long, 64> a;
    vector<pair<long long, int>> cross;

    for (int r = 1; r <= n; ++r) {
        long long total = 0;
        for (int v : U) total += sz[r][v];

        a[0] = -total;
        for (int mask = 1; mask < lim; ++mask) {
            int b = __builtin_ctz((unsigned)mask);
            int prev = mask & (mask - 1);
            a[mask] = a[prev] + 2LL * sz[r][U[b]];
        }

        sort(a.begin(), a.begin() + lim);
        for (int i = 1; i < lim; ++i) {
            if (a[i] == a[i - 1]) return false;
        }

        if (inU[r]) {
            for (int i = 0; i < lim; ++i) cross.push_back({a[i], r});
        }
    }

    sort(cross.begin(), cross.end());
    for (int i = 1; i < (int)cross.size(); ++i) {
        if (cross[i].first == cross[i - 1].first &&
            cross[i].second != cross[i - 1].second) {
            return false;
        }
    }
    return true;
}

vector<int> recoverTopDown(int root, const vector<char>& toggled,
                           const vector<long long>& x) {
    vector<int> par(n + 1, -1), order;
    vector<int> st;
    order.reserve(n);
    st.push_back(root);
    par[root] = 0;

    while (!st.empty()) {
        int v = st.back();
        st.pop_back();
        order.push_back(v);
        for (int to : adj[v]) {
            if (to == par[v]) continue;
            par[to] = v;
            st.push_back(to);
        }
    }

    vector<int> cur(n + 1), f(n + 1);
    int initialRoot = (int)(x[root] / sz[root][root]);
    cur[root] = -initialRoot;
    f[root] = cur[root];

    for (int v : order) {
        if (v == root) continue;
        int p = par[v];
        if (toggled[v]) {
            cur[v] = -(int)(x[v] / sz[root][v]);
        } else {
            long long fv = askOne(v);
            cur[v] = (int)(fv - f[p]);
        }
        f[v] = f[p] + cur[v];
    }
    return cur;
}

struct Hypothesis {
    int root;
    vector<int> cur;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;

    adj.assign(n + 1, {});
    for (int i = 0; i < n - 1; ++i) {
        int u, v;
        cin >> u >> v;
        adj[u].push_back(v);
        adj[v].push_back(u);
    }

    if (n == 2) {
        long long f1 = askOne(1);
        long long f2 = askOne(2);
        vector<int> a(n + 1);

        if (llabs(f1) == 1) {
            a[1] = (int)f1;
            a[2] = (int)(f2 - f1);
        } else {
            a[2] = (int)f2;
            a[1] = (int)(f1 - f2);
        }
        outputValues(a);
        return 0;
    }

    sz.assign(n + 1, vector<int>(n + 1, 1));
    for (int r = 1; r <= n; ++r) {
        vector<int> par(n + 1, -1), order;
        vector<int> st;
        order.reserve(n);
        st.push_back(r);
        par[r] = 0;

        while (!st.empty()) {
            int v = st.back();
            st.pop_back();
            order.push_back(v);
            for (int to : adj[v]) {
                if (to == par[v]) continue;
                par[to] = v;
                st.push_back(to);
            }
        }

        for (int i = n - 1; i > 0; --i) {
            int v = order[i];
            sz[r][par[v]] += sz[r][v];
        }
    }

    int leaf = -1, nonLeaf = -1;
    for (int i = 1; i <= n; ++i) {
        if (adj[i].size() == 1 && leaf == -1) leaf = i;
        if (adj[i].size() >= 2 && nonLeaf == -1) nonLeaf = i;
    }

    vector<int> base = {leaf, nonLeaf};
    if (!validU(base)) base.clear();

    auto attempt = [&](vector<int> order, vector<int> u) {
        for (int v : order) {
            if (u.size() >= 6) break;
            u.push_back(v);
            if (!validU(u)) u.pop_back();
        }
        return u;
    };

    vector<int> bestU = base;

    if (!base.empty()) {
        vector<int> order1, order2;
        for (int v = 1; v <= n; ++v) {
            if (v == base[0] || v == base[1]) continue;
            order1.push_back(v);
            order2.push_back(v);
        }
        sort(order1.begin(), order1.end(), [&](int a, int b) {
            if (adj[a].size() != adj[b].size())
                return adj[a].size() > adj[b].size();
            return a < b;
        });
        sort(order2.begin(), order2.end());

        vector<int> u1 = attempt(order1, base);
        vector<int> u2 = attempt(order2, base);
        if (u1.size() > bestU.size()) bestU = u1;
        if (u2.size() > bestU.size()) bestU = u2;
    }

    vector<int> allOrder(n);
    iota(allOrder.begin(), allOrder.end(), 1);
    sort(allOrder.begin(), allOrder.end(), [&](int a, int b) {
        if (adj[a].size() != adj[b].size())
            return adj[a].size() > adj[b].size();
        return a < b;
    });

    vector<int> u3 = attempt(allOrder, {});
    if (u3.size() > bestU.size()) bestU = u3;

    vector<int> order4(n);
    iota(order4.begin(), order4.end(), 1);
    vector<int> u4 = attempt(order4, {});
    if (u4.size() > bestU.size()) bestU = u4;

    vector<int> U = bestU;
    vector<char> inU(n + 1, false);
    for (int v : U) inU[v] = true;

    vector<int> M;
    for (int v = 1; v <= n; ++v) {
        if (!inU[v]) M.push_back(v);
    }

    long long T0 = askAll();
    long long prevT = T0;
    long long sumX = 0;

    vector<long long> x(n + 1, 0);
    vector<char> toggled(n + 1, false);
    int knownRoot = -1;
    int t = (int)U.size();

    auto finishKnown = [&](int root, const vector<int>& W, int mask) {
        vector<int> pos(n + 1, -1);
        for (int i = 0; i < (int)W.size(); ++i) pos[W[i]] = i;

        vector<int> val(n + 1);
        for (int v = 1; v <= n; ++v) {
            if (toggled[v]) {
                val[v] = -(int)(x[v] / sz[root][v]);
            } else {
                val[v] = ((mask >> pos[v]) & 1) ? 1 : -1;
            }
        }
        outputValues(val);
    };

    for (int idx = 0; idx < (int)M.size(); ++idx) {
        int v = M[idx];
        toggleNode(v);
        toggled[v] = true;

        long long T = askAll();
        x[v] = -(T - prevT) / 2;
        sumX += x[v];
        prevT = T;

        if (knownRoot == -1 && llabs(x[v]) == n) knownRoot = v;

        if (knownRoot != -1) {
            vector<int> W;
            for (int i = 1; i <= n; ++i) {
                if (!toggled[i]) W.push_back(i);
            }

            long long R = T0 - sumX;
            int mask = -1;
            if ((int)W.size() <= 20 &&
                solveMask(W, knownRoot, R, mask)) {
                finishKnown(knownRoot, W, mask);
                return 0;
            }

            int remaining = (int)M.size() - 1 - idx;
            if (t <= remaining) {
                vector<int> val = recoverTopDown(knownRoot, toggled, x);
                outputValues(val);
                return 0;
            }
        }
    }

    if (knownRoot != -1) {
        long long R = T0 - sumX;
        int mask = -1;
        if (solveMask(U, knownRoot, R, mask)) {
            finishKnown(knownRoot, U, mask);
        } else {
            vector<int> val = recoverTopDown(knownRoot, toggled, x);
            outputValues(val);
        }
        return 0;
    }

    vector<int> posU(n + 1, -1);
    for (int i = 0; i < (int)U.size(); ++i) posU[U[i]] = i;

    vector<Hypothesis> hyps;
    long long R = T0 - sumX;

    for (int r : U) {
        bool ok = true;
        for (int v : M) {
            int s = sz[r][v];
            if (x[v] % s != 0 || llabs(x[v] / s) != 1) {
                ok = false;
                break;
            }
        }
        if (!ok) continue;

        int lim = 1 << (int)U.size();
        vector<long long> sums(lim);
        long long total = 0;
        for (int v : U) total += sz[r][v];

        sums[0] = -total;
        for (int mask = 1; mask < lim; ++mask) {
            int b = __builtin_ctz((unsigned)mask);
            int prev = mask & (mask - 1);
            sums[mask] = sums[prev] + 2LL * sz[r][U[b]];
        }

        for (int mask = 0; mask < lim; ++mask) {
            if (sums[mask] != R) continue;

            Hypothesis h;
            h.root = r;
            h.cur.assign(n + 1, 0);

            for (int v = 1; v <= n; ++v) {
                int initial;
                if (posU[v] != -1) {
                    initial = ((mask >> posU[v]) & 1) ? 1 : -1;
                } else {
                    initial = (int)(x[v] / sz[r][v]);
                }
                h.cur[v] = toggled[v] ? -initial : initial;
            }
            hyps.push_back(move(h));
        }
    }

    if (hyps.size() == 1) {
        outputValues(hyps[0].cur);
        return 0;
    }

    auto allCurrentEqual = [&]() {
        for (int v = 1; v <= n; ++v) {
            if (hyps[0].cur[v] != hyps[1].cur[v]) return false;
        }
        return true;
    };

    if (hyps.size() > 1 && allCurrentEqual()) {
        outputValues(hyps[0].cur);
        return 0;
    }

    while (hyps.size() > 1) {
        int bestNode = -1;
        int bestDistinct = 0;

        for (int u = 1; u <= n; ++u) {
            vector<long long> expected;
            expected.reserve(hyps.size());
            for (const auto& h : hyps) {
                expected.push_back(prevT - 2LL * h.cur[u] * sz[h.root][u]);
            }
            sort(expected.begin(), expected.end());
            int distinct = 1;
            for (int i = 1; i < (int)expected.size(); ++i) {
                if (expected[i] != expected[i - 1]) ++distinct;
            }
            if (distinct > bestDistinct) {
                bestDistinct = distinct;
                bestNode = u;
            }
        }

        toggleNode(bestNode);
        long long res = askAll();

        vector<Hypothesis> next;
        for (auto& h : hyps) {
            long long expected = prevT - 2LL * h.cur[bestNode] * sz[h.root][bestNode];
            if (expected == res) {
                h.cur[bestNode] = -h.cur[bestNode];
                next.push_back(move(h));
            }
        }

        hyps.swap(next);
        prevT = res;

        if (hyps.size() > 1 && allCurrentEqual()) break;
    }

    outputValues(hyps[0].cur);
    return 0;
}

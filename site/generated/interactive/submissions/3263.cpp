#include <bits/stdc++.h>
using namespace std;

using ll = long long;

struct Edge {
    int to;
    ll w;
};

struct Run {
    int l, r;
    ll sum;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    auto query = [&](int l, int r) -> ll {
        cout << "? " << l << ' ' << r << '\n';
        cout.flush();
        ll x;
        if (!(cin >> x)) exit(0);
        if (x == -1) exit(0);
        return x;
    };

    vector<ll> c(n + 1, 0);
    for (int i = 1; i <= n; ++i) {
        c[i] = query(i, i);
    }

    vector<Run> runs;
    for (int i = 1; i <= n;) {
        if (c[i] > 0) {
            int j = i;
            ll s = 0;
            while (j <= n && c[j] > 0) {
                s += c[j];
                ++j;
            }
            runs.push_back({i, j - 1, s});
            i = j;
        } else {
            ++i;
        }
    }

    int r = (int)runs.size();
    vector<ll> answer(n + 1, 0);

    if (r == 0) {
        cout << '!';
        for (int i = 1; i <= n; ++i) cout << ' ' << 0;
        cout << '\n';
        cout.flush();
        return 0;
    }

    for (const auto &run : runs) {
        for (int p = run.l; p <= run.r; ++p) {
            answer[p] = c[p];
        }
    }

    if (r == 1) {
        cout << '!';
        for (int i = 1; i <= n; ++i) cout << ' ' << answer[i];
        cout << '\n';
        cout.flush();
        return 0;
    }

    vector<ll> known(r - 1, -1);
    vector<vector<ll>> F(r, vector<ll>(r, 0));

    for (int i = 0; i + 1 < r; ++i) {
        ll value = query(runs[i].l, runs[i + 1].r);
        F[i][i + 1] = value;
        ll mx = max(runs[i].sum, runs[i + 1].sum);
        if (value > mx) {
            known[i] = runs[i].sum + runs[i + 1].sum - value;
        }
    }

    for (int i = 0; i < r; ++i) {
        ll cur = runs[i].sum;
        ll best = cur;
        F[i][i] = best;
        bool blocked = false;

        for (int j = i + 1; j < r; ++j) {
            if (known[j - 1] < 0) {
                blocked = true;
            }

            if (!blocked) {
                cur = max(runs[j].sum,
                          cur - known[j - 1] + runs[j].sum);
                best = max(best, cur);
                F[i][j] = best;
            } else if (F[i][j] == 0) {
                F[i][j] = query(runs[i].l, runs[j].r);
            }
        }
    }

    bool allKnown = true;
    for (ll x : known) {
        if (x < 0) {
            allKnown = false;
            break;
        }
    }

    if (allKnown) {
        for (int i = 0; i + 1 < r; ++i) {
            answer[runs[i].r + 1] = -known[i];
        }
        cout << '!';
        for (int i = 1; i <= n; ++i) cout << ' ' << answer[i];
        cout << '\n';
        cout.flush();
        return 0;
    }

    int positiveCount = 0;
    for (const auto &run : runs) {
        positiveCount += run.r - run.l + 1;
    }

    int m = positiveCount + (r - 1);
    int nodes = m + 1;

    vector<int> beforeRun(r), afterRun(r);
    int idx = 0;
    for (int i = 0; i < r; ++i) {
        beforeRun[i] = idx;
        idx += runs[i].r - runs[i].l + 1;
        afterRun[i] = idx;
        if (i + 1 < r) ++idx;
    }

    vector<vector<Edge>> g(nodes);
    auto addEdge = [&](int u, int v, ll w) {
        g[u].push_back({v, w});
    };

    const ll LIMIT = 2000000000000LL;

    idx = 0;
    for (int i = 0; i < r; ++i) {
        for (int p = runs[i].l; p <= runs[i].r; ++p) {
            addEdge(idx, idx + 1, c[p]);
            addEdge(idx + 1, idx, -c[p]);
            ++idx;
        }
        if (i + 1 < r) {
            if (known[i] >= 0) {
                addEdge(idx, idx + 1, -known[i]);
                addEdge(idx + 1, idx, known[i]);
            } else {
                addEdge(idx, idx + 1, 0);
                addEdge(idx + 1, idx, LIMIT);
            }
            ++idx;
        }
    }

    for (int i = 0; i < r; ++i) {
        for (int j = i; j < r; ++j) {
            int L = beforeRun[i];
            int R = afterRun[j];
            ll value = F[i][j];

            addEdge(L, R, value);

            ll child1 = (i < j ? F[i + 1][j] : 0);
            ll child2 = (i < j ? F[i][j - 1] : 0);

            if (value > max(child1, child2)) {
                addEdge(R, L, -value);

                if (i < j) {
                    ll middle = value - runs[i].sum - runs[j].sum;
                    int A = afterRun[i];
                    int B = beforeRun[j];
                    addEdge(A, B, middle);
                    addEdge(B, A, -middle);
                }
            }
        }
    }

    vector<ll> dist(nodes, 0);
    idx = 0;
    for (int i = 0; i < r; ++i) {
        for (int p = runs[i].l; p <= runs[i].r; ++p) {
            dist[idx + 1] = dist[idx] + c[p];
            ++idx;
        }
        if (i + 1 < r) {
            if (known[i] >= 0) {
                dist[idx + 1] = dist[idx] - known[i];
            } else {
                dist[idx + 1] = dist[idx];
            }
            ++idx;
        }
    }

    deque<int> dq;
    vector<char> inQueue(nodes, 1);
    for (int i = 0; i < nodes; ++i) dq.push_back(i);

    while (!dq.empty()) {
        int u = dq.front();
        dq.pop_front();
        inQueue[u] = 0;

        for (const Edge &e : g[u]) {
            ll nd = dist[u] + e.w;
            if (nd < dist[e.to]) {
                dist[e.to] = nd;
                if (!inQueue[e.to]) {
                    inQueue[e.to] = 1;
                    if (!dq.empty() && dist[e.to] < dist[dq.front()]) {
                        dq.push_front(e.to);
                    } else {
                        dq.push_back(e.to);
                    }
                }
            }
        }
    }

    for (int i = 0; i + 1 < r; ++i) {
        if (known[i] >= 0) {
            answer[runs[i].r + 1] = -known[i];
        } else {
            int e = afterRun[i];
            answer[runs[i].r + 1] = dist[e + 1] - dist[e];
        }
    }

    cout << '!';
    for (int i = 1; i <= n; ++i) cout << ' ' << answer[i];
    cout << '\n';
    cout.flush();
    return 0;
}

#include <bits/stdc++.h>
using namespace std;

struct BucketQueue {
    int maxVal, cur = 1;
    vector<array<int, 3>> head;
    vector<int> cnt, nxt, prv, qkey;
    vector<unsigned char> cat;
    vector<int>& lb;
    vector<unsigned char>& st;
    vector<unsigned char>& pref;

    BucketQueue(int maxVal_, vector<int>& lb_, vector<unsigned char>& st_,
                vector<unsigned char>& pref_)
        : maxVal(maxVal_), head(maxVal_ + 1), cnt(maxVal_ + 1, 0),
          nxt(lb_.size(), -1), prv(lb_.size(), -1), qkey(lb_.size(), -1),
          cat(lb_.size(), 0), lb(lb_), st(st_), pref(pref_) {
        for (auto& h : head) h = {-1, -1, -1};
    }

    void attach(int id) {
        int k = lb[id];
        unsigned char c = (st[id] == 1 ? 2 : pref[id]);
        qkey[id] = k;
        cat[id] = c;
        nxt[id] = head[k][c];
        prv[id] = -1;
        if (nxt[id] != -1) prv[nxt[id]] = id;
        head[k][c] = id;
        ++cnt[k];
    }

    void detach(int id) {
        int k = qkey[id];
        int c = cat[id];
        int p = prv[id], x = nxt[id];
        if (p == -1) head[k][c] = x;
        else nxt[p] = x;
        if (x != -1) prv[x] = p;
        --cnt[k];
        qkey[id] = -1;
    }

    void refresh(int id) {
        if (qkey[id] != -1) detach(id);
        attach(id);
    }

    void promote(int id) {
        refresh(id);
    }

    void remove(int id) {
        detach(id);
    }

    int top() {
        while (cur <= maxVal && cnt[cur] == 0) ++cur;
        if (cur > maxVal) return -1;
        auto& h = head[cur];
        if (h[2] != -1) return h[2];
        if (h[1] != -1) return h[1];
        return h[0];
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m;
    if (!(cin >> n >> m)) return 0;

    const int W = 2 * n - 1;
    const int N = n * W;
    const int S = n + 1;
    const int Sum = 2 * n + 1;
    const int INF = 1'000'000'000;

    vector<int> g(S * S, 0);
    for (int x = 1; x <= n; ++x)
        for (int y = 1; y <= n; ++y)
            cin >> g[x * S + y];

    vector<int> topMax(n + 1, 0);
    for (int j = 1; j <= n; ++j)
        topMax[j] = max(topMax[j - 1], g[S + j]);

    vector<int> diag(Sum, 0);
    for (int x = 2; x <= n; ++x)
        for (int y = 1; y <= n; ++y)
            diag[x + y] = max(diag[x + y], g[x * S + y]);

    vector<int> triMax(W + 1, 0);
    int running = g[S + 1];
    for (int T = 1; T <= W; ++T) {
        running = max(running, diag[T + 1]);
        triMax[T] = running;
    }

    vector<int> D(S * S, INF);
    D[S + 1] = g[S + 1];
    for (int x = 2; x <= n; ++x) {
        for (int y = 1; y <= n; ++y) {
            int best = min(D[(x - 1) * S + y], D[x * S + y - 1]);
            D[x * S + y] = max(g[x * S + y], best);
        }
    }

    vector<int> dmin(W + 1, INF);
    dmin[1] = D[S + 1];
    for (int T = 2; T <= W; ++T) {
        int s = T + 1;
        int best = INF;
        for (int x = 2; x <= n; ++x) {
            int y = s - x;
            if (1 <= y && y <= n)
                best = min(best, D[x * S + y]);
        }
        dmin[T] = best;
    }

    vector<int> band(Sum * Sum, 0);
    for (int A = 2; A <= 2 * n; ++A) {
        int best = 0;
        for (int B = A; B <= 2 * n; ++B) {
            best = max(best, diag[B]);
            band[A * Sum + B] = best;
        }
    }

    vector<int> lb(N, 0), ub(N, 0);
    vector<int> prev(S * S, INF), curDp(S * S, INF), mn(W + 1, INF);

    for (int l = 1; l <= n; ++l) {
        fill(curDp.begin(), curDp.end(), INF);
        fill(mn.begin(), mn.end(), INF);

        if (l == 1) {
            curDp[S + 1] = g[S + 1];
            mn[1] = g[S + 1];
            for (int x = 2; x <= n; ++x) {
                for (int y = 1; y <= n; ++y) {
                    int idg = x * S + y;
                    int T = x + y - 1;
                    curDp[idg] = g[idg];
                    mn[T] = min(mn[T], g[idg]);
                }
            }
        } else {
            for (int x = 2; x <= n; ++x) {
                for (int y = 1; y <= n; ++y) {
                    int T = x + y - 1;
                    if (T < l) continue;
                    int idg = x * S + y;
                    int best = min(prev[(x - 1) * S + y],
                                   prev[x * S + y - 1]);
                    int val = max(g[idg], best);
                    curDp[idg] = val;
                    mn[T] = min(mn[T], val);
                }
            }
        }

        for (int T = l; T <= W; ++T)
            lb[(l - 1) * W + (T - 1)] = mn[T];

        swap(prev, curDp);
    }

    for (int l = 1; l <= n; ++l) {
        for (int T = 1; T <= W; ++T) {
            int id = (l - 1) * W + (T - 1);
            if (l < T) {
                int startTime = T - l + 1;
                ub[id] = band[(startTime + 1) * Sum + (T + 1)];
            } else {
                int r = l - T + 1;
                int e = topMax[r];
                lb[id] = max(dmin[T], e);
                ub[id] = max(triMax[T], e);
            }
        }
    }

    vector<unsigned char> st(N, 0), pref(N, 0);
    for (int l = 1; l <= n; ++l) {
        for (int T = 1; T <= W; ++T) {
            int id = (l - 1) * W + (T - 1);
            st[id] = (lb[id] == ub[id]);
            pref[id] = (T <= l) || (T > l && T - l < l);
        }
    }

    vector<int> upperP(S * S, 0), lowerP(S * S, 0);
    vector<int> lastUl(n + 1, 0), tempU(S, 0);
    for (int l = 1; l <= n; ++l) {
        for (int t = 1; t <= l; ++t)
            upperP[l * S + t] = triMax[t];
        lastUl[l] = triMax[l];
    }

    BucketQueue q(n * n, lb, st, pref);
    for (int id = 0; id < N; ++id) q.attach(id);

    auto applyBounds = [&](int id, int newLb, int newUb) {
        if (st[id] != 0) return;
        int oldLb = lb[id], oldUb = ub[id];
        int nl = max(oldLb, newLb);
        int nu = min(oldUb, newUb);
        if (nl == oldLb && nu == oldUb) return;

        lb[id] = nl;
        ub[id] = nu;
        if (nl == nu) {
            st[id] = 1;
            q.refresh(id);
        } else if (nl != oldLb) {
            q.refresh(id);
        } else {
            q.promote(id);
        }
    };

    auto propagateColumn = [&](int l) {
        int u = INF;
        for (int t = l; t >= 1; --t) {
            u = min(u, upperP[l * S + t]);
            tempU[t] = u;
        }

        int low = 0;
        for (int t = 1; t <= l; ++t) {
            low = max(low, lowerP[l * S + t]);
            int id = (l - 1) * W + (t - 1);
            if (st[id] != 0) continue;

            int e = topMax[l - t + 1];
            if (tempU[t] <= e) {
                applyBounds(id, e, e);
            } else {
                applyBounds(id, max(lb[id], low),
                            min(ub[id], tempU[t]));
            }
        }

        int ul = tempU[l];
        if (ul < lastUl[l]) {
            lastUl[l] = ul;
            int maxT = min(W, 2 * l - 1);
            for (int T = l + 1; T <= maxT; ++T) {
                int startTime = T - l + 1;
                int early = min(ul, band[(startTime + 1) * Sum + (l + 1)]);
                int late = band[(l + 2) * Sum + (T + 1)];
                int candidate = max(early, late);
                int id = (l - 1) * W + (T - 1);
                if (st[id] == 0)
                    applyBounds(id, lb[id], min(ub[id], candidate));
            }
        }
    };

    vector<int> answer;
    answer.reserve(m);

    while ((int)answer.size() < m) {
        int id = q.top();
        if (id == -1) break;

        if (st[id] == 1) {
            answer.push_back(lb[id]);
            q.remove(id);
            st[id] = 2;
            continue;
        }

        int l = id / W + 1;
        int T = id % W + 1;

        cout << "? " << l << ' ' << T << '\n' << flush;
        int v;
        if (!(cin >> v)) return 0;
        if (v == -1) return 0;

        lb[id] = ub[id] = v;
        st[id] = 1;
        q.refresh(id);

        if (T <= l) {
            for (int s = 1; s <= T; ++s)
                upperP[l * S + s] = min(upperP[l * S + s], v);

            int eT = topMax[l - T + 1];
            if (v > eT) {
                for (int s = T; s <= l; ++s)
                    lowerP[l * S + s] = max(lowerP[l * S + s], v);
            }
            propagateColumn(l);
        } else {
            int r = T - l;
            if (r < l) {
                int ur = INF;
                for (int s = r; s <= l; ++s)
                    ur = min(ur, upperP[l * S + s]);
                int val = max(ur, v);
                for (int s = r + 1; s <= l; ++s)
                    upperP[l * S + s] = min(upperP[l * S + s], val);
                propagateColumn(l);
            }
        }
    }

    cout << '!';
    for (int x : answer) cout << ' ' << x;
    cout << '\n' << flush;
    return 0;
}

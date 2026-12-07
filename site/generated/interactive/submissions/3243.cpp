#include <bits/stdc++.h>
using namespace std;

using ll = long long;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int N;
    if (!(cin >> N)) return 0;

    vector<vector<ll>> cache(N, vector<ll>(N, -1));
    for (int i = 0; i < N; ++i) cache[i][i] = 0;

    auto getDist = [&](int i, int j) -> ll {
        if (i == j) return 0;
        if (cache[i][j] != -1) return cache[i][j];

        cout << "? " << i << ' ' << j << '\n' << flush;
        ll x;
        if (!(cin >> x)) exit(0);
        if (x == -1) exit(0);

        cache[i][j] = cache[j][i] = x;
        return x;
    };

    // Distances from town 0.
    vector<ll> S(N, 0);
    for (int i = 1; i < N; ++i) S[i] = getDist(0, i);

    int b = 0;
    for (int i = 1; i < N; ++i) {
        if (S[i] > S[b]) b = i;
    }

    // Distances from a diameter endpoint b.
    vector<ll> B(N, 0);
    for (int i = 0; i < N; ++i) {
        if (i != b) B[i] = getDist(b, i);
    }

    ll D = 0;
    for (int i = 0; i < N; ++i) D = max(D, B[i]);

    // Choose the opposite diameter endpoint closest to town 0.
    int c = -1;
    for (int i = 0; i < N; ++i) {
        if (B[i] == D && (c == -1 || S[i] < S[c])) c = i;
    }

    vector<ll> lo(N), hi(N);
    vector<char> exact(N, false);

    auto setExact = [&](int i, ll t) {
        lo[i] = hi[i] = t;
        exact[i] = true;
    };

    if (c == 0) {
        // Both diameter endpoints' distance vectors are known.
        for (int i = 0; i < N; ++i) {
            setExact(i, (D + B[i] - S[i]) / 2);
        }
    } else {
        ll L = S[c] - D;
        ll Bs = B[0];
        ll ts = (Bs - L) / 2;

        for (int i = 0; i < N; ++i) {
            if (i == 0) {
                setExact(i, ts);
            } else if (i == b) {
                setExact(i, 0);
            } else if (i == c) {
                setExact(i, D);
            } else {
                ll rhs = B[i] + L;
                if (S[i] < rhs) {
                    // Same off-diameter branch as town 0.
                    setExact(i, ts);
                } else if (S[i] > rhs) {
                    // Strictly to the left of town 0's projection.
                    setExact(i, (Bs + B[i] - S[i]) / 2);
                } else {
                    // To the right of town 0's projection.
                    lo[i] = max(ts, (B[i] + 1) / 2);
                    hi[i] = B[i] - 1;
                    if (lo[i] == hi[i]) exact[i] = true;
                }
            }
        }
    }

    auto resolve = [&](int i) {
        if (exact[i]) return;
        ll C = getDist(c, i);
        setExact(i, (D + B[i] - C) / 2);
    };

    auto ecc = [&](ll t) -> ll {
        return max(t, D - t);
    };

    auto minEcc = [&](ll l, ll r) -> ll {
        ll ans = LLONG_MAX;
        ll candidates[4] = {l, r, D / 2, D / 2 + 1};
        for (ll p : candidates) {
            if (l <= p && p <= r) ans = min(ans, ecc(p));
        }
        return ans;
    };

    // Find R by resolving only intervals that can hide a better vertex.
    ll best = LLONG_MAX;
    for (int i = 0; i < N; ++i) {
        if (exact[i] && lo[i] > 0 && lo[i] < D) {
            best = min(best, ecc(lo[i]));
        }
    }

    while (true) {
        int sel = -1;
        ll selMin = LLONG_MAX;
        ll selWidth = LLONG_MAX;

        for (int i = 0; i < N; ++i) {
            if (exact[i]) continue;
            ll m = minEcc(lo[i], hi[i]);
            if (m < best) {
                ll w = hi[i] - lo[i];
                if (sel == -1 || m < selMin ||
                    (m == selMin && w < selWidth)) {
                    sel = i;
                    selMin = m;
                    selWidth = w;
                }
            }
        }

        if (sel == -1) break;
        resolve(sel);
        if (lo[sel] > 0 && lo[sel] < D) {
            best = min(best, ecc(lo[sel]));
        }
    }

    ll R = best;
    const int K = N / 2;

    struct Counts {
        ll defL = 0, defR = 0, defT = 0;
        ll possL = 0, possR = 0, possT = 0;
        vector<int> amb;
    };

    auto getCounts = [&](ll p) -> Counts {
        Counts cnt;
        for (int i = 0; i < N; ++i) {
            if (exact[i]) {
                ll t = lo[i];
                if (t < p) {
                    ++cnt.defL;
                    ++cnt.possL;
                } else if (t > p) {
                    ++cnt.defR;
                    ++cnt.possR;
                } else {
                    ++cnt.defT;
                    ++cnt.possT;
                }
            } else {
                if (hi[i] < p) {
                    ++cnt.defL;
                    ++cnt.possL;
                } else if (lo[i] > p) {
                    ++cnt.defR;
                    ++cnt.possR;
                } else {
                    cnt.amb.push_back(i);
                    if (lo[i] < p) ++cnt.possL;
                    if (hi[i] > p) ++cnt.possR;
                    ++cnt.possT;
                }
            }
        }
        return cnt;
    };

    auto chooseAmb = [&](const vector<int>& v) -> int {
        int bestI = v[0];
        ll bestW = hi[bestI] - lo[bestI];
        for (int i : v) {
            ll w = hi[i] - lo[i];
            if (w < bestW) {
                bestW = w;
                bestI = i;
            }
        }
        return bestI;
    };

    // Verify the off-diameter branches at p.
    auto branchAnalyze = [&](ll p) -> bool {
        vector<int> U;
        for (int i = 0; i < N; ++i) {
            if (exact[i] && lo[i] == p) {
                ll h = B[i] - p;
                // A depth-one town is already a singleton component.
                if (h > 1) U.push_back(i);
            }
        }

        while ((int)U.size() > K) {
            int r = -1;
            int bestKnown = -1;
            for (int i : U) {
                int known = 0;
                for (int j : U) {
                    if (i != j && cache[i][j] != -1) ++known;
                }
                if (known > bestKnown ||
                    (known == bestKnown &&
                     (r == -1 || B[i] - p < B[r] - p))) {
                    bestKnown = known;
                    r = i;
                }
            }

            vector<int> parent(N);
            iota(parent.begin(), parent.end(), 0);
            auto find = [&](int x) -> int {
                while (parent[x] != x) {
                    parent[x] = parent[parent[x]];
                    x = parent[x];
                }
                return x;
            };
            auto unite = [&](int a, int b) {
                a = find(a);
                b = find(b);
                if (a != b) parent[a] = b;
            };

            vector<int> M{r};
            int needNon = (int)U.size() - K;
            int non = 0;
            bool certified = false;
            bool bad = false;

            auto process = [&](int x) -> int {
                bool same;
                if (find(r) == find(x)) {
                    same = true;
                } else {
                    ll d = getDist(r, x);
                    ll sum = (B[r] - p) + (B[x] - p);
                    if (d < sum) {
                        same = true;
                        unite(r, x);
                    } else {
                        same = false;
                    }
                }

                if (same) {
                    M.push_back(x);
                    if ((int)M.size() > K) return 2;
                } else {
                    ++non;
                    if (non >= needNon) return 1;
                }
                return 0;
            };

            // Use already known distances first.
            for (int x : U) {
                if (x == r) continue;
                if (cache[r][x] != -1) {
                    int z = process(x);
                    if (z == 1) {
                        certified = true;
                        break;
                    }
                    if (z == 2) {
                        bad = true;
                        break;
                    }
                }
            }

            if (bad) return false;

            if (!certified) {
                vector<int> rest;
                for (int x : U) {
                    if (x != r && cache[r][x] == -1) rest.push_back(x);
                }
                sort(rest.begin(), rest.end(), [&](int a, int b2) {
                    return llabs((B[a] - p) - (B[r] - p)) <
                           llabs((B[b2] - p) - (B[r] - p));
                });

                for (int x : rest) {
                    int z = process(x);
                    if (z == 1) {
                        certified = true;
                        break;
                    }
                    if (z == 2) {
                        bad = true;
                        break;
                    }
                }
            }

            if (bad) return false;

            vector<char> removed(N, false);
            for (int x : M) removed[x] = true;
            vector<int> newU;
            for (int x : U) {
                if (!removed[x]) newU.push_back(x);
            }
            U.swap(newU);
        }

        return true;
    };

    auto processCandidate = [&](ll p) -> bool {
        Counts cnt = getCounts(p);
        if (cnt.defL > K || cnt.defR > K) return false;

        // First establish that p is an actual path vertex.
        while (cnt.defT == 0) {
            if (cnt.amb.empty()) return false;
            int i = chooseAmb(cnt.amb);
            resolve(i);
            cnt = getCounts(p);
            if (cnt.defL > K || cnt.defR > K) return false;
        }

        while (true) {
            cnt = getCounts(p);
            if (cnt.defL > K || cnt.defR > K) return false;

            if (cnt.possL <= K && cnt.possR <= K && cnt.possT <= K) {
                return true;
            }

            if (cnt.amb.empty()) {
                return branchAnalyze(p);
            }

            int i = chooseAmb(cnt.amb);
            resolve(i);
        }
    };

    vector<ll> candidates;
    if (2 * R == D) {
        candidates.push_back(R);
    } else {
        candidates.push_back(D - R);
        candidates.push_back(R);
    }

    vector<ll> todo;
    for (ll p : candidates) {
        Counts cnt = getCounts(p);
        if (cnt.defL > K || cnt.defR > K) continue;
        if (cnt.defT == 0 && cnt.amb.empty()) continue;

        if (cnt.defT > 0 &&
            cnt.possL <= K && cnt.possR <= K && cnt.possT <= K) {
            cout << "! " << R << '\n' << flush;
            return 0;
        }
        todo.push_back(p);
    }

    sort(todo.begin(), todo.end(), [&](ll a, ll b2) {
        Counts ca = getCounts(a);
        Counts cb = getCounts(b2);
        bool ea = ca.defT > 0;
        bool eb = cb.defT > 0;
        if (ea != eb) return ea > eb;
        if (ca.amb.size() != cb.amb.size()) {
            return ca.amb.size() < cb.amb.size();
        }
        if (ca.possT != cb.possT) return ca.possT < cb.possT;
        return a < b2;
    });

    for (ll p : todo) {
        if (processCandidate(p)) {
            cout << "! " << R << '\n' << flush;
            return 0;
        }
    }

    cout << "! " << -R << '\n' << flush;
    return 0;
}

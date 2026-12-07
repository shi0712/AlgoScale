#include <bits/stdc++.h>
using namespace std;

bool taste(int c) {
    cout << "? " << c << '\n' << flush;
    string s;
    if (!(cin >> s)) exit(0);
    if (s == "E") exit(0);
    return s == "Y";
}

void resetMemory() {
    cout << "R\n" << flush;
}

[[noreturn]] void finish(int d) {
    cout << "! " << d << '\n' << flush;
    exit(0);
}

struct DSU {
    vector<int> p, sz;
    explicit DSU(int n) : p(n), sz(n, 1) {
        iota(p.begin(), p.end(), 0);
    }
    int find(int x) {
        while (p[x] != x) {
            p[x] = p[p[x]];
            x = p[x];
        }
        return x;
    }
    void unite(int a, int b) {
        a = find(a);
        b = find(b);
        if (a == b) return;
        if (sz[a] < sz[b]) swap(a, b);
        p[b] = a;
        sz[a] += sz[b];
    }
};

void solveK1(int n) {
    if (n == 1) finish(1);

    int dummy = -1;
    int N = n;
    if (n % 2 == 0) {
        dummy = n;
        N = n + 1;
    }

    vector<vector<unsigned char>> edge(N, vector<unsigned char>(N, 0));
    for (int i = 0; i < N; ++i) {
        for (int j = i + 1; j < N; ++j) {
            edge[i][j] = edge[j][i] = 1;
        }
    }

    vector<int> st = {0}, circuit;
    while (!st.empty()) {
        int v = st.back();
        int w = -1;
        for (int i = 0; i < N; ++i) {
            if (edge[v][i]) {
                w = i;
                break;
            }
        }
        if (w == -1) {
            circuit.push_back(v);
            st.pop_back();
        } else {
            edge[v][w] = edge[w][v] = 0;
            st.push_back(w);
        }
    }
    reverse(circuit.begin(), circuit.end());

    DSU dsu(n);
    vector<vector<unsigned char>> compared(n, vector<unsigned char>(n, 0));
    long long unresolved = 1LL * n * (n - 1) / 2;
    int components = n;

    auto processSegment = [&](const vector<int>& seg) {
        if (seg.size() < 2) return;
        resetMemory();

        for (int i = 0; i < (int)seg.size(); ++i) {
            bool y = taste(seg[i] + 1);
            if (i == 0) continue;

            int u = seg[i - 1];
            int v = seg[i];
            compared[u][v] = compared[v][u] = 1;

            int ru = dsu.find(u);
            int rv = dsu.find(v);
            if (ru == rv) continue;

            --unresolved;
            if (y) {
                for (int x = 0; x < n; ++x) {
                    if (dsu.find(x) != ru) continue;
                    for (int z = 0; z < n; ++z) {
                        if (dsu.find(z) == rv && !compared[x][z]) {
                            --unresolved;
                        }
                    }
                }
                dsu.unite(ru, rv);
                --components;
            }

            if (unresolved == 0) finish(components);
        }
    };

    vector<int> seg;
    for (int v : circuit) {
        if (v == dummy) {
            processSegment(seg);
            seg.clear();
        } else {
            seg.push_back(v);
        }
    }
    processSegment(seg);
    finish(components);
}

struct MergePlan {
    long long cost = LLONG_MAX;
    long long resets = LLONG_MAX;
    int q = 1;
};

MergePlan getMergePlan(int D, int b, int k, bool exact) {
    MergePlan best;

    auto consider = [&](int q) {
        q = max(1, min(b, q));
        int nb = (b + q - 1) / q;
        int p = k - q + 1;
        int nl = (D + p - 1) / p;

        long long cost = 1LL * nb * (D + 1LL * q * nl);
        long long resets = 1LL * nb * nl;
        if (nb > 1) {
            cost += b;
            ++resets;
        }

        if (cost < best.cost ||
            (cost == best.cost &&
             (resets < best.resets ||
              (resets == best.resets && q > best.q)))) {
            best = {cost, resets, q};
        }
    };

    if (exact || b <= 32) {
        for (int q = 1; q <= b; ++q) consider(q);
    } else {
        consider(1);
        consider(b);
        int mid = k / 2;
        for (int d = -3; d <= 3; ++d) consider(mid + d);
        consider(k / 3);
        consider(2 * k / 3);
    }
    return best;
}

pair<long long, long long> simulate(int D, int R, bool clean, int memLen,
                                    int b, int k) {
    long long cost = 0;
    long long resets = 0;

    while (R > 0) {
        int x = min(b, R);

        if (clean && memLen + x <= k + 1) {
            cost += x;
            if (memLen + x <= k) {
                memLen += x;
            } else {
                clean = false;
                memLen = k;
            }
        } else if (D + x <= k + 1) {
            cost += D + x;
            ++resets;
            if (D + x <= k) {
                clean = true;
                memLen = D + x;
            } else {
                clean = false;
                memLen = k;
            }
        } else {
            MergePlan mp = getMergePlan(D, x, k, false);
            cost += mp.cost;
            resets += mp.resets;
            clean = false;
            memLen = 0;
        }

        D += x;
        R -= x;
    }

    return {cost, resets};
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, k;
    if (!(cin >> n >> k)) return 0;

    if (k == 1) {
        solveK1(n);
        return 0;
    }

    vector<int> reps;
    reps.reserve(n);

    int d = 0;
    int pos = 0;
    bool clean = true;
    int memLen = 0;

    while (pos < n) {
        if ((int)reps.size() == 1 && clean) {
            int c = pos + 1;
            ++pos;

            bool seen = taste(c);
            if (seen) {
                reps[0] = c;
            } else {
                reps.push_back(c);
                ++d;
            }

            if (memLen < k) {
                ++memLen;
                clean = true;
            } else {
                memLen = k;
                clean = seen;
            }
            continue;
        }

        int D = (int)reps.size();
        int R = n - pos;
        int maxB = min(k, R);

        int bestB = 1;
        long long bestCost = LLONG_MAX;
        long long bestResets = LLONG_MAX;

        for (int b = 1; b <= maxB; ++b) {
            auto [cost, resets] = simulate(D, R, clean, memLen, b, k);
            if (cost < bestCost ||
                (cost == bestCost &&
                 (resets < bestResets ||
                  (resets == bestResets && b > bestB)))) {
                bestCost = cost;
                bestResets = resets;
                bestB = b;
            }
        }

        int b = bestB;
        int end = pos + b;

        bool noResetDirect = clean && memLen + b <= k + 1;
        bool resetDirect = !noResetDirect && D + b <= k + 1;

        if (noResetDirect || resetDirect) {
            int startMem;
            if (noResetDirect) {
                startMem = memLen;
            } else {
                resetMemory();
                for (int x : reps) taste(x);
                startMem = D;
            }

            bool allY = true;
            for (int i = pos; i < end; ++i) {
                int c = i + 1;
                bool seen = taste(c);
                if (!seen) {
                    reps.push_back(c);
                    ++d;
                    allY = false;
                } else if ((int)reps.size() == 1) {
                    reps[0] = c;
                }
            }

            int total = startMem + b;
            if (total <= k) {
                clean = true;
                memLen = total;
            } else {
                memLen = k;
                clean = allY && (int)reps.size() == 1;
            }
        } else {
            MergePlan mp = getMergePlan(D, b, k, true);
            int q = mp.q;
            int nb = (b + q - 1) / q;

            vector<unsigned char> candidate(b, 1);

            for (int start = 0; start < b; start += q) {
                int len = min(q, b - start);
                int lp = 0;
                int remaining = len;

                while (lp < D && remaining > 0) {
                    int p = min(D - lp, k - remaining + 1);
                    resetMemory();

                    for (int j = 0; j < p; ++j) {
                        taste(reps[lp + j]);
                    }

                    for (int j = start; j < start + len; ++j) {
                        if (!candidate[j]) continue;
                        if (taste(pos + j + 1)) {
                            candidate[j] = 0;
                            --remaining;
                        }
                    }

                    lp += p;
                }
            }

            vector<int> candidates;
            for (int j = 0; j < b; ++j) {
                if (candidate[j]) candidates.push_back(pos + j + 1);
            }

            if (nb == 1) {
                for (int c : candidates) {
                    reps.push_back(c);
                    ++d;
                }
            } else if (!candidates.empty()) {
                resetMemory();
                for (int c : candidates) {
                    if (!taste(c)) {
                        reps.push_back(c);
                        ++d;
                    }
                }
            }

            clean = false;
            memLen = 0;
        }

        pos = end;
    }

    finish(d);
}

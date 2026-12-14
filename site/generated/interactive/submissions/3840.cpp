#include <bits/stdc++.h>
using namespace std;

using ll = long long;
using ld = long double;

struct Query {
    int a, b, c;
    ll ans;
};

struct LPSolver {
    static constexpr ld EPS = 1e-11L;
    static constexpr ld INF = 1e100L;

    int m, n;
    vector<int> B, N;
    vector<vector<ld>> D;

    LPSolver(const vector<vector<ld>>& A,
             const vector<ld>& b,
             const vector<ld>& c)
        : m((int)b.size()), n((int)c.size()),
          B(m), N(n + 1), D(m + 2, vector<ld>(n + 2, 0)) {
        for (int i = 0; i < m; ++i)
            for (int j = 0; j < n; ++j)
                D[i][j] = A[i][j];

        for (int i = 0; i < m; ++i) {
            B[i] = n + i;
            D[i][n] = -1;
            D[i][n + 1] = b[i];
        }

        for (int j = 0; j < n; ++j) {
            N[j] = j;
            D[m][j] = -c[j];
        }

        N[n] = -1;
        D[m + 1][n] = 1;
    }

    void pivot(int r, int s) {
        ld inv = 1.0L / D[r][s];

        for (int i = 0; i < m + 2; ++i) {
            if (i == r) continue;
            for (int j = 0; j < n + 2; ++j) {
                if (j == s) continue;
                D[i][j] -= D[r][j] * D[i][s] * inv;
            }
        }

        for (int j = 0; j < n + 2; ++j)
            if (j != s)
                D[r][j] *= inv;

        for (int i = 0; i < m + 2; ++i)
            if (i != r)
                D[i][s] *= -inv;

        D[r][s] = inv;
        swap(B[r], N[s]);
    }

    bool simplex(int phase) {
        int x = (phase == 1 ? m + 1 : m);

        while (true) {
            int s = -1;
            for (int j = 0; j <= n; ++j) {
                if (phase == 2 && N[j] == -1) continue;
                if (s == -1 ||
                    D[x][j] < D[x][s] - EPS ||
                    (fabsl(D[x][j] - D[x][s]) <= EPS && N[j] < N[s])) {
                    s = j;
                }
            }

            if (D[x][s] >= -EPS) return true;

            int r = -1;
            for (int i = 0; i < m; ++i) {
                if (D[i][s] <= EPS) continue;
                if (r == -1 ||
                    D[i][n + 1] / D[i][s] <
                        D[r][n + 1] / D[r][s] - EPS ||
                    (fabsl(D[i][n + 1] / D[i][s] -
                           D[r][n + 1] / D[r][s]) <= EPS &&
                     B[i] < B[r])) {
                    r = i;
                }
            }

            if (r == -1) return false;
            pivot(r, s);
        }
    }

    // Returns -INF if infeasible, INF if unbounded, otherwise optimum.
    ld solve(vector<ld>& x) {
        int r = 0;
        for (int i = 1; i < m; ++i)
            if (D[i][n + 1] < D[r][n + 1])
                r = i;

        if (D[r][n + 1] < -EPS) {
            pivot(r, n);

            if (!simplex(1) || D[m + 1][n + 1] < -EPS)
                return -INF;

            if (fabsl(D[m + 1][n + 1]) > EPS)
                return -INF;

            int artRow = -1;
            for (int i = 0; i < m; ++i) {
                if (B[i] == -1) {
                    artRow = i;
                    break;
                }
            }

            if (artRow != -1) {
                int s = 0;
                for (int j = 1; j <= n; ++j) {
                    if (D[artRow][j] < D[artRow][s] - EPS ||
                        (fabsl(D[artRow][j] - D[artRow][s]) <= EPS &&
                         N[j] < N[s])) {
                        s = j;
                    }
                }
                pivot(artRow, s);
            }
        }

        if (!simplex(2)) return INF;

        x.assign(n, 0);
        for (int i = 0; i < m; ++i)
            if (B[i] < n)
                x[B[i]] = D[i][n + 1];

        return D[m][n + 1];
    }
};

static vector<array<int, 5>> weakOrders;

static void generateWeakOrders() {
    for (int code = 0; code < 3125; ++code) {
        int t = code;
        array<int, 5> r{};
        bool used[5] = {};
        int mx = 0;

        for (int i = 0; i < 5; ++i) {
            r[i] = t % 5;
            t /= 5;
            used[r[i]] = true;
            mx = max(mx, r[i]);
        }

        bool ok = true;
        for (int x = 0; x <= mx; ++x)
            if (!used[x]) ok = false;
        for (int x = mx + 1; x < 5; ++x)
            if (used[x]) ok = false;

        if (ok) weakOrders.push_back(r);
    }
}

static vector<vector<ld>> buildRows(const array<int, 5>& rank,
                                    const vector<Query>& queries,
                                    int& equationCount) {
    vector<vector<ld>> rows;

    // Equal values inside each weak-order block.
    for (int i = 0; i < 5; ++i) {
        for (int j = i + 1; j < 5; ++j) {
            if (rank[i] == rank[j]) {
                vector<ld> row(6, 0);
                row[i] = 1;
                row[j] = -1;
                row[5] = 0;
                rows.push_back(row);
            }
        }
    }

    // Query equations: value(min rank) + value(max rank) = answer.
    for (const auto& q : queries) {
        int ids[3] = {q.a, q.b, q.c};

        int lo = ids[0], hi = ids[0];
        for (int k = 1; k < 3; ++k) {
            if (rank[ids[k]] < rank[lo]) lo = ids[k];
            if (rank[ids[k]] > rank[hi]) hi = ids[k];
        }

        vector<ld> row(6, 0);
        row[lo] += 1;
        row[hi] += 1;
        row[5] = (ld)q.ans;
        rows.push_back(row);
    }

    equationCount = (int)rows.size();
    return rows;
}

struct GaussResult {
    bool consistent = false;
    int rank = 0;
    array<ld, 5> sol{};
};

static GaussResult gaussianSolve(vector<vector<ld>> mat) {
    GaussResult res;
    int m = (int)mat.size();
    const ld EPS = 1e-12L;

    array<int, 5> where;
    where.fill(-1);

    int row = 0;
    for (int col = 0; col < 5 && row < m; ++col) {
        int sel = -1;
        for (int i = row; i < m; ++i) {
            if (sel == -1 || fabsl(mat[i][col]) > fabsl(mat[sel][col]))
                sel = i;
        }

        if (sel == -1 || fabsl(mat[sel][col]) < EPS)
            continue;

        swap(mat[row], mat[sel]);

        ld div = mat[row][col];
        for (int j = col; j <= 5; ++j)
            mat[row][j] /= div;

        for (int i = 0; i < m; ++i) {
            if (i == row) continue;
            ld factor = mat[i][col];
            if (fabsl(factor) < EPS) continue;
            for (int j = col; j <= 5; ++j)
                mat[i][j] -= factor * mat[row][j];
        }

        where[col] = row;
        ++row;
    }

    for (int i = row; i < m; ++i) {
        bool allZero = true;
        for (int j = 0; j < 5; ++j) {
            if (fabsl(mat[i][j]) > 1e-9L) {
                allZero = false;
                break;
            }
        }
        if (allZero && fabsl(mat[i][5]) > 1e-7L) {
            res.consistent = false;
            return res;
        }
    }

    res.consistent = true;
    res.rank = row;

    if (row == 5) {
        for (int col = 0; col < 5; ++col) {
            if (where[col] == -1) {
                res.consistent = false;
                return res;
            }
            res.sol[col] = mat[where[col]][5];
        }
    }

    return res;
}

static bool realFeasibleWeakOrder(const array<int, 5>& rank,
                                  const vector<Query>& queries,
                                  int eqCount) {
    vector<vector<ld>> rows = buildRows(rank, queries, eqCount);

    vector<vector<ld>> A;
    vector<ld> b;

    for (const auto& row : rows) {
        vector<ld> a1(5), a2(5);
        for (int j = 0; j < 5; ++j) {
            a1[j] = row[j];
            a2[j] = -row[j];
        }
        A.push_back(a1);
        b.push_back(row[5]);
        A.push_back(a2);
        b.push_back(-row[5]);
    }

    // Strictly increasing values between different rank blocks.
    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 5; ++j) {
            if (rank[i] < rank[j]) {
                vector<ld> a(5, 0);
                a[i] = 1;
                a[j] = -1;
                A.push_back(a);
                b.push_back(-1.0L);
            }
        }
    }

    // Upper bound c_i <= 1e9. Lower bound is handled by simplex x >= 0.
    for (int i = 0; i < 5; ++i) {
        vector<ld> a(5, 0);
        a[i] = 1;
        A.push_back(a);
        b.push_back(1e9L);
    }

    vector<ld> objective(5, 0);
    LPSolver lp(A, b, objective);
    vector<ld> solution;
    ld value = lp.solve(solution);

    return value > -1e90L;
}

static bool integerValidForOrder(const array<int, 5>& rank,
                                 const array<ll, 5>& val,
                                 const vector<Query>& queries) {
    for (int i = 0; i < 5; ++i) {
        if (val[i] < 0 || val[i] > 1000000000LL)
            return false;
    }

    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 5; ++j) {
            if (rank[i] < rank[j] && !(val[i] < val[j]))
                return false;
            if (rank[i] == rank[j] && val[i] != val[j])
                return false;
        }
    }

    for (const auto& q : queries) {
        ll mn = min({val[q.a], val[q.b], val[q.c]});
        ll mx = max({val[q.a], val[q.b], val[q.c]});
        if (mn + mx != q.ans)
            return false;
    }

    return true;
}

static bool findUniqueBootstrap(const vector<Query>& queries,
                                int queryIndex,
                                int totalAvailable,
                                array<ll, 5>& answer) {
    set<array<ll, 5>> candidates;

    for (const auto& rank : weakOrders) {
        int eqCount = 0;
        vector<vector<ld>> rows = buildRows(rank, queries, eqCount);
        GaussResult gr = gaussianSolve(rows);

        if (!gr.consistent || gr.rank != 5)
            continue;

        array<ll, 5> val{};
        bool integral = true;

        for (int i = 0; i < 5; ++i) {
            ld rounded = roundl(gr.sol[i]);
            if (fabsl(gr.sol[i] - rounded) > 1e-3L ||
                rounded < -1e-3L || rounded > 1e9L + 1e-3L) {
                integral = false;
                break;
            }
            val[i] = (ll)rounded;
        }

        if (!integral) continue;
        if (!integerValidForOrder(rank, val, queries)) continue;

        candidates.insert(val);
    }

    if (candidates.size() != 1)
        return false;

    answer = *candidates.begin();

    // If this is the last possible bootstrap query, accept the unique candidate.
    if (queryIndex + 1 == totalAvailable)
        return true;

    // Ensure no underdetermined real solution with another ordering exists.
    for (const auto& rank : weakOrders) {
        int eqCount = 0;
        vector<vector<ld>> rows = buildRows(rank, queries, eqCount);
        GaussResult gr = gaussianSolve(rows);

        if (!gr.consistent || gr.rank == 5)
            continue;

        if (realFeasibleWeakOrder(rank, queries, eqCount))
            return false;
    }

    return true;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    generateWeakOrders();

    auto ask = [&](int i, int j, int k) -> ll {
        cout << "? " << (i + 1) << ' ' << (j + 1) << ' ' << (k + 1) << endl;
        ll ans;
        cin >> ans;
        if (!cin || ans < 0) {
            exit(0);
        }
        return ans;
    };

    const vector<array<int, 3>> firstFiveQueries = {
        {0, 1, 2}, // 123
        {0, 1, 3}, // 124
        {0, 2, 3}, // 134
        {1, 2, 3}, // 234
        {0, 1, 4}, // 125
        {1, 2, 4}, // 235
        {0, 2, 4}, // 135
        {0, 3, 4}, // 145
        {1, 3, 4}, // 245
        {2, 3, 4}  // 345
    };

    vector<Query> asked;
    array<ll, 5> firstFive{};
    bool bootstrapped = false;

    for (int qi = 0; qi < (int)firstFiveQueries.size(); ++qi) {
        auto tri = firstFiveQueries[qi];
        ll ans = ask(tri[0], tri[1], tri[2]);
        asked.push_back({tri[0], tri[1], tri[2], ans});

        array<ll, 5> candidate{};
        if (findUniqueBootstrap(asked, qi,
                                (int)firstFiveQueries.size(),
                                candidate)) {
            firstFive = candidate;
            bootstrapped = true;
            break;
        }
    }

    // With all ten triples, the values of the first five positions are determined.
    if (!bootstrapped) {
        array<ll, 5> candidate{};
        if (findUniqueBootstrap(asked,
                                (int)firstFiveQueries.size() - 1,
                                (int)firstFiveQueries.size(),
                                candidate)) {
            firstFive = candidate;
            bootstrapped = true;
        }
    }

    if (!bootstrapped) {
        // This should never happen for valid input.
        return 0;
    }

    vector<ll> result(n, 0);
    for (int i = 0; i < 5; ++i)
        result[i] = firstFive[i];

    map<ll, vector<int>> positionsByValue;
    int duplicatePos1 = -1, duplicatePos2 = -1;

    for (int i = 0; i < 5; ++i) {
        positionsByValue[result[i]].push_back(i);
        if (positionsByValue[result[i]].size() >= 2 &&
            duplicatePos1 == -1) {
            duplicatePos1 = positionsByValue[result[i]][0];
            duplicatePos2 = positionsByValue[result[i]][1];
        }
    }

    for (int idx = 5; idx < n; ++idx) {
        ll x;

        if (duplicatePos1 != -1) {
            ll v = result[duplicatePos1];
            ll response = ask(idx, duplicatePos1, duplicatePos2);
            x = response - v;
        } else {
            auto it = positionsByValue.begin();
            auto nxt = next(it);

            ll bestGap = LLONG_MAX;
            ll a = 0, b = 0;
            int posA = -1, posB = -1;

            while (nxt != positionsByValue.end()) {
                ll gap = nxt->first - it->first;
                if (gap < bestGap) {
                    bestGap = gap;
                    a = it->first;
                    b = nxt->first;
                    posA = it->second[0];
                    posB = nxt->second[0];
                }
                ++it;
                ++nxt;
            }

            ll response = ask(idx, posA, posB);
            ll anchorSum = a + b;

            if (response < anchorSum) {
                x = response - b;
            } else if (response > anchorSum) {
                x = response - a;
            } else {
                // x lies in [a, b]. Use two anchors on one side of this interval.
                auto upper = positionsByValue.upper_bound(b);
                vector<pair<ll, int>> above;

                auto u = upper;
                while (u != positionsByValue.end() && above.size() < 2) {
                    above.push_back({u->first, u->second[0]});
                    ++u;
                }

                if (above.size() >= 2) {
                    ll c1 = above[0].first;
                    ll c2 = above[1].first;
                    int p1 = above[0].second;
                    int p2 = above[1].second;

                    ll response2 = ask(idx, p1, p2);
                    x = response2 - max(c1, c2);
                } else {
                    vector<pair<ll, int>> below;
                    auto d = positionsByValue.begin();
                    while (d != positionsByValue.end() && below.size() < 2) {
                        below.push_back({d->first, d->second[0]});
                        ++d;
                    }

                    ll c1 = below[0].first;
                    ll c2 = below[1].first;
                    int p1 = below[0].second;
                    int p2 = below[1].second;

                    ll response2 = ask(idx, p1, p2);
                    x = response2 - min(c1, c2);
                }
            }
        }

        result[idx] = x;
        positionsByValue[x].push_back(idx);

        if (duplicatePos1 == -1 &&
            positionsByValue[x].size() >= 2) {
            duplicatePos1 = positionsByValue[x][0];
            duplicatePos2 = positionsByValue[x][1];
        }
    }

    cout << "!";
    for (int i = 0; i < n; ++i)
        cout << ' ' << result[i];
    cout << endl;

    return 0;
}

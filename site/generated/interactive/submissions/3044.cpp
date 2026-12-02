#include <bits/stdc++.h>
using namespace std;

long long ask(int i, int j, int k) {
    cout << "? " << i << " " << j << " " << k << endl;
    long long r;
    if (!(cin >> r)) exit(0);
    return r;
}

bool solve_perm(const vector<array<int,3>>& queries,
                const vector<long long>& responses,
                const vector<int>& perm,
                vector<long long>& vals) {
    int pos[5];
    for (int i = 0; i < 5; ++i) pos[perm[i]] = i;

    long double mat[10][6] = {};
    for (int e = 0; e < 10; ++e) {
        int p[3] = {pos[queries[e][0]], pos[queries[e][1]], pos[queries[e][2]]};
        int mn = min({p[0], p[1], p[2]});
        int mx = max({p[0], p[1], p[2]});
        mat[e][mn] += 1.0;
        mat[e][mx] += 1.0;
        mat[e][5] = (long double)responses[e];
    }

    int row = 0;
    vector<int> pivots;
    for (int col = 0; col < 5; ++col) {
        int piv = -1;
        for (int i = row; i < 10; ++i) {
            if (std::abs(mat[i][col]) > 1e-9) {
                piv = i;
                break;
            }
        }
        if (piv == -1) continue;
        swap(mat[row], mat[piv]);
        long double div = mat[row][col];
        for (int j = col; j <= 5; ++j) mat[row][j] /= div;
        for (int i = 0; i < 10; ++i) {
            if (i != row && std::abs(mat[i][col]) > 1e-9) {
                long double fac = mat[i][col];
                for (int j = col; j <= 5; ++j) mat[i][j] -= fac * mat[row][j];
            }
        }
        pivots.push_back(col);
        ++row;
    }

    if (row != 5) return false;

    for (int i = row; i < 10; ++i) {
        bool all_zero = true;
        for (int j = 0; j < 5; ++j) {
            if (std::abs(mat[i][j]) > 1e-9L) {
                all_zero = false;
                break;
            }
        }
        if (all_zero && std::abs(mat[i][5]) > 1e-9) return false;
    }

    vector<long double> x(5, 0.0L);
    for (int i = 0; i < 5; ++i) x[pivots[i]] = mat[i][5];

    vals.resize(5);
    for (int i = 0; i < 5; ++i) vals[i] = llround(x[i]);

    for (int e = 0; e < 10; ++e) {
        int p[3] = {pos[queries[e][0]], pos[queries[e][1]], pos[queries[e][2]]};
        int mn = min({p[0], p[1], p[2]});
        int mx = max({p[0], p[1], p[2]});
        if (vals[mn] + vals[mx] != responses[e]) return false;
    }

    for (int i = 0; i < 4; ++i) {
        if (vals[i] > vals[i + 1]) return false;
    }
    return true;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    vector<long long> val(n, 0);

    vector<array<int,3>> init_queries;
    vector<long long> init_responses;
    for (int i = 0; i < 5; ++i)
        for (int j = i + 1; j < 5; ++j)
            for (int k = j + 1; k < 5; ++k)
                init_queries.push_back({i, j, k});

    for (const auto& q : init_queries) {
        init_responses.push_back(ask(q[0] + 1, q[1] + 1, q[2] + 1));
    }

    vector<int> perm = {0, 1, 2, 3, 4};
    bool found = false;
    do {
        vector<long long> vals;
        if (solve_perm(init_queries, init_responses, perm, vals)) {
            for (int p = 0; p < 5; ++p) val[perm[p]] = vals[p];
            found = true;
            break;
        }
    } while (next_permutation(perm.begin(), perm.end()));

    if (!found) return 0;

    vector<pair<long long,int>> known;
    for (int i = 0; i < 5; ++i) known.push_back({val[i], i});
    sort(known.begin(), known.end());

    for (int i = 5; i < n; ++i) {
        int m = (int)known.size();
        long long best_diff = LLONG_MAX;
        int best_a = -1, best_b = -1, best_k = -1;

        for (int a = 0; a + 1 < m; ++a) {
            long long diff = known[a + 1].first - known[a].first;
            if (diff >= best_diff) continue;

            int k = -1;
            if (diff == 0) {
                // equal pair: no separate minimum is needed
            } else if (a > 0) {
                k = 0; // known[0] <= known[a]
            } else {
                // a == 0: need another element with the minimum value
                for (int t = 2; t < m; ++t) {
                    if (known[t].first == known[0].first) {
                        k = t;
                        break;
                    }
                }
            }

            if (k != -1 || diff == 0) {
                best_diff = diff;
                best_a = a;
                best_b = a + 1;
                best_k = k;
                if (diff == 0) break;
            }
        }

        int a_idx = known[best_a].second;
        int b_idx = known[best_b].second;
        long long a_val = known[best_a].first;
        long long b_val = known[best_b].first;

        long long q1 = ask(a_idx + 1, b_idx + 1, i + 1);
        if (a_val == b_val) {
            val[i] = q1 - a_val;
        } else if (q1 != a_val + b_val) {
            if (q1 < a_val + b_val) {
                val[i] = q1 - b_val;
            } else {
                val[i] = q1 - a_val;
            }
        } else {
            int min_idx = known[best_k].second;
            long long min_val = known[best_k].first;
            long long q2 = ask(a_idx + 1, min_idx + 1, i + 1);
            val[i] = q2 - min_val;
        }

        auto it = lower_bound(known.begin(), known.end(), make_pair(val[i], i));
        known.insert(it, {val[i], i});
    }

    cout << "!";
    for (int i = 0; i < n; ++i) cout << " " << val[i];
    cout << endl;

    return 0;
}

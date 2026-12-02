#include <bits/stdc++.h>
using namespace std;

int n, N, M;
vector<pair<int,int>> bars;
vector<uint64_t> C;
vector<vector<int>> cover_cells;
vector<int> popcount_C;
vector<int> dfs_order;

vector<uint64_t> F;
vector<int> V_obs;

int assign_count[12][6000];
int mismatch_count[12][6000];
int x[60];
int x_sol[60];
int sol_count;
bool stop_search;

void dfs(int level) {
    if (stop_search) return;
    if (level == N) {
        for (int k = 0; k <= M; ++k) {
            int sum = 0;
            for (int p = 1; p <= n; ++p) {
                if (mismatch_count[p][k] == 0 && assign_count[p][k] == popcount_C[p]) {
                    ++sum;
                }
            }
            if (sum != V_obs[k]) return;
        }
        ++sol_count;
        if (sol_count == 1) {
            for (int i = 0; i < N; ++i) x_sol[i] = x[i];
        } else {
            stop_search = true;
        }
        return;
    }
    int b = dfs_order[level];
    for (int val = 0; val <= 1; ++val) {
        x[b] = val;
        struct Change { int p, k; bool mis; };
        vector<Change> changes;
        changes.reserve(cover_cells[b].size() * (M + 1));
        for (int p : cover_cells[b]) {
            for (int k = 0; k <= M; ++k) {
                ++assign_count[p][k];
                bool mis = (val != ((F[k] >> b) & 1));
                if (mis) ++mismatch_count[p][k];
                changes.push_back({p, k, mis});
            }
        }
        bool ok = true;
        for (int k = 0; k <= M && ok; ++k) {
            int mn = 0, mx = 0;
            for (int p = 1; p <= n; ++p) {
                if (mismatch_count[p][k] > 0) {
                    // y = 0
                } else if (assign_count[p][k] == popcount_C[p]) {
                    ++mn; ++mx;
                } else {
                    ++mx;
                }
            }
            if (V_obs[k] < mn || V_obs[k] > mx) {
                ok = false;
            }
        }
        if (ok) {
            dfs(level + 1);
        }
        for (const auto &ch : changes) {
            --assign_count[ch.p][ch.k];
            if (ch.mis) --mismatch_count[ch.p][ch.k];
        }
        if (stop_search) return;
    }
    x[b] = 0;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cin >> n;
    int V;
    cin >> V;

    for (int i = 1; i <= n; ++i)
        for (int j = i; j <= n; ++j)
            bars.push_back({i, j});
    N = (int)bars.size();

    C.assign(n + 1, 0);
    cover_cells.assign(N, {});
    popcount_C.assign(n + 1, 0);
    for (int b = 0; b < N; ++b) {
        int i = bars[b].first, j = bars[b].second;
        for (int p = i; p <= j; ++p) {
            C[p] |= (1ULL << b);
            cover_cells[b].push_back(p);
        }
    }
    for (int p = 1; p <= n; ++p) {
        popcount_C[p] = __builtin_popcountll(C[p]);
    }

    dfs_order.resize(N);
    iota(dfs_order.begin(), dfs_order.end(), 0);
    sort(dfs_order.begin(), dfs_order.end(), [&](int a, int b) {
        return (bars[a].second - bars[a].first) > (bars[b].second - bars[b].first);
    });

    V_obs.push_back(V);
    F.push_back(0);
    uint64_t flipped_mask = 0;
    M = 0;

    vector<vector<int>> orders;
    {
        vector<int> ord1(N);
        iota(ord1.begin(), ord1.end(), 0);
        sort(ord1.begin(), ord1.end(), [&](int a, int b) {
            return (bars[a].second - bars[a].first) > (bars[b].second - bars[b].first);
        });
        orders.push_back(ord1);
    }
    {
        vector<int> ord2(N);
        iota(ord2.begin(), ord2.end(), 0);
        sort(ord2.begin(), ord2.end(), [&](int a, int b) {
            return (bars[a].second - bars[a].first) < (bars[b].second - bars[b].first);
        });
        orders.push_back(ord2);
    }
    {
        vector<int> ord3(N);
        iota(ord3.begin(), ord3.end(), 0);
        orders.push_back(ord3);
    }
    {
        vector<int> ord4(N);
        iota(ord4.begin(), ord4.end(), 0);
        reverse(ord4.begin(), ord4.end());
        orders.push_back(ord4);
    }

    bool unique = false;
    int pass = 0;
    mt19937 rng(12345);
    while (!unique) {
        vector<int> rnd(N);
        iota(rnd.begin(), rnd.end(), 0);
        shuffle(rnd.begin(), rnd.end(), rng);
        const vector<int>& cur_order = rnd;
        for (int b : cur_order) {
            cout << bars[b].first << " " << bars[b].second << endl;
            int newV;
            cin >> newV;
            if (!cin) return 0;
            if (newV == n) return 0;
            V_obs.push_back(newV);
            F.push_back(F.back() ^ (1ULL << b));
            flipped_mask ^= (1ULL << b);
            M = (int)V_obs.size() - 1;

            sol_count = 0;
            stop_search = false;
            memset(assign_count, 0, sizeof(assign_count));
            memset(mismatch_count, 0, sizeof(mismatch_count));
            dfs(0);

            if (sol_count == 1) {
                unique = true;
                break;
            }
        }
        ++pass;
        if (pass > 100) {
            if (sol_count == 1) unique = true;
            else break;
        }
    }

    uint64_t current_active = 0;
    for (int b = 0; b < N; ++b) {
        if (x_sol[b]) current_active |= (1ULL << b);
    }
    uint64_t to_flip = current_active ^ flipped_mask;

    for (int b = 0; b < N; ++b) {
        if ((to_flip >> b) & 1) {
            cout << bars[b].first << " " << bars[b].second << endl;
            int newV;
            cin >> newV;
            if (!cin) return 0;
            if (newV == n) return 0;
            flipped_mask ^= (1ULL << b);
        }
    }

    return 0;
}

#include <bits/stdc++.h>
using namespace std;

static int n;
static int g;
static const size_t CAP = 8000;

static vector<vector<uint16_t>> reps;
static vector<vector<uint16_t>> invs;

static int ask(int i, int j) {
    cout << "? " << i << ' ' << j << '\n' << flush;
    int x;
    if (!(cin >> x) || x < 0) exit(0);
    return x;
}

static bool build_candidates(const vector<int>& row, int q) {
    reps.clear();
    reps.reserve(CAP);

    unordered_map<uint64_t, vector<int>> seen;
    seen.reserve(CAP * 2 + 16);

    vector<int> b(n), rem;
    vector<uint16_t> p(n);
    vector<unsigned char> used(n);

    const int k = n - q;

    for (int a = 0; a < n; ++a) {
        fill(used.begin(), used.end(), 0);
        bool ok = true;

        for (int j = 0; j < q; ++j) {
            int v = row[j] ^ a;
            if (v < 0 || v >= n) {
                ok = false;
                break;
            }
            b[j] = v;
            used[v] = 1;
        }
        if (!ok) continue;

        rem.clear();
        for (int v = 0; v < n; ++v) {
            if (!used[v]) rem.push_back(v);
        }
        if ((int)rem.size() != k) continue;

        do {
            for (int t = 0; t < k; ++t) b[q + t] = rem[t];
            if (b[a] != 0) continue;

            for (int j = 0; j < n; ++j) p[b[j]] = (uint16_t)j;

            uint64_t h = 0x9E3779B97F4A7C15ULL;
            for (int i = 0; i < n; ++i) {
                uint64_t x = (uint16_t)(p[i] ^ p[0]);
                uint64_t y = (uint16_t)(b[i] ^ b[0]);
                h ^= x + 0x9E3779B97F4A7C15ULL + (h << 6) + (h >> 2);
                h ^= y + 0xC2B2AE3D27D4EB4FULL + (h << 6) + (h >> 2);
                h *= 0xFF51AFD7ED558CCDULL;
                h ^= h >> 32;
            }

            auto &bucket = seen[h];
            bool same = false;

            for (int idx : bucket) {
                int c = (int)p[0] ^ (int)reps[idx][0];
                if (c >= g) continue;

                bool eq = true;
                for (int i = 0; i < n; ++i) {
                    int want = (int)p[i] ^ c;
                    if ((int)reps[idx][i] != want || (int)p[i ^ c] != want) {
                        eq = false;
                        break;
                    }
                }
                if (eq) {
                    same = true;
                    break;
                }
            }

            if (!same) {
                if (reps.size() >= CAP) return false;
                reps.push_back(p);
                bucket.push_back((int)reps.size() - 1);
            }
        } while (next_permutation(rem.begin(), rem.end()));
    }

    return true;
}

static void build_inverses() {
    invs.clear();
    invs.resize(reps.size());
    for (size_t r = 0; r < reps.size(); ++r) {
        invs[r].resize(n);
        for (int i = 0; i < n; ++i) {
            invs[r][reps[r][i]] = (uint16_t)i;
        }
    }
}

static pair<int, int> choose_query() {
    const int R = (int)reps.size();
    const int sample = min(R, 8);

    vector<pair<int, int>> vp(n), vb(n);

    for (int i = 0; i < n; ++i) {
        int distinct = 0;
        for (int r = 0; r < sample; ++r) {
            bool seen = false;
            for (int t = 0; t < r; ++t) {
                if (reps[t][i] == reps[r][i]) {
                    seen = true;
                    break;
                }
            }
            if (!seen) ++distinct;
        }
        vp[i] = {distinct, i};
    }

    for (int j = 0; j < n; ++j) {
        int distinct = 0;
        for (int r = 0; r < sample; ++r) {
            bool seen = false;
            for (int t = 0; t < r; ++t) {
                if (invs[t][j] == invs[r][j]) {
                    seen = true;
                    break;
                }
            }
            if (!seen) ++distinct;
        }
        vb[j] = {distinct, j};
    }

    auto cmp = [](const pair<int, int>& x, const pair<int, int>& y) {
        if (x.first != y.first) return x.first > y.first;
        return x.second < y.second;
    };
    sort(vp.begin(), vp.end(), cmp);
    sort(vb.begin(), vb.end(), cmp);

    const int K = min(n, 24);
    vector<int> ci, cj;
    ci.reserve(K);
    cj.reserve(K);
    for (int t = 0; t < K; ++t) {
        ci.push_back(vp[t].second);
        cj.push_back(vb[t].second);
    }

    vector<int> vals(R);
    int best_i = -1, best_j = -1;
    int best_distinct = 1;
    int best_max = INT_MAX;

    for (int i : ci) {
        for (int j : cj) {
            for (int r = 0; r < R; ++r) {
                vals[r] = (int)reps[r][i] ^ (int)invs[r][j];
            }
            sort(vals.begin(), vals.end());

            int distinct = 0;
            int max_group = 0;
            int run = 0;
            for (int t = 0; t < R; ++t) {
                if (t == 0 || vals[t] != vals[t - 1]) {
                    ++distinct;
                    run = 1;
                } else {
                    ++run;
                }
                max_group = max(max_group, run);
            }

            if (distinct > best_distinct ||
                (distinct == best_distinct && max_group < best_max)) {
                best_distinct = distinct;
                best_max = max_group;
                best_i = i;
                best_j = j;
            }
        }
    }

    if (best_i != -1) return {best_i, best_j};

    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            int x = (int)reps[0][i] ^ (int)invs[0][j];
            int y = (int)reps[1][i] ^ (int)invs[1][j];
            if (x != y) return {i, j};
        }
    }

    return {-1, -1};
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> n)) return 0;
    g = n & -n;

    long long fact = 1;
    int k = 1;
    const int max_k = min(n, 8);
    const long long budget = 180000000LL;

    for (int kk = 1; kk <= max_k; ++kk) {
        if (kk > 1) fact *= kk;
        if (fact * 1LL * n * n <= budget) k = kk;
        else break;
    }

    int q = n - k;
    vector<int> row;
    row.reserve(n);

    for (int j = 0; j < q; ++j) {
        row.push_back(ask(0, j));
    }

    while (!build_candidates(row, q)) {
        vector<vector<uint16_t>>().swap(reps);
        vector<vector<uint16_t>>().swap(invs);
        if (q == n) return 0;
        row.push_back(ask(0, q));
        ++q;
    }

    while (reps.size() > 1) {
        if (invs.size() != reps.size()) build_inverses();

        pair<int, int> query = choose_query();
        if (query.first < 0) {
            reps.erase(reps.begin() + 1);
            invs.erase(invs.begin() + 1);
            continue;
        }

        int answer = ask(query.first, query.second);

        size_t w = 0;
        for (size_t r = 0; r < reps.size(); ++r) {
            int value = (int)reps[r][query.first] ^ (int)invs[r][query.second];
            if (value == answer) {
                if (w != r) {
                    reps[w] = std::move(reps[r]);
                    invs[w] = std::move(invs[r]);
                }
                ++w;
            }
        }
        reps.resize(w);
        invs.resize(w);
    }

    const vector<uint16_t>& p = reps[0];

    long long count = 0;
    for (int c = 0; c < g; ++c) {
        bool ok = true;
        for (int i = 0; i < n; ++i) {
            if ((int)p[i ^ c] != ((int)p[i] ^ c)) {
                ok = false;
                break;
            }
        }
        if (ok) ++count;
    }

    cout << "!\n";
    cout << count << '\n';
    for (int i = 0; i < n; ++i) {
        if (i) cout << ' ';
        cout << (int)p[i];
    }
    cout << '\n' << flush;
    return 0;
}

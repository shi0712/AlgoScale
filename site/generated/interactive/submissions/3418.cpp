#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n) || n <= 0) {
        return 0;
    }

    auto query = [&](int l, int r) -> long long {
        cout << "? " << l << ' ' << r << '\n';
        cout.flush();
        long long res;
        if (!(cin >> res) || res < 0) {
            exit(0);
        }
        return res;
    };

    vector<int> p;
    vector<long long> v;
    p.reserve(n);
    v.reserve(n);

    int pos = 1;
    int ones_mask = 0; // bitmask of last 3 gaps being 1
    int ones_cnt = 0;

    while (pos <= n) {
        int start_step = (ones_cnt >= 2 || pos == n) ? 1 : 2;
        int cur = pos + start_step - 1;
        long long res = query(pos, cur);

        int found_pos = -1;
        long long found_val = 0;

        if (res > 0) {
            if (start_step == 1) {
                found_pos = pos;
                found_val = res;
            } else {
                long long r1 = query(pos, pos);
                if (r1 > 0) {
                    found_pos = pos;
                    found_val = r1;
                } else {
                    found_pos = pos + 1;
                    found_val = res;
                }
            }
        } else {
            int prev = cur;
            int step = start_step;
            int hi = -1;
            long long hi_ans = 0;

            while (prev < n) {
                int nxt = min(n, prev + step);
                long long q = query(pos, nxt);
                if (q == 0) {
                    prev = nxt;
                    step <<= 1;
                } else {
                    hi = nxt;
                    hi_ans = q;
                    break;
                }
            }

            if (hi == -1) {
                break;
            }

            int lo = prev + 1;
            while (lo < hi) {
                int mid = lo + ((hi - lo) >> 1);
                long long q = query(pos, mid);
                if (q == 0) {
                    lo = mid + 1;
                } else {
                    hi = mid;
                    hi_ans = q;
                }
            }
            found_pos = lo;
            found_val = hi_ans;
        }

        int gap = found_pos - pos + 1;
        int bit = (gap == 1) ? 1 : 0;
        ones_cnt -= (ones_mask >> 2) & 1;
        ones_mask = ((ones_mask << 1) & 7) | bit;
        ones_cnt += bit;

        p.push_back(found_pos);
        v.push_back(found_val);
        pos = found_pos + 1;
    }

    int k = static_cast<int>(p.size());
    vector<long long> b(n + 1, 0);
    for (int i = 0; i < k; ++i) {
        b[p[i]] = v[i];
    }

    if (k >= 2) {
        constexpr long long INF = 4'000'000'000'000'000'000LL;
        vector<long long> pref_v(k + 1, 0);
        for (int i = 1; i <= k; ++i) {
            pref_v[i] = pref_v[i - 1] + v[i - 1];
        }

        vector<vector<long long>> dist(k + 1, vector<long long>(k + 1, -INF));
        for (int i = 1; i <= k; ++i) {
            dist[i][i] = 0;
        }

        auto add_edge = [&](int a, int target, long long c) {
            if (dist[a][target] >= c) {
                return;
            }
            vector<int> A, B;
            A.reserve(k);
            B.reserve(k);
            for (int i = 1; i <= k; ++i) {
                if (dist[i][a] > -INF / 2 && dist[i][a] + c > dist[i][target]) {
                    A.push_back(i);
                }
            }
            for (int j = 1; j <= k; ++j) {
                if (dist[target][j] > -INF / 2 && c + dist[target][j] > dist[a][j]) {
                    B.push_back(j);
                }
            }
            for (int i : A) {
                long long base = dist[i][a] + c;
                for (int j : B) {
                    long long cand = base + dist[target][j];
                    if (cand > dist[i][j]) {
                        dist[i][j] = cand;
                    }
                }
            }
        };

        for (int w = 1; w < k; ++w) {
            add_edge(w, w + 1, 0);
            if (p[w] == p[w - 1] + 1) {
                add_edge(w + 1, w, 0);
            }
        }

        vector<vector<long long>> m_min(k + 1, vector<long long>(k + 1, 0));
        vector<vector<long long>> m_max(k + 1, vector<long long>(k + 1, 0));
        for (int i = 1; i <= k; ++i) {
            m_min[i][i] = m_max[i][i] = v[i - 1];
        }

        for (int len = 1; len < k; ++len) {
            for (int u = 1; u + len <= k; ++u) {
                int w = u + len;
                long long v_sum = pref_v[w] - pref_v[u - 1];

                long long cur_min = max(m_min[u][w - 1], m_min[u + 1][w]);
                if (dist[w][u] > -INF / 2) {
                    cur_min = max(cur_min, v_sum + dist[w][u]);
                }

                long long cur_max = max({m_max[u][w - 1], m_max[u + 1][w], v_sum - dist[u][w]});

                if (cur_max > cur_min) {
                    long long q = query(p[u - 1], p[w - 1]);
                    add_edge(u, w, v_sum - q);
                    if (q > cur_min) {
                        add_edge(w, u, -(v_sum - q));
                    }
                    m_min[u][w] = m_max[u][w] = q;
                } else {
                    m_min[u][w] = m_max[u][w] = cur_min;
                }
            }
        }

        for (int w = 1; w < k; ++w) {
            if (p[w] > p[w - 1] + 1) {
                long long d_w = dist[1][w + 1] - dist[1][w];
                b[p[w - 1] + 1] = -d_w;
            }
        }
    }

    cout << '!';
    for (int i = 1; i <= n; ++i) {
        cout << ' ' << b[i];
    }
    cout << '\n';
    cout.flush();

    return 0;
}

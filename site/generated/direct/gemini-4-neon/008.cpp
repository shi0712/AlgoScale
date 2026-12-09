#include <bits/stdc++.h>

using namespace std;

static inline int isqrt_int(int x) {
    int r = static_cast<int>(sqrt(static_cast<double>(x)));
    while (1LL * (r + 1) * (r + 1) <= x) ++r;
    while (1LL * r * r > x) --r;
    return r;
}

static inline pair<int, int> eval_C(int x, int T, int D) {
    if (x < D) return {x, 0};
    int q = static_cast<int>(bit_width(static_cast<unsigned int>(x / D)));
    return {(x >> q) + T * q, q};
}

struct WeightedOp {
    int gain;
    int dq;
    int cnt;
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, P, Q;
    if (!(cin >> n >> P >> Q)) return 0;

    vector<int> h(n);
    vector<uint16_t> sq(n);
    constexpr int MAX_SQ = 1414;
    int cnt1[MAX_SQ + 1] = {};

    for (int i = 0; i < n; ++i) {
        cin >> h[i];
        int s = isqrt_int(h[i]);
        sq[i] = static_cast<uint16_t>(s);
        cnt1[s]++;
    }

    int sq_small[MAX_SQ + 1];
    for (int x = 0; x <= MAX_SQ; ++x) {
        sq_small[x] = isqrt_int(x);
    }

    vector<uint32_t> packed(n);
    vector<WeightedOp> wops;
    wops.reserve(6000);

    constexpr int NUM_BUCKETS = 2048;
    long long bucket_cnt[NUM_BUCKETS];
    long long bucket_gain[NUM_BUCKETS];
    long long bucket_dq[NUM_BUCKETS];
    long long sub_cnt[1024][22];

    int small_C[MAX_SQ + 1];
    int small_q[MAX_SQ + 1];

    auto solve_T = [&](int T) -> pair<long long, long long> {
        int D = 2 * T - 1;
        for (int x = 0; x <= MAX_SQ; ++x) {
            auto [c, q] = eval_C(x, T, D);
            small_C[x] = c;
            small_q[x] = q;
        }

        memset(bucket_cnt, 0, sizeof(bucket_cnt));
        memset(bucket_gain, 0, sizeof(bucket_gain));
        memset(bucket_dq, 0, sizeof(bucket_dq));

        long long base_C = 0;
        long long base_q = 0;

        for (int i = 0; i < n; ++i) {
            auto [c0, q0] = eval_C(h[i], T, D);
            base_C += c0;
            base_q += q0;

            int s = sq[i];
            int g = c0 - small_C[s];
            int dq = q0 - small_q[s];
            packed[i] = (static_cast<uint32_t>(g) << 5) | static_cast<uint32_t>(dq);

            int b = g >> 10;
            bucket_cnt[b]++;
            bucket_gain[b] += g;
            bucket_dq[b] += dq;
        }

        wops.clear();
        for (int x = 2; x <= MAX_SQ; ++x) {
            int cnt = cnt1[x];
            if (cnt == 0) continue;
            int cur = x;
            while (cur > 1) {
                int nxt = sq_small[cur];
                int g = small_C[cur] - small_C[nxt];
                int dq = small_q[cur] - small_q[nxt];
                if (g > 0) {
                    wops.push_back({g, dq, cnt});
                    int b = g >> 10;
                    bucket_cnt[b] += cnt;
                    bucket_gain[b] += 1LL * cnt * g;
                    bucket_dq[b] += 1LL * cnt * dq;
                }
                cur = nxt;
            }
        }

        long long rem = P;
        long long total_gain = 0;
        long long total_dq = 0;
        int split_b = -1;

        for (int b = NUM_BUCKETS - 1; b >= 0 && rem > 0; --b) {
            if (bucket_cnt[b] == 0) continue;
            if (bucket_cnt[b] <= rem) {
                rem -= bucket_cnt[b];
                total_gain += bucket_gain[b];
                total_dq += bucket_dq[b];
            } else {
                split_b = b;
                break;
            }
        }

        if (split_b != -1 && rem > 0) {
            memset(sub_cnt, 0, sizeof(sub_cnt));
            for (int i = 0; i < n; ++i) {
                uint32_t p = packed[i];
                if (static_cast<int>(p >> 15) == split_b) {
                    sub_cnt[(p >> 5) & 1023][p & 31]++;
                }
            }
            for (const auto& op : wops) {
                if ((op.gain >> 10) == split_b) {
                    sub_cnt[op.gain & 1023][op.dq] += op.cnt;
                }
            }

            int base_val = split_b << 10;
            for (int low = 1023; low >= 0 && rem > 0; --low) {
                int g = base_val | low;
                if (g == 0) break;
                for (int dq = 0; dq < 22 && rem > 0; ++dq) {
                    long long c = sub_cnt[low][dq];
                    if (c == 0) continue;
                    long long take = min(rem, c);
                    rem -= take;
                    total_gain += take * g;
                    total_dq += take * dq;
                }
            }
        }

        return {base_C - total_gain, base_q - total_dq};
    };

    // Check if all mountains can be reduced to 0
    auto [g1, q1] = solve_T(1);
    if (g1 <= Q) {
        cout << 0 << '\n';
        return 0;
    }

    int lo = 1, hi = 1000001;
    long long ans = g1 - 1LL * Q;

    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2;
        auto [g_val, q_val] = solve_T(mid);
        ans = max(ans, g_val - 1LL * mid * Q);
        if (q_val == Q) {
            break;
        } else if (q_val > Q) {
            lo = mid + 1;
        } else {
            hi = mid - 1;
        }
    }

    cout << ans << '\n';
    return 0;
}

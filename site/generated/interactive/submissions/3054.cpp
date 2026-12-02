#include <bits/stdc++.h>
using namespace std;

int n, t;
int m;
vector<int> bit;
vector<int> seg;
vector<int> offset;
vector<int> block_start;
vector<int> block_len;

void bit_add(int idx, int delta) {
    for (; idx <= m; idx += idx & -idx) bit[idx] += delta;
}

int bit_sum(int idx) {
    int s = 0;
    for (; idx > 0; idx -= idx & -idx) s += bit[idx];
    return s;
}

int bit_find_kth(int k) {
    int idx = 0;
    int mask = 1;
    while ((mask << 1) <= m) mask <<= 1;
    for (int d = mask; d; d >>= 1) {
        int nxt = idx + d;
        if (nxt <= m && bit[nxt] < k) {
            idx = nxt;
            k -= bit[nxt];
        }
    }
    return idx + 1;
}

int find_kth(int block_idx, int k) {
    int L = block_len[block_idx];
    int base = offset[block_idx];
    int node = 1;
    int l = 1, r = L;
    vector<int> path;
    path.push_back(node);
    while (l < r) {
        int mid = (l + r) >> 1;
        int left_node = node << 1;
        if (seg[base + left_node] == -1) {
            int actual_l = block_start[block_idx] + l - 1;
            int actual_mid = block_start[block_idx] + mid - 1;
            cout << "? " << actual_l << " " << actual_mid << '\n' << flush;
            int res;
            cin >> res;
            seg[base + left_node] = res;
        }
        int left_sum = seg[base + left_node];
        if (left_sum >= k) {
            node = left_node;
            r = mid;
        } else {
            k -= left_sum;
            node = left_node | 1;
            l = mid + 1;
        }
        path.push_back(node);
    }
    for (int nd : path) {
        if (seg[base + nd] != -1) {
            --seg[base + nd];
        }
    }
    return block_start[block_idx] + l - 1;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cin >> n >> t;

    // Choose block size B minimizing an estimate of total range-sum queries.
    int best_B = n;
    double best_est = 1e300;
    vector<int> candidates;
    for (int k = 0; (1 << k) <= n; ++k) candidates.push_back(1 << k);
    candidates.push_back(n);
    sort(candidates.begin(), candidates.end());
    candidates.erase(unique(candidates.begin(), candidates.end()), candidates.end());

    for (int B : candidates) {
        int mm = (n + B - 1) / B;
        int depth = 0;
        while ((1 << depth) < B) ++depth;
        double est = mm;
        double lambda = (double)t / mm;
        for (int l = 0; l < depth; ++l) {
            double M = (double)(1LL << l);
            est += mm * M * (1.0 - exp(-lambda / M));
        }
        if (est < best_est) {
            best_est = est;
            best_B = B;
        }
    }

    int B = best_B;
    m = (n + B - 1) / B;
    block_start.assign(m + 1, 0);
    block_len.assign(m + 1, 0);
    offset.assign(m + 1, 0);

    int total_size = 0;
    for (int i = 1; i <= m; ++i) {
        int l = (i - 1) * B + 1;
        int r = min(n, i * B);
        int len = r - l + 1;
        block_start[i] = l;
        block_len[i] = len;
        offset[i] = total_size;
        total_size += 4 * len + 5;
    }
    seg.assign(total_size + 5, -1);
    bit.assign(m + 1, 0);

    for (int round = 0; round < t; ++round) {
        int k;
        if (!(cin >> k)) break;

        // The first k arrives before any query, so initialize all block sums
        // only after reading it.  This keeps the interaction protocol exact.
        if (round == 0) {
            for (int i = 1; i <= m; ++i) {
                int L = block_start[i];
                int R = block_start[i] + block_len[i] - 1;
                cout << "? " << L << " " << R << '\n' << flush;
                int res;
                cin >> res;
                int base = offset[i];
                seg[base + 1] = res;
                bit_add(i, res);
            }
        }

        int block_idx = bit_find_kth(k);
        int prev_sum = bit_sum(block_idx - 1);
        int k_in_block = k - prev_sum;

        int pos = find_kth(block_idx, k_in_block);
        cout << "! " << pos << '\n' << flush;

        bit_add(block_idx, -1);
    }

    return 0;
}

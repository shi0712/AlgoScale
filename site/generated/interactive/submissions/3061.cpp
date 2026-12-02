#include <bits/stdc++.h>
using namespace std;

const int B = 16;
const int M = 10;
const uint16_t QUERIES[M] = {19547, 25998, 48387, 59478, 56680, 30306, 14512, 8237, 32929, 4145};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    // Build lookup table: for each possible count c (0..16), map the packed
    // response vector (10 coordinates, 5 bits each) to the 16-bit subset mask.
    vector<unordered_map<uint64_t, uint16_t>> table(17);
    for (int mask = 0; mask < (1 << B); ++mask) {
        int c = __builtin_popcount((uint16_t)mask);
        uint64_t resp = 0;
        for (int qi = 0; qi < M; ++qi) {
            int coord = __builtin_popcount((uint16_t)mask & QUERIES[qi]);
            resp = (resp << 5) | coord;
        }
        table[c][resp] = (uint16_t)mask;
    }

    auto query = [&](const string& s) -> int {
        cout << s << '\n' << flush;
        int r;
        if (!(cin >> r)) exit(0);
        if (r == -1) exit(0);
        if (r == n) exit(0);
        return r;
    };

    // For very small n, the simple n+1 query strategy is optimal or better.
    if (n <= 11) {
        string allT(n, 'T');
        int k = query(allT);
        string key(n, '?');
        for (int i = 0; i < n - 1; ++i) {
            string q = allT;
            q[i] = 'F';
            int r = query(q);
            if (r == k - 1) key[i] = 'T';
            else key[i] = 'F';
        }
        int knownT = 0;
        for (int i = 0; i < n - 1; ++i) if (key[i] == 'T') ++knownT;
        key[n - 1] = (knownT == k ? 'F' : 'T');
        query(key);
        return 0;
    }

    // 1. Learn the total number of T's.
    string allT(n, 'T');
    int k = query(allT);

    // 2. Split into blocks of size at most 16.
    int num_blocks = (n + B - 1) / B;
    vector<int> block_start(num_blocks), block_size(num_blocks), block_count(num_blocks, 0);
    for (int b = 0; b < num_blocks; ++b) {
        block_start[b] = b * B;
        block_size[b] = min(B, n - block_start[b]);
    }

    // 3. Determine the number of T's in each block.
    // We query the union of blocks 0..b for b = 0..num_blocks-2.
    string cur(n, 'F');
    vector<int> prefix_sum(max(0, num_blocks - 1), 0);
    int S_size = 0;
    for (int b = 0; b < num_blocks - 1; ++b) {
        for (int j = 0; j < block_size[b]; ++j) {
            cur[block_start[b] + j] = 'T';
        }
        S_size += block_size[b];
        int r = query(cur);
        int inter = (r - n + k + S_size) / 2;
        prefix_sum[b] = inter;
    }
    if (num_blocks >= 2) {
        block_count[num_blocks - 1] = k - prefix_sum[num_blocks - 2];
    } else {
        block_count[0] = k;
    }
    for (int b = 0; b < num_blocks - 1; ++b) {
        int prev = (b == 0 ? 0 : prefix_sum[b - 1]);
        block_count[b] = prefix_sum[b] - prev;
    }

    // 4. Solve each block independently using the precomputed 10 queries.
    string ans(n, '?');
    for (int b = 0; b < num_blocks; ++b) {
        int c = block_count[b];
        int bs = block_size[b];
        int start = block_start[b];
        uint64_t resp = 0;
        for (int qi = 0; qi < M; ++qi) {
            string qs(n, 'F');
            int qS = 0;
            for (int j = 0; j < bs; ++j) {
                if ((QUERIES[qi] >> j) & 1) {
                    qs[start + j] = 'T';
                    ++qS;
                }
            }
            int r = query(qs);
            int inter = (r - n + k + qS) / 2;
            resp = (resp << 5) | inter;
        }
        uint16_t mask = table[c][resp];
        for (int j = 0; j < bs; ++j) {
            ans[start + j] = (mask >> j) & 1 ? 'T' : 'F';
        }
    }

    // 5. Submit the final answer.
    query(ans);
    return 0;
}

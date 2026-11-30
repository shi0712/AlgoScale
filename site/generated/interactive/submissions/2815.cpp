#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;

    vector<long long> single(n + 1), pref(n + 1), suff(n + 1);

    // Query single elements: MSS(i, i)
    for (int i = 1; i <= n; i++) {
        cout << "? " << i << " " << i << "\n" << flush;
        long long res;
        cin >> res;
        if (res == -1) return 0;
        single[i] = res;
    }

    // Query all prefixes: MSS(1, i)
    for (int i = 1; i <= n; i++) {
        cout << "? 1 " << i << "\n" << flush;
        long long res;
        cin >> res;
        if (res == -1) return 0;
        pref[i] = res;
    }

    // Query all suffixes: MSS(i, n)
    for (int i = 1; i <= n; i++) {
        cout << "? " << i << " " << n << "\n" << flush;
        long long res;
        cin >> res;
        if (res == -1) return 0;
        suff[i] = res;
    }

    // Identify positive blocks (contiguous >0)
    struct Block { int l, r; long long sum; };
    vector<Block> pos_blocks;
    int i = 1;
    while (i <= n) {
        if (single[i] > 0) {
            int l = i;
            long long sum = 0;
            while (i <= n && single[i] > 0) {
                sum += single[i];
                i++;
            }
            int r = i - 1;
            pos_blocks.push_back({l, r, sum});
        } else {
            i++;
        }
    }

    int K = pos_blocks.size();
    vector<long long> b(n + 1, 0); // answer array

    // If all elements are non‑positive
    if (K == 0) {
        cout << "!";
        for (int i = 1; i <= n; i++) cout << " " << 0;
        cout << "\n" << flush;
        return 0;
    }

    // Set positive blocks in the answer
    for (auto &blk : pos_blocks) {
        for (int j = blk.l; j <= blk.r; j++) b[j] = single[j];
    }

    // Extract block data
    vector<long long> p(K + 1), f(K + 1), g(K + 1);
    for (int k = 1; k <= K; k++) {
        p[k] = pos_blocks[k - 1].sum;
        f[k] = pref[pos_blocks[k - 1].r];
        g[k] = suff[pos_blocks[k - 1].l];
    }

    // Prefix sums of positive blocks
    vector<long long> Psum(K + 1, 0);
    for (int k = 1; k <= K; k++) Psum[k] = Psum[k - 1] + p[k];

    // DP to find maximum feasible sums of internal negative blocks
    // T_i = sum_{t=1..i} s_t, with T_0 = 0, T_i <= T_{i-1} (s_i <= 0)
    // Constraints: T_a - T_b <= min(f_{a+1}, g_{b+1}) - (Psum[a+1] - Psum[b])
    const long long INF = 4e18;
    vector<long long> dist(K, INF);
    dist[0] = 0;

    for (int a = 1; a <= K - 1; a++) {
        // s_a <= 0  => T_a <= T_{a-1}
        dist[a] = min(dist[a], dist[a - 1]);

        // Constraints from prefix/suffix queries
        for (int b = 0; b < a; b++) {
            int i_block = b + 1;
            int j_block = a + 1;
            long long C = min(f[j_block], g[i_block]) - (Psum[j_block] - Psum[i_block - 1]);
            if (dist[b] + C < dist[a]) dist[a] = dist[b] + C;
        }
    }

    // Recover internal negative block sums
    vector<long long> s(K, 0); // s[1..K-1]
    for (int i = 1; i <= K - 1; i++) s[i] = dist[i] - dist[i - 1];

    // Assign internal negative blocks
    for (int k = 1; k <= K - 1; k++) {
        int start = pos_blocks[k - 1].r + 1;
        int end   = pos_blocks[k].l - 1;
        if (start <= end) {
            b[start] = s[k]; // put whole sum in the first element, rest are 0
        }
    }
    // Leading/trailing negative blocks are already 0

    cout << "!";
    for (int i = 1; i <= n; i++) cout << " " << b[i];
    cout << "\n" << flush;

    return 0;
}

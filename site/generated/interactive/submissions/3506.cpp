#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int N, K;
    if (!(cin >> N >> K)) return 0;

    if (K == N) {
        cout << "!";
        for (int i = 1; i <= N; ++i) cout << " " << i;
        cout << "\n" << flush;
        return 0;
    }

    bool flip = false;
    int target = K;
    if (K > N - K) {
        flip = true;
        target = N - K;
    }

    auto better = [&](int a, int b) -> int {
        cout << "? " << a << " " << b << "\n" << flush;
        int w;
        if (!(cin >> w) || w == -1) {
            exit(0);
        }
        return flip ? (a + b - w) : w;
    };

    vector<int> perm(N);
    iota(perm.begin(), perm.end(), 1);
    mt19937 rng(712367821);
    shuffle(perm.begin(), perm.end(), rng);

    int M = N - target + 1;
    vector<int> tree(2 * M);
    vector<int> leaf_pos(N + 1, 0);

    for (int i = 0; i < M; ++i) {
        tree[M + i] = perm[i];
        leaf_pos[perm[i]] = M + i;
    }

    for (int i = M - 1; i >= 1; --i) {
        tree[i] = better(tree[i << 1], tree[i << 1 | 1]);
    }

    vector<char> selected(N + 1, 0);
    for (int step = 0; step < target; ++step) {
        int winner = tree[1];
        selected[winner] = 1;
        if (step + 1 < target) {
            int nxt = perm[M + step];
            int pos = leaf_pos[winner];
            tree[pos] = nxt;
            leaf_pos[nxt] = pos;
            for (int i = pos >> 1; i >= 1; i >>= 1) {
                tree[i] = better(tree[i << 1], tree[i << 1 | 1]);
            }
        }
    }

    cout << "!";
    for (int i = 1; i <= N; ++i) {
        if ((!flip && selected[i]) || (flip && !selected[i])) {
            cout << " " << i;
        }
    }
    cout << "\n" << flush;

    return 0;
}

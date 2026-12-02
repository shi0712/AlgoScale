#include <bits/stdc++.h>
using namespace std;

int N, K;
int S;
vector<int> tree;
vector<int> leaf_of;

int ask(int a, int b) {
    printf("? %d %d\n", a, b);
    fflush(stdout);
    int winner;
    if (scanf("%d", &winner) != 1) exit(0);
    return winner;
}

int main() {
    if (scanf("%d %d", &N, &K) != 2) return 0;
    S = 1;
    while (S < N) S <<= 1;
    tree.assign(2 * S, -1);
    leaf_of.assign(N + 1, -1);
    for (int i = 0; i < N; ++i) {
        tree[S + i] = i + 1;
        leaf_of[i + 1] = i;
    }

    for (int i = S - 1; i >= 1; --i) {
        int left = tree[2 * i];
        int right = tree[2 * i + 1];
        if (left == -1) tree[i] = right;
        else if (right == -1) tree[i] = left;
        else tree[i] = ask(left, right);
    }

    vector<int> ans;
    ans.reserve(K);
    for (int t = 0; t < K; ++t) {
        int x = tree[1];
        ans.push_back(x);
        if (t == K - 1) break;

        int leaf = leaf_of[x];
        tree[S + leaf] = -1;
        int i = (S + leaf) / 2;
        while (i >= 1) {
            int left = tree[2 * i];
            int right = tree[2 * i + 1];
            if (left == -1) tree[i] = right;
            else if (right == -1) tree[i] = left;
            else tree[i] = ask(left, right);
            i /= 2;
        }
    }

    printf("!");
    for (int x : ans) printf(" %d", x);
    printf("\n");
    fflush(stdout);
    return 0;
}

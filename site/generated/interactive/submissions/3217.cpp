#include <bits/stdc++.h>
using namespace std;

struct Node {
    int left, right, parent, winner;
};

int N, K;
bool findingMinimum;
vector<Node> tree;
vector<int> leafId;

int advance(int a, int b) {
    cout << "? " << a << ' ' << b << '\n' << flush;

    int w;
    if (!(cin >> w)) exit(0);
    if (w != a && w != b) exit(0);

    if (!findingMinimum) return w;
    return (w == a ? b : a);
}

int build(int l, int r) {
    if (l == r) {
        int id = (int)tree.size();
        tree.push_back({-1, -1, -1, l + 1});
        leafId[l] = id;
        return id;
    }

    int m = (l + r) / 2;
    int a = build(l, m);
    int b = build(m + 1, r);

    int id = (int)tree.size();
    tree.push_back({a, b, -1, 0});
    tree[a].parent = id;
    tree[b].parent = id;
    tree[id].winner = advance(tree[a].winner, tree[b].winner);
    return id;
}

void removeLabel(int label) {
    int v = leafId[label];
    tree[v].winner = 0;

    while (tree[v].parent != -1) {
        v = tree[v].parent;

        int a = tree[tree[v].left].winner;
        int b = tree[tree[v].right].winner;

        if (a == 0) {
            tree[v].winner = b;
        } else if (b == 0) {
            tree[v].winner = a;
        } else {
            tree[v].winner = advance(a, b);
        }
    }
}

void printAnswer(const vector<int>& answer) {
    cout << '!';
    for (int x : answer) cout << ' ' << x;
    cout << '\n' << flush;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if (!(cin >> N >> K)) return 0;

    if (K == N) {
        vector<int> answer(N);
        iota(answer.begin(), answer.end(), 1);
        printAnswer(answer);
        return 0;
    }

    findingMinimum = (N - K < K);
    int need = findingMinimum ? (N - K) : K;

    tree.reserve(2 * N);
    leafId.resize(N);

    int root = build(0, N - 1);

    vector<int> taken;
    taken.reserve(need);

    int current = tree[root].winner;
    for (int i = 0; i < need; ++i) {
        taken.push_back(current);
        if (i + 1 < need) {
            removeLabel(current);
            current = tree[root].winner;
        }
    }

    vector<int> answer;
    if (!findingMinimum) {
        answer = taken;
        sort(answer.begin(), answer.end());
    } else {
        vector<char> excluded(N + 1, false);
        for (int x : taken) excluded[x] = true;
        for (int x = 1; x <= N; ++x) {
            if (!excluded[x]) answer.push_back(x);
        }
    }

    printAnswer(answer);
    return 0;
}

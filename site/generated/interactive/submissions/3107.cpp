#include <bits/stdc++.h>
using namespace std;

struct Item {
    int sz;
    int deg;
    int id;
};

struct ItemCmp {
    bool operator()(const Item& a, const Item& b) const {
        if (a.sz != b.sz) return a.sz > b.sz;
        if (a.deg != b.deg) return a.deg > b.deg;
        return a.id > b.id;
    }
};

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, k;
    if (!(cin >> n >> k)) return 0;

    vector<vector<int>> children(n + 1);
    vector<int> subtreeSize(n + 1, 1);
    vector<char> removed(n + 1, 0);

    auto ask = [&](int a, int b) -> int {
        cout << "? " << a << ' ' << b << '\n' << flush;
        int winner;
        if (!(cin >> winner)) exit(0);
        if (winner == -1 || (winner != a && winner != b)) exit(0);
        return winner;
    };

    bool top = (k <= n - k);

    auto mergeRoots = [&](vector<int> roots) -> int {
        priority_queue<Item, vector<Item>, ItemCmp> pq;
        for (int x : roots) {
            pq.push({subtreeSize[x], static_cast<int>(children[x].size()), x});
        }

        while (pq.size() > 1) {
            Item first = pq.top();
            pq.pop();
            Item second = pq.top();
            pq.pop();

            int stronger = ask(first.id, second.id);
            int weaker = (stronger == first.id ? second.id : first.id);

            int root = top ? stronger : weaker;
            int child = top ? weaker : stronger;

            children[root].push_back(child);
            subtreeSize[root] += subtreeSize[child];

            pq.push({subtreeSize[root], static_cast<int>(children[root].size()), root});
        }

        return pq.top().id;
    };

    if (k == n) {
        cout << "!";
        for (int i = 1; i <= n; ++i) cout << ' ' << i;
        cout << '\n' << flush;
        return 0;
    }

    vector<int> roots;
    roots.reserve(n);
    for (int i = 1; i <= n; ++i) roots.push_back(i);

    int current = mergeRoots(std::move(roots));
    int need = top ? k : n - k;

    for (int i = 0; i < need; ++i) {
        removed[current] = 1;
        if (i + 1 == need) break;

        vector<int> nextRoots;
        nextRoots.swap(children[current]);
        current = mergeRoots(std::move(nextRoots));
    }

    cout << "!";
    for (int i = 1; i <= n; ++i) {
        if (!removed[i]) cout << ' ' << i;
    }
    cout << '\n' << flush;
    return 0;
}

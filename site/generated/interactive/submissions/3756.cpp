#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int N, K;
    if (!(cin >> N >> K)) return 0;

    if (K == N) {
        cout << "!";
        for (int i = 1; i <= N; ++i) cout << ' ' << i;
        cout << '\n' << flush;
        return 0;
    }

    const bool findBottom = (N - K < K);
    const int target = findBottom ? (N - K) : K;

    vector<vector<int>> beaten(N + 1);
    vector<int> heapChild(N + 1, 0);
    vector<int> heapSibling(N + 1, 0);

    // Returns true if a is better than b in the current objective:
    // top mode: higher skill; bottom mode: lower skill.
    auto better = [&](int a, int b) -> bool {
        cout << "? " << a << ' ' << b << '\n' << flush;
        int winner;
        if (!(cin >> winner)) exit(0);
        if (winner == -1) exit(0);
        if (winner != a && winner != b) exit(0);

        if (!findBottom) return winner == a;
        return winner != a;
    };

    // Meld two pairing-heap roots.
    auto meld = [&](int a, int b) -> int {
        if (a == 0) return b;
        if (b == 0) return a;

        bool aBetter = better(a, b);
        int winner = aBetter ? a : b;
        int loser = aBetter ? b : a;

        heapSibling[winner] = 0;
        heapSibling[loser] = heapChild[winner];
        heapChild[winner] = loser;
        return winner;
    };

    // Remove the root of a pairing heap and return the remaining heap.
    auto popRoot = [&](int root) -> int {
        int cur = heapChild[root];
        heapChild[root] = 0;
        heapSibling[root] = 0;

        if (cur == 0) return 0;

        vector<int> paired;
        paired.reserve(64);

        while (cur != 0) {
            int a = cur;
            int b = heapSibling[a];
            heapSibling[a] = 0;

            if (b != 0) {
                int next = heapSibling[b];
                heapSibling[b] = 0;
                paired.push_back(meld(a, b));
                cur = next;
            } else {
                paired.push_back(a);
                cur = 0;
            }
        }

        int result = paired.back();
        for (int i = static_cast<int>(paired.size()) - 2; i >= 0; --i) {
            result = meld(paired[i], result);
        }
        return result;
    };

    // Build a balanced pairing heap from a batch of new nodes.
    auto buildBatch = [&](const vector<int>& ids) -> int {
        if (ids.empty()) return 0;

        vector<int> layer;
        layer.reserve(ids.size());

        for (int id : ids) {
            heapChild[id] = 0;
            heapSibling[id] = 0;
            layer.push_back(id);
        }

        while (layer.size() > 1) {
            vector<int> next;
            next.reserve((layer.size() + 1) / 2);

            for (size_t i = 0; i < layer.size(); i += 2) {
                if (i + 1 < layer.size()) {
                    next.push_back(meld(layer[i], layer[i + 1]));
                } else {
                    next.push_back(layer[i]);
                }
            }
            layer.swap(next);
        }

        return layer[0];
    };

    // Balanced knockout tournament.
    vector<int> current(N);
    iota(current.begin(), current.end(), 1);

    while (current.size() > 1) {
        vector<int> next;
        next.reserve((current.size() + 1) / 2);

        for (size_t i = 0; i < current.size(); i += 2) {
            if (i + 1 == current.size()) {
                next.push_back(current[i]);
            } else {
                int a = current[i];
                int b = current[i + 1];
                bool aBetter = better(a, b);
                int winner = aBetter ? a : b;
                int loser = aBetter ? b : a;

                beaten[winner].push_back(loser);
                next.push_back(winner);
            }
        }
        current.swap(next);
    }

    int tournamentRoot = current[0];

    vector<int> selected;
    selected.reserve(target);
    selected.push_back(tournamentRoot);

    if (target > 1) {
        int heap = buildBatch(beaten[tournamentRoot]);

        for (int count = 2; count <= target; ++count) {
            int x = heap;
            selected.push_back(x);

            if (count == target) break;

            heap = popRoot(heap);
            int batch = buildBatch(beaten[x]);
            if (batch != 0) heap = meld(heap, batch);
        }
    }

    if (!findBottom) {
        cout << "!";
        for (int id : selected) cout << ' ' << id;
        cout << '\n' << flush;
    } else {
        vector<char> excluded(N + 1, false);
        for (int id : selected) excluded[id] = true;

        cout << "!";
        for (int i = 1; i <= N; ++i) {
            if (!excluded[i]) cout << ' ' << i;
        }
        cout << '\n' << flush;
    }

    return 0;
}

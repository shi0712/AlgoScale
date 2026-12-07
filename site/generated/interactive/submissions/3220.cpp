#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int M;
    if (!(cin >> M)) return 0;

    auto insertBall = [&](int u, int x) -> int {
        cout << "? 1 " << u << ' ' << x << '\n' << flush;
        int r;
        if (!(cin >> r)) return -1;
        return r;
    };

    auto collectBalls = [&](vector<int>& seq) -> bool {
        cout << "? 2\n" << flush;
        int s;
        if (!(cin >> s) || s == -1) return false;
        seq.resize(s);
        for (int& x : seq) {
            if (!(cin >> x) || x == -1) return false;
        }
        return true;
    };

    // Fill every vertex.  While processing leaf u, every newly occupied
    // vertex receives value u.
    vector<int> cnt(M, 0);
    for (int u = 0; u < M; ++u) {
        while (true) {
            int r = insertBall(u, u);
            if (r == -1) return 0;
            if (r == 0) break;
            ++cnt[u];
        }
    }

    vector<int> first;
    if (!collectBalls(first)) return 0;
    int N = (int)first.size();

    // With one leaf the tree is necessarily a chain.
    if (M == 1) {
        cout << "! " << N;
        for (int i = 0; i + 1 < N; ++i) cout << ' ' << i + 1;
        cout << '\n' << flush;
        return 0;
    }

    // N = M+1 forces the tree to be a star.
    if (N == M + 1) {
        cout << "! " << N;
        for (int u = 0; u < M; ++u) cout << ' ' << N - 1;
        cout << '\n' << flush;
        return 0;
    }

    // Repeat the same filling process, but reverse all values.  Thus the
    // second collection traverses every sibling list in reverse order.
    for (int u = 0; u < M; ++u) {
        for (int j = 0; j < cnt[u]; ++j) {
            int r = insertBall(u, M - 1 - u);
            if (r == -1) return 0;
        }
    }

    vector<int> second;
    if (!collectBalls(second)) return 0;

    // A vertex's first-collection value is the smallest leaf index in its
    // subtree.  Vertices with the same value form one ancestor chain, so
    // equal values can be matched by occurrence order between collections.
    vector<vector<int>> idByColor(M);
    vector<int> occurrence(M, 0);
    vector<int> A(N), color(N);
    int nextId = 0;

    for (int i = 0; i < N; ++i) {
        int c = first[i];
        int k = occurrence[c]++;
        idByColor[c].push_back(nextId);
        color[nextId] = c;
        A[i] = nextId++;
    }

    vector<int> B(N), posB(N);
    fill(occurrence.begin(), occurrence.end(), 0);

    for (int i = 0; i < N; ++i) {
        int c = M - 1 - second[i];
        int k = occurrence[c]++;
        int id = idByColor[c][k];
        B[i] = id;
        posB[id] = i;
    }

    vector<int> parent(N, -1), childCount(N, 0);

    // A subtree is an interval in both preorders.  The first child in A is
    // the last child in B, hence its B-interval is a suffix.
    function<void(int, int, int, int)> build =
        [&](int la, int ra, int lb, int rb) {
            int r = A[la];
            if (ra - la == 1) return;

            int ap = la + 1;
            int bend = rb;

            while (ap < ra) {
                int v = A[ap];
                int p = posB[v];
                int sz = bend - p;

                parent[v] = r;
                ++childCount[r];

                build(ap, ap + sz, p, bend);
                ap += sz;
                bend = p;
            }
        };

    build(0, N, 0, N);

    // Fix leaf labels and the root label; relabel internal vertices freely.
    vector<int> leafId(M, -1);
    for (int i = 0; i < N; ++i) {
        if (childCount[i] == 0) {
            leafId[color[i]] = i;
        }
    }

    vector<int> label(N, -1);
    int root = A[0];
    label[root] = N - 1;

    for (int u = 0; u < M; ++u) {
        label[leafId[u]] = u;
    }

    int nextLabel = M;
    for (int i = 0; i < N; ++i) {
        if (label[i] == -1) label[i] = nextLabel++;
    }

    vector<int> R(N - 1);
    for (int i = 0; i < N; ++i) {
        if (i != root) R[label[i]] = label[parent[i]];
    }

    cout << "! " << N;
    for (int x : R) cout << ' ' << x;
    cout << '\n' << flush;

    return 0;
}

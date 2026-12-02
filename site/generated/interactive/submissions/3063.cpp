#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int M;
    if (!(cin >> M)) return 0;

    // First collection: natural leaf order
    vector<int> L(M, 0);
    for (int u = 0; u < M; ++u) {
        while (true) {
            cout << "? 1 " << u << " " << u << '\n' << flush;
            int r;
            cin >> r;
            if (r == -1) return 0;
            if (r == 0) break;
        }
    }
    cout << "? 2" << '\n' << flush;
    int s;
    cin >> s;
    for (int i = 0; i < s; ++i) {
        int val;
        cin >> val;
        if (val >= 0 && val < M) L[val]++;
    }

    // Second collection: reverse leaf order
    vector<int> L_rev(M, 0);
    for (int i = 0; i < M; ++i) {
        int u = M - 1 - i;
        int X = i;
        while (true) {
            cout << "? 1 " << u << " " << X << '\n' << flush;
            int r;
            cin >> r;
            if (r == -1) return 0;
            if (r == 0) break;
        }
    }
    cout << "? 2" << '\n' << flush;
    cin >> s;
    for (int i = 0; i < s; ++i) {
        int val;
        cin >> val;
        if (val >= 0 && val < M) L_rev[val]++;
    }

    vector<int> R(M);
    for (int u = 0; u < M; ++u) {
        R[u] = L_rev[M - 1 - u];
    }

    int N = 0;
    for (int u = 0; u < M; ++u) N += L[u];

    vector<int> d_leaf(M);
    vector<int> d_lca(max(0, M - 1));
    if (M >= 1) {
        d_leaf[0] = L[0] - 1;
        if (M >= 2) {
            d_lca[0] = d_leaf[0] - R[0];
            for (int u = 1; u < M; ++u) {
                d_leaf[u] = L[u] + d_lca[u - 1];
            }
            for (int u = 1; u < M - 1; ++u) {
                d_lca[u] = d_lca[u - 1] + L[u] - R[u];
            }
        }
    }

    vector<int> parent(N, -1);
    vector<pair<int,int>> st;
    int next_label = M;
    int root_label = N - 1;
    parent[root_label] = -1;
    st.push_back({root_label, 0});

    for (int u = 0; u < M; ++u) {
        if (u == 0) {
            int target = d_leaf[0];
            for (int depth = 1; depth < target; ++depth) {
                int label = next_label++;
                parent[label] = st.back().first;
                st.push_back({label, depth});
            }
            parent[u] = st.back().first;
            st.push_back({u, target});
        } else {
            int lca_depth = d_lca[u - 1];
            while ((int)st.back().second > lca_depth) {
                st.pop_back();
            }
            int target = d_leaf[u];
            for (int depth = lca_depth + 1; depth < target; ++depth) {
                int label = next_label++;
                parent[label] = st.back().first;
                st.push_back({label, depth});
            }
            parent[u] = st.back().first;
            st.push_back({u, target});
        }
    }

    cout << "! " << N;
    for (int v = 0; v < N - 1; ++v) {
        cout << " " << parent[v];
    }
    cout << '\n' << flush;

    return 0;
}

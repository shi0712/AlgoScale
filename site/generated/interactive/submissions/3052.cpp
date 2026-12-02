#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n;
    if (!(cin >> n)) return 0;
    int m = n - 1;

    if (n == 2) {
        cout << "? 1 1" << endl;
        int ans;
        if (!(cin >> ans)) return 0;
        if (ans == 0) {
            cout << "! 1 2" << endl;
        } else {
            cout << "! 2 1" << endl;
        }
        return 0;
    }

    string b_star(m, '0');

    // Recover c(root) = b_star
    if (m == 2) {
        string b1 = "11";
        cout << "? 1 " << b1 << endl;
        int A1; if (!(cin >> A1)) return 0;
        string b2 = "10";
        cout << "? 1 " << b2 << endl;
        int A2; if (!(cin >> A2)) return 0;
        int d1 = 2 * A1 - m;
        int d2 = 2 * A2 - m;
        int x1 = (d1 + d2) / 2;
        int x2 = (d1 - d2) / 2;
        b_star[0] = (x1 == 1) ? '1' : '0';
        b_star[1] = (x2 == 1) ? '1' : '0';
    } else {
        vector<int> d(m);
        for (int k = 0; k < m; ++k) {
            string b(m, '1');
            b[k] = '0';
            cout << "? 1 " << b << endl;
            int A; if (!(cin >> A)) return 0;
            d[k] = 2 * A - m;
        }
        int sum_d = 0;
        for (int x : d) sum_d += x;
        int S = sum_d / (m - 2);
        for (int k = 0; k < m; ++k) {
            int x = (S - d[k]) / 2;
            b_star[k] = (x == 1) ? '1' : '0';
        }
    }

    // Get depths from root 1
    vector<int> depth(n + 1);
    for (int v = 1; v <= n; ++v) {
        cout << "? " << v << " " << b_star << endl;
        int A; if (!(cin >> A)) return 0;
        depth[v] = m - A;
    }

    int max_depth = 0;
    for (int v = 1; v <= n; ++v) max_depth = max(max_depth, depth[v]);

    vector<vector<int>> V(max_depth + 1);
    for (int v = 1; v <= n; ++v) {
        V[depth[v]].push_back(v);
    }

    vector<bitset<505>> P(n + 1);
    P[1].reset();

    vector<int> parent_edge(n + 1, -1);
    vector<int> parent_vertex(n + 1, -1);
    vector<bool> is_parent_edge(m, false);

    for (int d = 1; d <= max_depth; ++d) {
        vector<int>& Vd = V[d];
        vector<int>& Vprev = V[d - 1];

        vector<int> NewEdges;
        for (int i = 0; i < m; ++i) {
            if (!is_parent_edge[i]) NewEdges.push_back(i);
        }

        for (int v : Vd) {
            // Find parent edge of v among NewEdges
            vector<int> candidates = NewEdges;
            while (candidates.size() > 1) {
                int mid = candidates.size() / 2;
                vector<int> S(candidates.begin(), candidates.begin() + mid);
                vector<int> other(candidates.begin() + mid, candidates.end());
                string b = b_star;
                for (int i : S) {
                    b[i] = (b[i] == '0') ? '1' : '0';
                }
                cout << "? " << v << " " << b << endl;
                int A; if (!(cin >> A)) return 0;
                int k = (A - m + depth[v] + (int)S.size()) / 2;
                if (k == 1) {
                    candidates = S;
                } else {
                    candidates = other;
                }
            }
            int i_v = candidates[0];
            is_parent_edge[i_v] = true;
            parent_edge[v] = i_v;

            // Find parent vertex of v among Vprev
            candidates = Vprev;
            while (candidates.size() > 1) {
                int mid = candidates.size() / 2;
                vector<int> U(candidates.begin(), candidates.begin() + mid);
                vector<int> other(candidates.begin() + mid, candidates.end());
                bitset<505> Sbits;
                for (int u : U) Sbits |= P[u];
                string b = b_star;
                int sz = 0;
                for (int i = 0; i < m; ++i) {
                    if (Sbits.test(i)) {
                        b[i] = (b[i] == '0') ? '1' : '0';
                        sz++;
                    }
                }
                cout << "? " << v << " " << b << endl;
                int A; if (!(cin >> A)) return 0;
                int k = (A - m + depth[v] + sz) / 2;
                if (k == depth[v] - 1) {
                    candidates = U;
                } else {
                    candidates = other;
                }
            }
            int u_v = candidates[0];
            parent_vertex[v] = u_v;
            P[v] = P[u_v];
            P[v].set(i_v);
        }
    }

    // Reconstruct original oriented edges
    vector<int> child_of_edge(m, -1), parent_of_edge(m, -1);
    for (int v = 2; v <= n; ++v) {
        int i = parent_edge[v];
        child_of_edge[i] = v;
        parent_of_edge[i] = parent_vertex[v];
    }

    cout << "!";
    for (int i = 0; i < m; ++i) {
        int child = child_of_edge[i];
        int parent = parent_of_edge[i];
        int s_i, f_i;
        if (b_star[i] == '1') {
            // original points toward root: child -> parent
            s_i = child;
            f_i = parent;
        } else {
            // original points away from root: parent -> child
            s_i = parent;
            f_i = child;
        }
        cout << " " << s_i << " " << f_i;
    }
    cout << endl;

    return 0;
}

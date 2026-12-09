#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int M;
    if (!(cin >> M) || M == -1) {
        return 0;
    }

    vector<int> L(M, 0);
    int N = 0;

    for (int u = 0; u < M; ++u) {
        int val = M - 1 - u;
        while (true) {
            cout << "? 1 " << u << ' ' << val << '\n' << flush;
            int res;
            if (!(cin >> res) || res == -1) {
                return 0;
            }
            if (res == 0) {
                break;
            }
            ++L[u];
            ++N;
        }
    }

    cout << "? 2\n" << flush;
    int s;
    if (!(cin >> s) || s == -1) {
        return 0;
    }

    vector<int> seq(s);
    for (int i = 0; i < s; ++i) {
        if (!(cin >> seq[i]) || seq[i] == -1) {
            return 0;
        }
    }

    vector<int> rem = L;
    vector<int> parent(N, -1);
    vector<pair<int, int>> st; // (vertex_id, chain_u)
    int next_internal = M;

    for (int i = 0; i < s; ++i) {
        int u = M - 1 - seq[i];
        int id;
        if (i == 0) {
            id = N - 1;
            --rem[u];
            if (rem[u] > 0) {
                st.push_back({id, u});
            }
        } else {
            auto [top_id, top_u] = st.back();
            if (u == top_u) {
                st.pop_back();
            }
            --rem[u];
            if (rem[u] == 0) {
                id = u;
            } else {
                id = next_internal++;
            }
            parent[id] = top_id;
            if (rem[u] > 0) {
                st.push_back({id, u});
            }
        }
    }

    cout << "! " << N;
    for (int i = 0; i < N - 1; ++i) {
        cout << ' ' << parent[i];
    }
    cout << '\n' << flush;

    return 0;
}

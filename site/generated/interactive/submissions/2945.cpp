#include <bits/stdc++.h>
using namespace std;

int n;

int query_f(const vector<int>& S) {
    if (S.empty() || S.size() == 1) return 0;
    cout << "? " << S.size() << "\n";
    for (size_t i = 0; i < S.size(); ++i) {
        if (i) cout << " ";
        cout << S[i];
    }
    cout << "\n";
    cout.flush();
    int res;
    cin >> res;
    if (res == -1) exit(0);
    return res;
}

pair<int,int> find_u(const vector<int>& T, const vector<int>& U, int fT) {
    vector<int> cur = U;
    while (cur.size() > 1) {
        int mid = cur.size() / 2;
        vector<int> cur1(cur.begin(), cur.begin() + mid);
        vector<int> cur2(cur.begin() + mid, cur.end());
        int f1 = query_f(cur1);
        vector<int> union1;
        union1.reserve(T.size() + cur1.size());
        union1.insert(union1.end(), T.begin(), T.end());
        union1.insert(union1.end(), cur1.begin(), cur1.end());
        int f_union1 = query_f(union1);
        int cross1 = f_union1 - fT - f1;
        if (cross1 > 0) {
            cur = cur1;
        } else {
            cur = cur2;
        }
    }
    int u = cur[0];
    vector<int> newT;
    newT.reserve(T.size() + 1);
    newT.insert(newT.end(), T.begin(), T.end());
    newT.push_back(u);
    int f_newT = query_f(newT);
    return {u, f_newT};
}

int find_v(int u, const vector<int>& T) {
    vector<int> cur = T;
    while (cur.size() > 1) {
        int mid = cur.size() / 2;
        vector<int> cur1(cur.begin(), cur.begin() + mid);
        vector<int> cur2(cur.begin() + mid, cur.end());
        int f1 = query_f(cur1);
        vector<int> union1;
        union1.reserve(1 + cur1.size());
        union1.push_back(u);
        union1.insert(union1.end(), cur1.begin(), cur1.end());
        int f_union1 = query_f(union1);
        int cross1 = f_union1 - f1;
        if (cross1 > 0) {
            cur = cur1;
        } else {
            cur = cur2;
        }
    }
    return cur[0];
}

pair<int,int> find_edge(const vector<int>& A) {
    if (A.size() == 2) {
        return {A[0], A[1]};
    }
    int mid = A.size() / 2;
    vector<int> A1(A.begin(), A.begin() + mid);
    vector<int> A2(A.begin() + mid, A.end());
    int f1 = query_f(A1);
    int f2 = query_f(A2);
    if (f1 > 0) return find_edge(A1);
    if (f2 > 0) return find_edge(A2);

    vector<int> B = A2;
    vector<int> cur = A1;
    while (cur.size() > 1) {
        int m2 = cur.size() / 2;
        vector<int> cur1(cur.begin(), cur.begin() + m2);
        vector<int> cur2(cur.begin() + m2, cur.end());
        vector<int> union1 = cur1;
        union1.insert(union1.end(), B.begin(), B.end());
        int f_union = query_f(union1);
        if (f_union > 0) {
            cur = cur1;
        } else {
            cur = cur2;
        }
    }
    int u = cur[0];

    cur = B;
    while (cur.size() > 1) {
        int m2 = cur.size() / 2;
        vector<int> cur1(cur.begin(), cur.begin() + m2);
        vector<int> cur2(cur.begin() + m2, cur.end());
        vector<int> union1;
        union1.push_back(u);
        union1.insert(union1.end(), cur1.begin(), cur1.end());
        int f_union = query_f(union1);
        if (f_union > 0) {
            cur = cur1;
        } else {
            cur = cur2;
        }
    }
    int v = cur[0];
    return {u, v};
}

vector<int> get_path(int u, int v, const vector<int>& parent) {
    vector<int> pu, pv;
    int x = u;
    while (x != 0) {
        pu.push_back(x);
        x = parent[x];
    }
    x = v;
    while (x != 0) {
        pv.push_back(x);
        x = parent[x];
    }
    reverse(pu.begin(), pu.end());
    reverse(pv.begin(), pv.end());

    int lca = -1;
    int i = 0, j = 0;
    while (i < (int)pu.size() && j < (int)pv.size() && pu[i] == pv[j]) {
        lca = pu[i];
        i++; j++;
    }

    vector<int> path;
    for (int k = (int)pu.size() - 1; k >= 0; --k) {
        path.push_back(pu[k]);
        if (pu[k] == lca) break;
    }
    int idx = 0;
    while (pv[idx] != lca) idx++;
    for (int k = idx + 1; k < (int)pv.size(); ++k) {
        path.push_back(pv[k]);
    }
    return path;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    cin >> n;

    vector<int> V(n);
    iota(V.begin(), V.end(), 1);
    int m = query_f(V);

    vector<int> T = {1};
    vector<bool> inT(n + 1, false);
    inT[1] = true;
    int fT = 0;

    vector<int> parent(n + 1, 0), depth(n + 1, 0), color(n + 1, 0);
    parent[1] = 0;
    depth[1] = 0;
    color[1] = 0;

    for (int step = 2; step <= n; ++step) {
        vector<int> U;
        for (int i = 1; i <= n; ++i) {
            if (!inT[i]) U.push_back(i);
        }
        auto [u, f_newT] = find_u(T, U, fT);
        int v = find_v(u, T);

        parent[u] = v;
        depth[u] = depth[v] + 1;
        color[u] = color[v] ^ 1;

        T.push_back(u);
        inT[u] = true;
        fT = f_newT;
    }

    vector<int> S0, S1;
    for (int i = 1; i <= n; ++i) {
        if (color[i] == 0) S0.push_back(i);
        else S1.push_back(i);
    }

    int f0 = query_f(S0);
    int f1 = query_f(S1);

    if (f0 + f1 == 0) {
        cout << "Y " << S0.size() << "\n";
        for (size_t i = 0; i < S0.size(); ++i) {
            if (i) cout << " ";
            cout << S0[i];
        }
        cout << "\n";
        cout.flush();
    } else {
        pair<int,int> edge;
        if (f0 > 0) edge = find_edge(S0);
        else edge = find_edge(S1);

        int u = edge.first, v = edge.second;
        vector<int> path = get_path(u, v, parent);

        cout << "N " << path.size() << "\n";
        for (size_t i = 0; i < path.size(); ++i) {
            if (i) cout << " ";
            cout << path[i];
        }
        cout << "\n";
        cout.flush();
    }

    return 0;
}

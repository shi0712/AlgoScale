#include <bits/stdc++.h>
using namespace std;

map<vector<int>, int> cache;

int query_vec(const vector<int>& v) {
    if (v.empty()) return 0;
    auto it = cache.find(v);
    if (it != cache.end()) return it->second;
    cout << "? " << v.size() << "\n";
    for (size_t i = 0; i < v.size(); ++i) {
        if (i) cout << ' ';
        cout << v[i];
    }
    cout << "\n";
    cout.flush();
    int res;
    if (!(cin >> res)) {
        exit(0);
    }
    if (res == -1) {
        exit(0);
    }
    cache[v] = res;
    return res;
}

vector<int> merge_vec(const vector<int>& a, const vector<int>& b) {
    vector<int> res;
    res.reserve(a.size() + b.size());
    size_t i = 0, j = 0;
    while (i < a.size() && j < b.size()) {
        if (a[i] < b[j]) res.push_back(a[i++]);
        else res.push_back(b[j++]);
    }
    while (i < a.size()) res.push_back(a[i++]);
    while (j < b.size()) res.push_back(b[j++]);
    return res;
}

vector<int> find_neighbors(const vector<int>& F, const vector<int>& U, int qF) {
    if (U.empty()) return {};
    int qU = query_vec(U);
    vector<int> FU = merge_vec(F, U);
    int qFU = query_vec(FU);
    int cross = qFU - qF - qU;
    if (cross == 0) return {};
    if (U.size() == 1) return U;
    int mid = U.size() / 2;
    vector<int> U1(U.begin(), U.begin() + mid);
    vector<int> U2(U.begin() + mid, U.end());
    vector<int> res1 = find_neighbors(F, U1, qF);
    vector<int> res2 = find_neighbors(F, U2, qF);
    res1.insert(res1.end(), res2.begin(), res2.end());
    return res1;
}

int find_parent(const vector<int>& F, int u) {
    if (F.size() == 1) return F[0];
    vector<int> S = F;
    while (S.size() > 1) {
        int mid = S.size() / 2;
        vector<int> S1(S.begin(), S.begin() + mid);
        int qS1 = query_vec(S1);
        vector<int> S1u = S1;
        S1u.push_back(u);
        sort(S1u.begin(), S1u.end());
        int qS1u = query_vec(S1u);
        if (qS1u - qS1 > 0) {
            S = S1;
        } else {
            S.assign(S.begin() + mid, S.end());
        }
    }
    return S[0];
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    int n;
    if (!(cin >> n)) return 0;
    if (n == 1) {
        cout << "Y 1\n1\n";
        cout.flush();
        return 0;
    }
    
    vector<int> depth(n + 1, -1);
    vector<int> parent(n + 1, -1);
    depth[1] = 0;
    parent[1] = 0;
    vector<int> frontier = {1};
    vector<int> unexplored;
    for (int i = 2; i <= n; ++i) unexplored.push_back(i);
    
    while (!unexplored.empty()) {
        int qF = query_vec(frontier);
        vector<int> N = find_neighbors(frontier, unexplored, qF);
        if (N.empty()) break; // Should not happen for connected graph
        
        for (int u : N) {
            int p = find_parent(frontier, u);
            parent[u] = p;
            depth[u] = depth[p] + 1;
        }
        
        // Remove N from unexplored
        vector<int> new_unexplored;
        new_unexplored.reserve(unexplored.size() - N.size());
        size_t i = 0, j = 0;
        while (i < unexplored.size() && j < N.size()) {
            if (unexplored[i] < N[j]) {
                new_unexplored.push_back(unexplored[i++]);
            } else if (unexplored[i] == N[j]) {
                ++i; ++j;
            } else {
                ++j;
            }
        }
        while (i < unexplored.size()) new_unexplored.push_back(unexplored[i++]);
        unexplored = new_unexplored;
        frontier = N;
    }
    
    vector<int> A, B;
    for (int i = 1; i <= n; ++i) {
        if (depth[i] % 2 == 0) A.push_back(i);
        else B.push_back(i);
    }
    int eA = query_vec(A);
    int eB = query_vec(B);
    
    if (eA == 0 && eB == 0) {
        cout << "Y " << A.size() << "\n";
        for (size_t i = 0; i < A.size(); ++i) {
            if (i) cout << ' ';
            cout << A[i];
        }
        cout << "\n";
        cout.flush();
        return 0;
    }
    
    // Non-bipartite case
    vector<int> S = (eA > 0) ? A : B;
    int eS = (eA > 0) ? eA : eB;
    
    // Find an endpoint u of an edge inside S
    vector<int> candidates = S;
    while (candidates.size() > 1) {
        int mid = candidates.size() / 2;
        vector<int> S1(candidates.begin(), candidates.begin() + mid);
        vector<int> S_minus_S1;
        S_minus_S1.reserve(S.size() - S1.size());
        size_t i = 0, j = 0;
        while (i < S.size() && j < S1.size()) {
            if (S[i] < S1[j]) S_minus_S1.push_back(S[i++]);
            else if (S[i] == S1[j]) { ++i; ++j; }
            else ++j;
        }
        while (i < S.size()) S_minus_S1.push_back(S[i++]);
        int q_minus = query_vec(S_minus_S1);
        if (eS - q_minus > 0) candidates = S1;
        else candidates = S_minus_S1;
    }
    int u = candidates[0];
    
    // Find a neighbor v of u in S \ {u}
    vector<int> S_without_u;
    for (int x : S) if (x != u) S_without_u.push_back(x);
    candidates = S_without_u;
    while (candidates.size() > 1) {
        int mid = candidates.size() / 2;
        vector<int> T(candidates.begin(), candidates.begin() + mid);
        vector<int> Tu = T;
        Tu.push_back(u);
        sort(Tu.begin(), Tu.end());
        int qT = query_vec(T);
        int qTu = query_vec(Tu);
        if (qTu - qT > 0) candidates = T;
        else candidates.assign(candidates.begin() + mid, candidates.end());
    }
    int v = candidates[0];
    
    // Build odd cycle from tree path u...v plus edge (v,u)
    vector<int> path_u, path_v;
    int x = u;
    while (x != 0) { path_u.push_back(x); x = parent[x]; }
    x = v;
    while (x != 0) { path_v.push_back(x); x = parent[x]; }
    reverse(path_u.begin(), path_u.end());
    reverse(path_v.begin(), path_v.end());
    int lca = 0;
    size_t i = 0;
    while (i < path_u.size() && i < path_v.size() && path_u[i] == path_v[i]) {
        lca = path_u[i];
        ++i;
    }
    vector<int> cycle;
    x = u;
    while (x != lca) { cycle.push_back(x); x = parent[x]; }
    cycle.push_back(lca);
    vector<int> temp;
    x = v;
    while (x != lca) { temp.push_back(x); x = parent[x]; }
    reverse(temp.begin(), temp.end());
    cycle.insert(cycle.end(), temp.begin(), temp.end());
    
    cout << "N " << cycle.size() << "\n";
    for (size_t i = 0; i < cycle.size(); ++i) {
        if (i) cout << ' ';
        cout << cycle[i];
    }
    cout << "\n";
    cout.flush();
    return 0;
}

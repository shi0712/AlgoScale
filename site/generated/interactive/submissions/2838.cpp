#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    int n, m;
    if (!(cin >> n >> m)) return 0;
    
    vector<vector<int>> G(n + 1, vector<int>(n + 1));
    vector<pair<int, int>> pos(n * n + 1);
    for (int i = 1; i <= n; ++i) {
        for (int j = 1; j <= n; ++j) {
            cin >> G[i][j];
            pos[G[i][j]] = {i, j};
        }
    }
    
    int L = 2 * n - 1;                 // total time steps
    vector<pair<int, int>> H(L + 1);    // head positions (1-indexed)
    H[1] = {1, 1};
    H[2] = {2, 1};                     // first move is always down
    
    // Query the length-1 snake to reconstruct the entire path
    for (int T = 3; T <= L; ++T) {
        cout << "? 1 " << T << '\n';
        cout.flush();
        int v;
        cin >> v;
        if (v == -1) return 0;         // judge error
        H[T] = pos[v];
    }
    
    // Values on the reconstructed path
    vector<int> P(L + 1);
    for (int i = 1; i <= L; ++i)
        P[i] = G[H[i].first][H[i].second];
    
    // First row (horizontal part)
    vector<int> A(n + 1);
    for (int j = 1; j <= n; ++j) A[j] = G[1][j];
    vector<int> Hpref(n + 1, 0);
    for (int j = 1; j <= n; ++j) Hpref[j] = max(Hpref[j - 1], A[j]);
    
    // Range maximum on the path for any interval
    vector<vector<int>> maxP(L + 1, vector<int>(L + 1, 0));
    for (int i = 1; i <= L; ++i) {
        maxP[i][i] = P[i];
        for (int j = i + 1; j <= L; ++j)
            maxP[i][j] = max(maxP[i][j - 1], P[j]);
    }
    // Prefix maximum for the part of the path starting at index 2
    vector<int> maxPprefix(L + 1, 0);
    for (int T = 2; T <= L; ++T)
        maxPprefix[T] = max(maxPprefix[T - 1], P[T]);
    
    // Compute all f(l, T)
    vector<int> all_f;
    all_f.reserve(n * L);
    for (int l = 1; l <= n; ++l) {
        for (int T = 1; T <= L; ++T) {
            int val;
            if (T <= l) {
                int hmax = Hpref[l - T + 1];
                int pmax = (T >= 2) ? maxPprefix[T] : 0;
                val = max(hmax, pmax);
            } else {
                int pmax = maxP[T - l + 1][T];
                val = pmax;
            }
            all_f.push_back(val);
        }
    }
    
    nth_element(all_f.begin(), all_f.begin() + m, all_f.end());
    sort(all_f.begin(), all_f.begin() + m);
    
    cout << '!';
    for (int i = 0; i < m; ++i) {
        if (i) cout << ' ';
        cout << all_f[i];
    }
    cout << '\n';
    cout.flush();
    return 0;
}

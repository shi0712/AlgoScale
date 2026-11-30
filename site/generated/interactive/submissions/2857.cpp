#include <bits/stdc++.h>
using namespace std;

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    int n;
    if (!(cin >> n)) return 0;
    
    vector<int> a(n), c(n);
    
    // Query a[i] = p_i XOR b_0
    for (int i = 0; i < n; ++i) {
        cout << "? " << i << " 0" << '\n' << flush;
        int x;
        cin >> x;
        if (x == -1) return 0;
        a[i] = x;
    }
    
    // c[0] = a[0] (since ? 0 0 is already done)
    c[0] = a[0];
    // Query c[j] = p_0 XOR b_j for j=1..n-1
    for (int j = 1; j < n; ++j) {
        cout << "? 0 " << j << '\n' << flush;
        int x;
        cin >> x;
        if (x == -1) return 0;
        c[j] = x;
    }
    
    vector<int> ans;
    int cnt = 0;
    
    vector<int> p(n), b(n);
    vector<char> used(n);
    
    // Try all possible values for b_0 (y)
    for (int y = 0; y < n; ++y) {
        fill(used.begin(), used.end(), 0);
        bool ok = true;
        
        // Construct candidate permutation p from a and y
        for (int i = 0; i < n; ++i) {
            int val = a[i] ^ y;
            if (val < 0 || val >= n || used[val]) {
                ok = false;
                break;
            }
            used[val] = 1;
            p[i] = val;
        }
        if (!ok) continue;
        
        // Build inverse permutation b
        for (int i = 0; i < n; ++i) {
            b[p[i]] = i;
        }
        
        // Verify consistency with c
        int p0 = a[0] ^ y;
        for (int j = 0; j < n; ++j) {
            if (b[j] != (p0 ^ c[j])) {
                ok = false;
                break;
            }
        }
        
        if (ok) {
            ++cnt;
            if (ans.empty()) ans = p;
        }
    }
    
    // Output the answer
    cout << "!" << '\n';
    cout << cnt << '\n';
    for (int i = 0; i < n; ++i) {
        if (i) cout << ' ';
        cout << ans[i];
    }
    cout << '\n' << flush;
    
    return 0;
}

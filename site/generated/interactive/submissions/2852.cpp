#include <bits/stdc++.h>
using namespace std;

int query(int l, int r, int k) {
    cout << "? " << l << " " << r << " " << k << endl;
    cout.flush();
    int res;
    if (!(cin >> res)) exit(0);
    if (res == -1) exit(0);
    return res;
}

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);
    
    int n;
    cin >> n;
    
    // Find the position of n using k = n
    int pos_n = 1;
    if (n > 1) {
        int q = query(2, n, n);
        if (q != 1) {
            int lo = 2, hi = n;
            while (lo < hi) {
                int mid = (lo + hi) / 2;
                int res = query(1, mid, n);
                if (res == 2) {
                    hi = mid;
                } else {
                    lo = mid + 1;
                }
            }
            pos_n = lo;
        }
    }
    
    // Compute prefix distinct counts for k = 2
    vector<int> pref(n + 1, 0);
    for (int i = 1; i <= n; ++i) {
        pref[i] = query(1, i, 2);
    }
    
    // Compute suffix distinct counts for k = 2
    vector<int> suff(n + 2, 0);
    for (int i = n; i >= 1; --i) {
        suff[i] = query(i, n, 2);
    }
    
    // Find indices where both prefix and suffix differences are 1
    vector<int> candidates;
    for (int i = 1; i <= n; ++i) {
        int diff_pref = pref[i] - pref[i - 1];
        int diff_suff = suff[i] - suff[i + 1];
        if (diff_pref == 1 && diff_suff == 1) {
            candidates.push_back(i);
        }
    }
    
    int pos_1;
    if (candidates.size() == 1) {
        pos_1 = candidates[0];
    } else { // size == 2, one of them is n (only when n is even)
        for (int c : candidates) {
            if (c != pos_n) {
                pos_1 = c;
                break;
            }
        }
    }
    
    cout << "! " << pos_1 << endl;
    cout.flush();
    return 0;
}
